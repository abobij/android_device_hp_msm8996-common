/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "qcrilam"

#include <android/hidl/manager/1.0/IServiceNotification.h>
#include <hidl/HidlTransportSupport.h>
#include <log/log.h>
#include <media/AudioSystem.h>
#include <utils/Errors.h>
#include <utils/String8.h>
#include <vendor/qti/hardware/radio/am/1.0/IQcRilAudio.h>
#include <vendor/qti/hardware/radio/am/1.0/IQcRilAudioCallback.h>

#include <mutex>
#include <string>
#include <utility>

using android::AudioSystem;
using android::OK;
using android::String8;
using android::sp;
using android::status_t;
using android::hardware::Return;
using android::hardware::Void;
using android::hardware::configureRpcThreadpool;
using android::hardware::hidl_string;
using android::hardware::joinRpcThreadpool;
using android::hidl::manager::V1_0::IServiceNotification;
using vendor::qti::hardware::radio::am::V1_0::IQcRilAudio;
using vendor::qti::hardware::radio::am::V1_0::IQcRilAudioCallback;

namespace {

class QcRilAudioCallback : public IQcRilAudioCallback {
  public:
    explicit QcRilAudioCallback(std::string slot) : mSlot(std::move(slot)) {}

    Return<void> getParameters(const hidl_string& key, getParameters_cb _hidl_cb) override {
        String8 value = AudioSystem::getParameters(String8(key.c_str()));
        _hidl_cb(hidl_string(value.c_str()));
        return Void();
    }

    Return<int32_t> setParameters(const hidl_string& keyValuePairs) override {
        status_t status = AudioSystem::setParameters(String8(keyValuePairs.c_str()));
        if (status != OK) {
            ALOGW("[%s] AudioSystem::setParameters(%s) failed: %d", mSlot.c_str(),
                  keyValuePairs.c_str(), status);
            return static_cast<int32_t>(status);
        }
        return 0;
    }

  private:
    std::string mSlot;
};

class QcRilAmNotifier : public IServiceNotification {
  public:
    explicit QcRilAmNotifier(std::string slot)
        : mSlot(std::move(slot)), mCallback(new QcRilAudioCallback(mSlot)) {}

    Return<void> onRegistration(const hidl_string& fqName, const hidl_string& name,
                                bool preexisting) override {
        std::lock_guard<std::mutex> lock(mLock);
        sp<IQcRilAudio> service = IQcRilAudio::getService(name);
        if (service == nullptr) {
            ALOGE("Failed to get %s/%s (preexisting=%d)", fqName.c_str(), name.c_str(),
                  preexisting);
            return Void();
        }
        auto ret = service->setCallback(mCallback);
        if (!ret.isOk()) {
            ALOGE("setCallback failed for %s/%s: %s", fqName.c_str(), name.c_str(),
                  ret.description().c_str());
            return Void();
        }
        mService = service;
        ALOGI("Registered IQcRilAudio callback on %s (preexisting=%d)", name.c_str(), preexisting);
        return Void();
    }

  private:
    std::string mSlot;
    sp<IQcRilAudioCallback> mCallback;
    sp<IQcRilAudio> mService;
    std::mutex mLock;
};

}  // namespace

int main() {
    configureRpcThreadpool(2, true);

    for (const char* slot : {"slot1", "slot2"}) {
        sp<IServiceNotification> notifier = new QcRilAmNotifier(slot);
        if (!IQcRilAudio::registerForNotifications(slot, notifier)) {
            ALOGE("Failed to register IQcRilAudio notifications for %s", slot);
        }
    }

    joinRpcThreadpool();
    return 0;
}
