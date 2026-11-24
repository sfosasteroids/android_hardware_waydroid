/*
 * Copyright (C) 2018 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#define LOG_TAG "android.hardware.health@2.0-service.waydroid"

#include <health2/Health.h>
#include <health2/service.h>
#include <healthd/healthd.h>

#include <android-base/logging.h>

using android::hardware::health::V2_0::DiskStats;
using android::hardware::health::V2_0::StorageInfo;

// The container sees the phone's /sys/class/power_supply (the battery, USB
// and wireless chargers), which healthd's BatteryMonitor reads. Kernel
// uevents do not reach the container's network namespace, so the state is
// read periodically instead: every minute on a charger, every ten minutes
// on battery (Android's defaults).
void healthd_board_init(struct healthd_config* config) {
  config->periodic_chores_interval_fast = 60;
  config->periodic_chores_interval_slow = 600;
}

// The real state, as read from sysfs: Android knows when the phone is on
// battery (Doze, App Standby, battery saver) and its real level.
int healthd_board_battery_update(struct android::BatteryProperties*) {
  return 0;
}

void get_storage_info(std::vector<struct StorageInfo>&) {}

void get_disk_stats(std::vector<struct DiskStats>&) {}

int main(void) { return health_service_main(); }
