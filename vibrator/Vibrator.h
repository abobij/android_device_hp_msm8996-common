/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#ifndef ANDROID_HARDWARE_VIBRATOR_V1_3_VIBRATOR_H
#define ANDROID_HARDWARE_VIBRATOR_V1_3_VIBRATOR_H

#include <android/hardware/vibrator/1.3/IVibrator.h>
#include <hidl/Status.h>

#include <condition_variable>
#include <cstdint>
#include <mutex>
#include <thread>

namespace android {
namespace hardware {
namespace vibrator {
namespace V1_3 {
namespace implementation {

using ::android::hardware::Return;
using ::android::hardware::Void;
using ::android::hardware::vibrator::V1_0::EffectStrength;
using ::android::hardware::vibrator::V1_0::Status;
using Effect_1_0 = ::android::hardware::vibrator::V1_0::Effect;
using Effect_1_1 = ::android::hardware::vibrator::V1_1::Effect_1_1;
using Effect_1_2 = ::android::hardware::vibrator::V1_2::Effect;
using Effect_1_3 = ::android::hardware::vibrator::V1_3::Effect;

class Vibrator : public IVibrator {
public:
    Vibrator();
    ~Vibrator() override;

    // Methods from ::android::hardware::vibrator::V1_0::IVibrator follow.
    Return<Status> on(uint32_t timeoutMs) override;
    Return<Status> off() override;
    Return<bool> supportsAmplitudeControl() override;
    Return<Status> setAmplitude(uint8_t amplitude) override;
    Return<void> perform(Effect_1_0 effect, EffectStrength strength,
                         perform_cb _hidl_cb) override;

    // Methods from ::android::hardware::vibrator::V1_1::IVibrator follow.
    Return<void> perform_1_1(Effect_1_1 effect, EffectStrength strength,
                             perform_1_1_cb _hidl_cb) override;

    // Methods from ::android::hardware::vibrator::V1_2::IVibrator follow.
    Return<void> perform_1_2(Effect_1_2 effect, EffectStrength strength,
                             perform_1_2_cb _hidl_cb) override;

    // Methods from ::android::hardware::vibrator::V1_3::IVibrator follow.
    Return<bool> supportsExternalControl() override;
    Return<Status> setExternalControl(bool enabled) override;
    Return<void> perform_1_3(Effect_1_3 effect, EffectStrength strength,
                             perform_1_3_cb _hidl_cb) override;

private:
    bool writeInt(const char* path, int32_t value);
    int32_t readInt(const char* path, int32_t fallback);
    int32_t amplitudeToMv(uint8_t amplitude) const;
    int32_t strengthToMv(EffectStrength strength, bool isTexture) const;
    Status playLocked(uint32_t timeoutMs, int32_t vtgMv);
    Status performEffect(Effect_1_3 effect, EffectStrength strength, uint32_t* outLengthMs);
    void workerLoop();

    std::mutex mLock;
    std::condition_variable mCond;
    std::thread mWorker;
    bool mStop;
    uint64_t mGeneration;

    bool mPendingSequence;
    uint32_t mSeqPulseMs;
    uint32_t mSeqPauseMs;
    int32_t mSeqMv;

    bool mHasAmplitude;
    int32_t mMinMv;
    int32_t mMaxMv;
    int32_t mCurrentMv;
    int32_t mLastWrittenMv;
};

}  // namespace implementation
}  // namespace V1_3
}  // namespace vibrator
}  // namespace hardware
}  // namespace android

#endif  // ANDROID_HARDWARE_VIBRATOR_V1_3_VIBRATOR_H
