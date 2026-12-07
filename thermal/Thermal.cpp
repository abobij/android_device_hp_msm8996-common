/*
 * Copyright (C) 2026 The LineageOS Project
 *
 * SPDX-License-Identifier: Apache-2.0
 */

#define LOG_TAG "android.hardware.thermal@1.0-service.hp"

#include "Thermal.h"

#include <android-base/file.h>
#include <android-base/strings.h>
#include <dirent.h>
#include <log/log.h>
#include <unistd.h>

#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <unordered_map>

namespace android {
namespace hardware {
namespace thermal {
namespace V1_0 {
namespace implementation {

namespace {

constexpr const char* kThermalSysfsDir = "/sys/class/thermal";
constexpr size_t kCpuCount = 4;

float readZoneTemp(const std::string& path, float multiplier) {
    if (path.empty()) {
        return NAN;
    }
    std::string raw;
    if (!android::base::ReadFileToString(path, &raw)) {
        return NAN;
    }
    char* end = nullptr;
    long value = std::strtol(android::base::Trim(raw).c_str(), &end, 10);
    if (end == raw.c_str()) {
        return NAN;
    }
    return static_cast<float>(value) * multiplier;
}

bool isCpuOnline(size_t cpu) {
    if (cpu == 0) {
        return true;
    }
    std::string path = "/sys/devices/system/cpu/cpu" + std::to_string(cpu) + "/online";
    std::string raw;
    if (!android::base::ReadFileToString(path, &raw)) {
        return false;
    }
    return std::atoi(raw.c_str()) != 0;
}

}  // namespace

Thermal::Thermal() {
    mTicksPerSec = sysconf(_SC_CLK_TCK);
    if (mTicksPerSec <= 0) {
        mTicksPerSec = 100;
    }
    initThermalZones();
}

void Thermal::initThermalZones() {
    mZones = {
            {TemperatureType::CPU, "cpu0", "tsens_tz_sensor4", 0.1f, 95.0f, 115.0f, 95.0f, ""},
            {TemperatureType::CPU, "cpu1", "tsens_tz_sensor6", 0.1f, 95.0f, 115.0f, 95.0f, ""},
            {TemperatureType::CPU, "cpu2", "tsens_tz_sensor9", 0.1f, 95.0f, 115.0f, 95.0f, ""},
            {TemperatureType::CPU, "cpu3", "tsens_tz_sensor11", 0.1f, 95.0f, 115.0f, 95.0f, ""},
            {TemperatureType::GPU, "gpu", "tsens_tz_sensor14", 0.1f, 95.0f, 115.0f, 95.0f, ""},
            {TemperatureType::BATTERY, "battery", "battery", 0.001f, NAN, 60.0f, NAN, ""},
            {TemperatureType::SKIN, "skin", "quiet_therm", 1.0f, 43.0f, 68.0f, 45.0f, ""},
    };

    std::unordered_map<std::string, std::string> zonePaths;
    DIR* dir = opendir(kThermalSysfsDir);
    if (dir == nullptr) {
        ALOGE("Failed to open %s", kThermalSysfsDir);
        return;
    }

    struct dirent* entry;
    while ((entry = readdir(dir)) != nullptr) {
        if (strncmp(entry->d_name, "thermal_zone", 12) != 0) {
            continue;
        }
        std::string base = std::string(kThermalSysfsDir) + "/" + entry->d_name;
        std::string type;
        if (android::base::ReadFileToString(base + "/type", &type)) {
            zonePaths[android::base::Trim(type)] = base + "/temp";
        }
    }
    closedir(dir);

    for (auto& zone : mZones) {
        auto it = zonePaths.find(zone.zoneType);
        if (it != zonePaths.end()) {
            zone.tempPath = it->second;
        } else {
            ALOGW("Thermal zone type %s not found for %s", zone.zoneType, zone.name);
        }
    }
}

Return<void> Thermal::getTemperatures(getTemperatures_cb _hidl_cb) {
    ThermalStatus status{ThermalStatusCode::SUCCESS, ""};
    hidl_vec<Temperature> temps(mZones.size());

    for (size_t i = 0; i < mZones.size(); i++) {
        const auto& z = mZones[i];
        temps[i] = {
                .type = z.type,
                .name = z.name,
                .currentValue = readZoneTemp(z.tempPath, z.multiplier),
                .throttlingThreshold = z.throttlingThreshold,
                .shutdownThreshold = z.shutdownThreshold,
                .vrThrottlingThreshold = z.vrThrottlingThreshold,
        };
    }

    _hidl_cb(status, temps);
    return Void();
}

Return<void> Thermal::getCpuUsages(getCpuUsages_cb _hidl_cb) {
    ThermalStatus status{ThermalStatusCode::SUCCESS, ""};
    hidl_vec<CpuUsage> usages(kCpuCount);

    for (size_t i = 0; i < kCpuCount; i++) {
        usages[i] = {
                .name = "cpu" + std::to_string(i),
                .active = 0,
                .total = 0,
                .isOnline = isCpuOnline(i),
        };
    }

    FILE* fp = std::fopen("/proc/stat", "r");
    if (fp == nullptr) {
        status = {ThermalStatusCode::FAILURE, "Failed to open /proc/stat"};
        _hidl_cb(status, usages);
        return Void();
    }

    char line[256];
    while (std::fgets(line, sizeof(line), fp) != nullptr) {
        unsigned int cpu = 0;
        unsigned long long user = 0, nice = 0, sys = 0, idle = 0, iowait = 0;
        unsigned long long irq = 0, softirq = 0, steal = 0;
        int parsed = std::sscanf(line, "cpu%u %llu %llu %llu %llu %llu %llu %llu %llu",
                                 &cpu, &user, &nice, &sys, &idle, &iowait, &irq, &softirq, &steal);
        if (parsed >= 5 && cpu < kCpuCount) {
            unsigned long long activeTicks = user + nice + sys + irq + softirq + steal;
            unsigned long long totalTicks = activeTicks + idle + iowait;
            usages[cpu].active = (activeTicks * 1000ULL) / mTicksPerSec;
            usages[cpu].total = (totalTicks * 1000ULL) / mTicksPerSec;
        }
    }
    std::fclose(fp);

    _hidl_cb(status, usages);
    return Void();
}

Return<void> Thermal::getCoolingDevices(getCoolingDevices_cb _hidl_cb) {
    ThermalStatus status{ThermalStatusCode::SUCCESS, ""};
    hidl_vec<CoolingDevice> devices;
    _hidl_cb(status, devices);
    return Void();
}

}  // namespace implementation
}  // namespace V1_0
}  // namespace thermal
}  // namespace hardware
}  // namespace android
