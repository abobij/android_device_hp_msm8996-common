/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "android.hardware.vibrator@1.3-service.hp_msm8996"

#include <android-base/logging.h>
#include <hidl/HidlTransportSupport.h>

#include "Vibrator.h"

using android::hardware::configureRpcThreadpool;
using android::hardware::joinRpcThreadpool;
using android::hardware::vibrator::V1_3::IVibrator;
using android::hardware::vibrator::V1_3::implementation::Vibrator;

int main() {
    configureRpcThreadpool(1, true /* callerWillJoin */);

    android::sp<IVibrator> vibrator = new Vibrator();
    const android::status_t status = vibrator->registerAsService();
    if (status != android::OK) {
        LOG(ERROR) << "Cannot register vibrator@1.3 HAL service: " << status;
        return 1;
    }

    joinRpcThreadpool();
    return 0;
}
