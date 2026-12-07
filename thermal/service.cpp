/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "android.hardware.thermal@1.0-service.hp"

#include <hidl/HidlTransportSupport.h>
#include <log/log.h>
#include <utils/StrongPointer.h>

#include "Thermal.h"

using android::hardware::configureRpcThreadpool;
using android::hardware::joinRpcThreadpool;
using android::hardware::thermal::V1_0::IThermal;
using android::hardware::thermal::V1_0::implementation::Thermal;

int main() {
    configureRpcThreadpool(1, true);

    android::sp<IThermal> thermal = new Thermal();
    if (thermal->registerAsService() != android::OK) {
        ALOGE("Failed to register thermal@1.0 HAL service");
        return 1;
    }

    joinRpcThreadpool();
    return 0;
}
