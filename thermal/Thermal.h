/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#pragma once

#include <android/hardware/thermal/1.0/IThermal.h>
#include <hidl/MQDescriptor.h>
#include <hidl/Status.h>

#include <string>
#include <vector>

namespace android {
namespace hardware {
namespace thermal {
namespace V1_0 {
namespace implementation {

struct ThermalZoneConfig {
    TemperatureType type;
    const char* name;
    const char* zoneType;
    float multiplier;
    float throttlingThreshold;
    float shutdownThreshold;
    float vrThrottlingThreshold;
    std::string tempPath;
};

class Thermal : public IThermal {
  public:
    Thermal();

    Return<void> getTemperatures(getTemperatures_cb _hidl_cb) override;
    Return<void> getCpuUsages(getCpuUsages_cb _hidl_cb) override;
    Return<void> getCoolingDevices(getCoolingDevices_cb _hidl_cb) override;

  private:
    void initThermalZones();

    std::vector<ThermalZoneConfig> mZones;
    long mTicksPerSec;
};

}  // namespace implementation
}  // namespace V1_0
}  // namespace thermal
}  // namespace hardware
}  // namespace android
