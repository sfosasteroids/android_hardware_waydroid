#ifndef AIDL_GENERATED_ANDROID_APP_BP_ACTIVITY_TASK_MANAGER_H_
#define AIDL_GENERATED_ANDROID_APP_BP_ACTIVITY_TASK_MANAGER_H_

#include <binder/IBinder.h>
#include <binder/IInterface.h>
#include <utils/Errors.h>
#include <android/app/IActivityTaskManager.h>

namespace android {

namespace app {

class BpActivityTaskManager : public ::android::BpInterface<IActivityTaskManager> {
public:
  explicit BpActivityTaskManager(const ::android::sp<::android::IBinder>& _aidl_impl);
  virtual ~BpActivityTaskManager() = default;
  ::android::binder::Status setFocusedTask(int32_t taskId) override;
  ::android::binder::Status removeTask(int32_t taskId, bool* _aidl_return) override;
  ::android::binder::Status removeAllVisibleRecentTasks() override;
  ::android::binder::Status getTaskBounds(int32_t taskId, int32_t* left, int32_t* top, int32_t* right, int32_t* bottom) override;
  ::android::binder::Status startActivityFromRecents(int32_t taskId, int32_t* _aidl_return) override;
  ::android::binder::Status resizeTask(int32_t taskId, int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t resizeMode, bool* _aidl_return) override;
  ::android::binder::Status getRootTaskInfo(int32_t windowingMode, int32_t activityType, ::std::vector<int32_t>* childTaskIds) override;
};  // class BpActivityTaskManager

}  // namespace app

}  // namespace android

#endif  // AIDL_GENERATED_ANDROID_APP_BP_ACTIVITY_TASK_MANAGER_H_
