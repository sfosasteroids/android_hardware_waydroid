/*
 * Copyright (C) 2021 The Waydroid Project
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

#define LOG_TAG "WaydroidTask"

#include "WaydroidTask.h"

#include <log/log.h>

#include <android/api-level.h>
#include <utils/String16.h>
#include <utils/String8.h>

namespace vendor {
namespace waydroid {
namespace task {
namespace V1_0 {
namespace implementation {

// Methods from ::vendor::waydroid::task::V1_0::IWaydroidTask follow.
Return<void> WaydroidTask::setFocusedTask(uint32_t taskID) {
    if (mActivityTaskManager == nullptr) {
        sp<IBinder> binderTask = android::defaultServiceManager()->getService(android::String16("activity_task"));
        if (binderTask != nullptr)
            mActivityTaskManager = android::interface_cast<IActivityTaskManager>(binderTask);
    }
    if (mActivityTaskManager != nullptr)
        mActivityTaskManager->setFocusedTask(taskID);
    return Void();
}

Return<void> WaydroidTask::removeTask(uint32_t taskID) {
    bool ret;
    if (mActivityTaskManager == nullptr) {
        sp<IBinder> binderTask = android::defaultServiceManager()->getService(android::String16("activity_task"));
        if (binderTask != nullptr)
            mActivityTaskManager = android::interface_cast<IActivityTaskManager>(binderTask);
    }
    if (mActivityTaskManager != nullptr)
        mActivityTaskManager->removeTask(taskID, &ret);
    return Void();
}

Return<void> WaydroidTask::removeAllVisibleRecentTasks() {
    if (mActivityTaskManager == nullptr) {
        sp<IBinder> binderTask = android::defaultServiceManager()->getService(android::String16("activity_task"));
        if (binderTask != nullptr)
            mActivityTaskManager = android::interface_cast<IActivityTaskManager>(binderTask);
    }
    if (mActivityTaskManager != nullptr)
        mActivityTaskManager->removeAllVisibleRecentTasks();
    return Void();
}

// ActivityTaskManager.RESIZE_MODE_SYSTEM
static constexpr int32_t RESIZE_MODE_SYSTEM = 0;

sp<IActivityTaskManager> WaydroidTask::activityTaskManager() {
    if (mActivityTaskManager == nullptr) {
        sp<IBinder> binderTask = android::defaultServiceManager()->getService(android::String16("activity_task"));
        if (binderTask != nullptr)
            mActivityTaskManager = android::interface_cast<IActivityTaskManager>(binderTask);
    }
    return mActivityTaskManager;
}

// Methods from ::vendor::waydroid::task::V1_1::IWaydroidTask follow.
Return<void> WaydroidTask::resizeTask(uint32_t taskID, int32_t left, int32_t top,
                                      int32_t right, int32_t bottom) {
    bool ret;
    sp<IActivityTaskManager> atm = activityTaskManager();
    if (atm != nullptr)
        atm->resizeTask(taskID, left, top, right, bottom, RESIZE_MODE_SYSTEM, &ret);
    return Void();
}

Return<void> WaydroidTask::moveTaskToFront(uint32_t taskID) {
    int32_t ret;
    sp<IActivityTaskManager> atm = activityTaskManager();
    if (atm != nullptr)
        atm->startActivityFromRecents(taskID, &ret);
    return Void();
}

Return<bool> WaydroidTask::taskExists(uint32_t taskID) {
    int32_t left, top, right, bottom;
    sp<IActivityTaskManager> atm = activityTaskManager();
    // Without the window manager nothing can be said: keep the task
    if (atm == nullptr || !atm->getTaskBounds(taskID, &left, &top, &right, &bottom).isOk())
        return true;
    return right > left && bottom > top;
}

// WindowConfiguration.WINDOWING_MODE_UNDEFINED, ACTIVITY_TYPE_HOME
static constexpr int32_t WINDOWING_MODE_UNDEFINED = 0;
static constexpr int32_t ACTIVITY_TYPE_HOME = 2;

Return<void> WaydroidTask::showHome() {
    std::vector<int32_t> homeTasks;
    sp<IActivityTaskManager> atm = activityTaskManager();
    if (atm == nullptr)
        return Void();
    android::binder::Status status =
            atm->getRootTaskInfo(WINDOWING_MODE_UNDEFINED, ACTIVITY_TYPE_HOME, &homeTasks);
    if (!status.isOk() || homeTasks.empty()) {
        ALOGW("No home task to show: %s", status.toString8().c_str());
        return Void();
    }
    // The home root task's top task: the launcher's
    atm->setFocusedTask(homeTasks.back());
    return Void();
}

Return<void> WaydroidTask::getAppName(const hidl_string& packageName, getAppName_cb _hidl_cb) {
    android::String16 AppName;
    if (mPlatform == nullptr) {
        sp<IBinder> binderPlatform = android::defaultServiceManager()->getService(android::String16("waydroidplatform"));
        if (binderPlatform != nullptr)
            mPlatform = android::interface_cast<IPlatform>(binderPlatform);
    }
    if (mPlatform != nullptr)
        mPlatform->getAppName(android::String16(packageName.c_str()), &AppName);
    android::String8 AppName8(AppName);
#if __ANDROID_API__ >= 34
    const char* OutAppName = AppName8.c_str();
#else
    const char* OutAppName = AppName8.string();
#endif
    if (strlen(OutAppName) == 0)
        OutAppName = packageName.c_str();
    _hidl_cb(OutAppName);
    return Void();
}

}  // namespace implementation
}  // namespace V1_0
}  // namespace task
}  // namespace waydroid
}  // namespace vendor
