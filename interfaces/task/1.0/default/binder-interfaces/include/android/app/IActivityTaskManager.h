#ifndef AIDL_GENERATED_ANDROID_APP_I_ACTIVITY_TASK_MANAGER_H_
#define AIDL_GENERATED_ANDROID_APP_I_ACTIVITY_TASK_MANAGER_H_

#include <binder/IBinder.h>
#include <binder/IInterface.h>
#include <binder/Status.h>
#include <cstdint>
#include <vector>
#include <utils/StrongPointer.h>

namespace android {

namespace app {

class IActivityTaskManager : public ::android::IInterface {
public:
  DECLARE_META_INTERFACE(ActivityTaskManager)
  virtual ::android::binder::Status setFocusedTask(int32_t taskId) = 0;
  virtual ::android::binder::Status removeTask(int32_t taskId, bool* _aidl_return) = 0;
  virtual ::android::binder::Status removeAllVisibleRecentTasks() = 0;
  // getTaskBounds(int taskId): empty for a task not in the hierarchy
  virtual ::android::binder::Status getTaskBounds(int32_t taskId, int32_t* left, int32_t* top, int32_t* right, int32_t* bottom) = 0;
  // startActivityFromRecents(int taskId, in Bundle options), options null
  virtual ::android::binder::Status startActivityFromRecents(int32_t taskId, int32_t* _aidl_return) = 0;
  // resizeTask(int taskId, in Rect bounds, int resizeMode)
  virtual ::android::binder::Status resizeTask(int32_t taskId, int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t resizeMode, bool* _aidl_return) = 0;
  // getRootTaskInfo(int windowingMode, int activityType): its childTaskIds
  virtual ::android::binder::Status getRootTaskInfo(int32_t windowingMode, int32_t activityType, ::std::vector<int32_t>* childTaskIds) = 0;
};  // class IActivityTaskManager

class IActivityTaskManagerDefault : public IActivityTaskManager {
public:
  ::android::IBinder* onAsBinder() override;
  ::android::binder::Status setFocusedTask(int32_t taskId) override;
  ::android::binder::Status removeTask(int32_t taskId, bool* _aidl_return) override;
  ::android::binder::Status removeAllVisibleRecentTasks() override;
  ::android::binder::Status getTaskBounds(int32_t taskId, int32_t* left, int32_t* top, int32_t* right, int32_t* bottom) override;
  ::android::binder::Status startActivityFromRecents(int32_t taskId, int32_t* _aidl_return) override;
  ::android::binder::Status resizeTask(int32_t taskId, int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t resizeMode, bool* _aidl_return) override;
  ::android::binder::Status getRootTaskInfo(int32_t windowingMode, int32_t activityType, ::std::vector<int32_t>* childTaskIds) override;

};

}  // namespace app

}  // namespace android

#endif  // AIDL_GENERATED_ANDROID_APP_I_ACTIVITY_TASK_MANAGER_H_
