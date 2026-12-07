/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "android.hardware.vibrator@1.3-service.hp_msm8996"

#include "Vibrator.h"

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <string>

namespace android {
namespace hardware {
namespace vibrator {
namespace V1_3 {
namespace implementation {

namespace {

constexpr const char* kEnablePath = "/sys/class/timed_output/vibrator/enable";
constexpr const char* kVtgLevelPath = "/sys/class/timed_output/vibrator/vtg_level";
constexpr const char* kVtgMinPath = "/sys/class/timed_output/vibrator/vtg_min";
constexpr const char* kVtgDefaultPath = "/sys/class/timed_output/vibrator/vtg_default";

constexpr int32_t kDefaultMinMv = 116;
constexpr int32_t kEffectiveMinMv = 348;
constexpr int32_t kDefaultMaxMv = 2000;

constexpr uint32_t kTextureTickMs = 8;
constexpr uint32_t kTickMs = 12;
constexpr uint32_t kClickMs = 18;
constexpr uint32_t kPopMs = 20;
constexpr uint32_t kHeavyClickMs = 28;
constexpr uint32_t kThudMs = 32;
constexpr uint32_t kDoubleClickPulseMs = 16;
constexpr uint32_t kDoubleClickPauseMs = 55;

}  // namespace

Vibrator::Vibrator()
    : mStop(false),
      mGeneration(0),
      mPendingSequence(false),
      mSeqPulseMs(0),
      mSeqPauseMs(0),
      mSeqMv(kDefaultMaxMv),
      mHasAmplitude(false),
      mMinMv(kEffectiveMinMv),
      mMaxMv(kDefaultMaxMv),
      mCurrentMv(kDefaultMaxMv),
      mLastWrittenMv(-1) {
    int32_t hwMin = readInt(kVtgMinPath, kDefaultMinMv);
    int32_t hwDefault = readInt(kVtgDefaultPath, kDefaultMaxMv);
    mMinMv = std::max(hwMin, kEffectiveMinMv);
    mMaxMv = std::max(mMinMv, hwDefault);
    mCurrentMv = mMaxMv;

    mHasAmplitude = (access(kVtgLevelPath, W_OK) == 0);
    if (!mHasAmplitude) {
        LOG(WARNING) << "vtg_level is not writable; amplitude control disabled";
    }

    mWorker = std::thread(&Vibrator::workerLoop, this);
}

Vibrator::~Vibrator() {
    {
        std::lock_guard<std::mutex> lock(mLock);
        mStop = true;
        mGeneration++;
        mPendingSequence = false;
    }
    mCond.notify_all();
    if (mWorker.joinable()) {
        mWorker.join();
    }
}

int32_t Vibrator::readInt(const char* path, int32_t fallback) {
    std::string content;
    if (!android::base::ReadFileToString(path, &content)) {
        return fallback;
    }
    int32_t value = fallback;
    if (!android::base::ParseInt(android::base::Trim(content), &value)) {
        return fallback;
    }
    return value;
}

bool Vibrator::writeInt(const char* path, int32_t value) {
    return android::base::WriteStringToFile(std::to_string(value), path);
}

int32_t Vibrator::amplitudeToMv(uint8_t amplitude) const {
    return mMinMv + (static_cast<int32_t>(amplitude - 1) * (mMaxMv - mMinMv)) / 254;
}

int32_t Vibrator::strengthToMv(EffectStrength strength, bool isTexture) const {
    int32_t pct = 100;
    switch (strength) {
        case EffectStrength::LIGHT:
            pct = isTexture ? 50 : 70;
            break;
        case EffectStrength::MEDIUM:
            pct = isTexture ? 75 : 95;
            break;
        case EffectStrength::STRONG:
            pct = isTexture ? 90 : 100;
            break;
        default:
            return -1;
    }
    return mMinMv + (pct * (mMaxMv - mMinMv)) / 100;
}

Status Vibrator::playLocked(uint32_t timeoutMs, int32_t vtgMv) {
    if (timeoutMs > 0 && mHasAmplitude && vtgMv > 0 && vtgMv != mLastWrittenMv) {
        if (writeInt(kVtgLevelPath, vtgMv)) {
            mLastWrittenMv = vtgMv;
        } else {
            LOG(ERROR) << "Failed to write vtg_level=" << vtgMv;
        }
    }
    if (!writeInt(kEnablePath, static_cast<int32_t>(timeoutMs))) {
        LOG(ERROR) << "Failed to write enable=" << timeoutMs;
        return Status::UNKNOWN_ERROR;
    }
    return Status::OK;
}

void Vibrator::workerLoop() {
    std::unique_lock<std::mutex> lock(mLock);
    while (!mStop) {
        mCond.wait(lock, [this]() { return mStop || mPendingSequence; });
        if (mStop) {
            break;
        }

        const uint64_t gen = mGeneration;
        const uint32_t pulseMs = mSeqPulseMs;
        const uint32_t pauseMs = mSeqPauseMs;
        const int32_t mv = mSeqMv;
        mPendingSequence = false;

        mCond.wait_for(lock, std::chrono::milliseconds(pulseMs + pauseMs),
                       [this, gen]() { return mStop || mGeneration != gen; });
        if (mStop || mGeneration != gen) {
            continue;
        }

        playLocked(pulseMs, mv);
    }
}

Return<Status> Vibrator::on(uint32_t timeoutMs) {
    std::lock_guard<std::mutex> lock(mLock);
    mGeneration++;
    mPendingSequence = false;
    mCond.notify_all();
    return playLocked(timeoutMs, mCurrentMv);
}

Return<Status> Vibrator::off() {
    std::lock_guard<std::mutex> lock(mLock);
    mGeneration++;
    mPendingSequence = false;
    mCond.notify_all();
    return playLocked(0, 0);
}

Return<bool> Vibrator::supportsAmplitudeControl() {
    std::lock_guard<std::mutex> lock(mLock);
    if (!mHasAmplitude) {
        mHasAmplitude = (access(kVtgLevelPath, W_OK) == 0);
    }
    return mHasAmplitude;
}

Return<Status> Vibrator::setAmplitude(uint8_t amplitude) {
    if (amplitude == 0) {
        return Status::BAD_VALUE;
    }

    std::lock_guard<std::mutex> lock(mLock);
    if (!mHasAmplitude) {
        mHasAmplitude = (access(kVtgLevelPath, W_OK) == 0);
    }
    if (!mHasAmplitude) {
        return Status::UNSUPPORTED_OPERATION;
    }

    mCurrentMv = amplitudeToMv(amplitude);
    if (!writeInt(kVtgLevelPath, mCurrentMv)) {
        LOG(ERROR) << "Failed to write vtg_level=" << mCurrentMv;
        return Status::UNKNOWN_ERROR;
    }
    mLastWrittenMv = mCurrentMv;
    return Status::OK;
}

Status Vibrator::performEffect(Effect_1_3 effect, EffectStrength strength,
                               uint32_t* outLengthMs) {
    const bool isTexture = (effect == Effect_1_3::TEXTURE_TICK);
    const int32_t mv = strengthToMv(strength, isTexture);
    if (mv < 0) {
        *outLengthMs = 0;
        return Status::UNSUPPORTED_OPERATION;
    }

    uint32_t pulseMs = 0;
    bool isDouble = false;

    switch (effect) {
        case Effect_1_3::TEXTURE_TICK:
            pulseMs = kTextureTickMs;
            break;
        case Effect_1_3::TICK:
            pulseMs = kTickMs;
            break;
        case Effect_1_3::CLICK:
            pulseMs = kClickMs;
            break;
        case Effect_1_3::POP:
            pulseMs = kPopMs;
            break;
        case Effect_1_3::HEAVY_CLICK:
            pulseMs = kHeavyClickMs;
            break;
        case Effect_1_3::THUD:
            pulseMs = kThudMs;
            break;
        case Effect_1_3::DOUBLE_CLICK:
            pulseMs = kDoubleClickPulseMs;
            isDouble = true;
            break;
        default:
            *outLengthMs = 0;
            return Status::UNSUPPORTED_OPERATION;
    }

    std::lock_guard<std::mutex> lock(mLock);
    mGeneration++;
    mPendingSequence = false;

    Status status = playLocked(pulseMs, mv);
    if (status != Status::OK) {
        mCond.notify_all();
        *outLengthMs = 0;
        return status;
    }

    if (isDouble) {
        mSeqPulseMs = pulseMs;
        mSeqPauseMs = kDoubleClickPauseMs;
        mSeqMv = mv;
        mPendingSequence = true;
        *outLengthMs = pulseMs * 2 + kDoubleClickPauseMs;
    } else {
        *outLengthMs = pulseMs;
    }

    mCond.notify_all();
    return Status::OK;
}

Return<void> Vibrator::perform(Effect_1_0 effect, EffectStrength strength,
                               perform_cb _hidl_cb) {
    uint32_t lengthMs = 0;
    Status status = performEffect(static_cast<Effect_1_3>(effect), strength, &lengthMs);
    _hidl_cb(status, lengthMs);
    return Void();
}

Return<void> Vibrator::perform_1_1(Effect_1_1 effect, EffectStrength strength,
                                   perform_1_1_cb _hidl_cb) {
    uint32_t lengthMs = 0;
    Status status = performEffect(static_cast<Effect_1_3>(effect), strength, &lengthMs);
    _hidl_cb(status, lengthMs);
    return Void();
}

Return<void> Vibrator::perform_1_2(Effect_1_2 effect, EffectStrength strength,
                                   perform_1_2_cb _hidl_cb) {
    uint32_t lengthMs = 0;
    Status status = performEffect(static_cast<Effect_1_3>(effect), strength, &lengthMs);
    _hidl_cb(status, lengthMs);
    return Void();
}

Return<bool> Vibrator::supportsExternalControl() {
    return false;
}

Return<Status> Vibrator::setExternalControl(bool /*enabled*/) {
    return Status::UNSUPPORTED_OPERATION;
}

Return<void> Vibrator::perform_1_3(Effect_1_3 effect, EffectStrength strength,
                                   perform_1_3_cb _hidl_cb) {
    uint32_t lengthMs = 0;
    Status status = performEffect(effect, strength, &lengthMs);
    _hidl_cb(status, lengthMs);
    return Void();
}

}  // namespace implementation
}  // namespace V1_3
}  // namespace vibrator
}  // namespace hardware
}  // namespace android
