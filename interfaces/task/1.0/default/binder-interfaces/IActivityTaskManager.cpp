#include <android/app/IActivityTaskManager.h>
#include <android/app/BpActivityTaskManager.h>

namespace android {

namespace app {

IMPLEMENT_META_INTERFACE(ActivityTaskManager, "android.app.IActivityTaskManager")

::android::IBinder* IActivityTaskManagerDefault::onAsBinder() {
  return nullptr;
}

::android::binder::Status IActivityTaskManagerDefault::setFocusedTask(int32_t) {
  return ::android::binder::Status::fromStatusT(::android::UNKNOWN_TRANSACTION);
}

::android::binder::Status IActivityTaskManagerDefault::removeTask(int32_t, bool* ) {
  return ::android::binder::Status::fromStatusT(::android::UNKNOWN_TRANSACTION);
}

::android::binder::Status IActivityTaskManagerDefault::removeAllVisibleRecentTasks() {
  return ::android::binder::Status::fromStatusT(::android::UNKNOWN_TRANSACTION);
}

::android::binder::Status IActivityTaskManagerDefault::startActivityFromRecents(int32_t, int32_t*) {
  return ::android::binder::Status::fromStatusT(::android::UNKNOWN_TRANSACTION);
}

::android::binder::Status IActivityTaskManagerDefault::getTaskBounds(int32_t, int32_t*, int32_t*, int32_t*, int32_t*) {
  return ::android::binder::Status::fromStatusT(::android::UNKNOWN_TRANSACTION);
}

::android::binder::Status IActivityTaskManagerDefault::resizeTask(int32_t, int32_t, int32_t, int32_t, int32_t, int32_t, bool*) {
  return ::android::binder::Status::fromStatusT(::android::UNKNOWN_TRANSACTION);
}

::android::binder::Status IActivityTaskManagerDefault::getRootTaskInfo(int32_t, int32_t, ::std::vector<int32_t>*) {
  return ::android::binder::Status::fromStatusT(::android::UNKNOWN_TRANSACTION);
}

}  // namespace app

}  // namespace android
#include <android/app/BpActivityTaskManager.h>
#include <binder/Parcel.h>
#include <android-base/macros.h>

namespace android {

namespace app {

BpActivityTaskManager::BpActivityTaskManager(const ::android::sp<::android::IBinder>& _aidl_impl)
    : BpInterface<IActivityTaskManager>(_aidl_impl){
}

::android::binder::Status BpActivityTaskManager::setFocusedTask(int32_t taskId) {
  ::android::Parcel _aidl_data;
  ::android::Parcel _aidl_reply;
  ::android::status_t _aidl_ret_status = ::android::OK;
  ::android::binder::Status _aidl_status;
  _aidl_ret_status = _aidl_data.writeInterfaceToken(getInterfaceDescriptor());
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_data.writeInt32(taskId);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = remote()->transact(::android::IBinder::FIRST_CALL_TRANSACTION + 20 /* setFocusedTask */, _aidl_data, &_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_status.readFromParcel(_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  if (!_aidl_status.isOk()) {
    return _aidl_status;
  }
  _aidl_error:
  _aidl_status.setFromStatusT(_aidl_ret_status);
  return _aidl_status;
}

::android::binder::Status BpActivityTaskManager::removeTask(int32_t taskId, bool* _aidl_return) {
  ::android::Parcel _aidl_data;
  ::android::Parcel _aidl_reply;
  ::android::status_t _aidl_ret_status = ::android::OK;
  ::android::binder::Status _aidl_status;
  _aidl_ret_status = _aidl_data.writeInterfaceToken(getInterfaceDescriptor());
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_data.writeInt32(taskId);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = remote()->transact(::android::IBinder::FIRST_CALL_TRANSACTION + 21 /* removeTask */, _aidl_data, &_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_status.readFromParcel(_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  if (!_aidl_status.isOk()) {
    return _aidl_status;
  }
  _aidl_ret_status = _aidl_reply.readBool(_aidl_return);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_error:
  _aidl_status.setFromStatusT(_aidl_ret_status);
  return _aidl_status;
}

::android::binder::Status BpActivityTaskManager::removeAllVisibleRecentTasks() {
  ::android::Parcel _aidl_data;
  ::android::Parcel _aidl_reply;
  ::android::status_t _aidl_ret_status = ::android::OK;
  ::android::binder::Status _aidl_status;
  _aidl_ret_status = _aidl_data.writeInterfaceToken(getInterfaceDescriptor());
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = remote()->transact(::android::IBinder::FIRST_CALL_TRANSACTION + 22 /* removeAllVisibleRecentTasks */, _aidl_data, &_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_status.readFromParcel(_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  if (!_aidl_status.isOk()) {
    return _aidl_status;
  }
  _aidl_error:
  _aidl_status.setFromStatusT(_aidl_ret_status);
  return _aidl_status;
}

::android::binder::Status BpActivityTaskManager::startActivityFromRecents(int32_t taskId, int32_t* _aidl_return) {
  ::android::Parcel _aidl_data;
  ::android::Parcel _aidl_reply;
  ::android::status_t _aidl_ret_status = ::android::OK;
  ::android::binder::Status _aidl_status;
  _aidl_ret_status = _aidl_data.writeInterfaceToken(getInterfaceDescriptor());
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_data.writeInt32(taskId);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  // in Bundle options: null
  _aidl_ret_status = _aidl_data.writeInt32(0);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = remote()->transact(::android::IBinder::FIRST_CALL_TRANSACTION + 13 /* startActivityFromRecents */, _aidl_data, &_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_status.readFromParcel(_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  if (!_aidl_status.isOk()) {
    return _aidl_status;
  }
  _aidl_ret_status = _aidl_reply.readInt32(_aidl_return);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_error:
  _aidl_status.setFromStatusT(_aidl_ret_status);
  return _aidl_status;
}

::android::binder::Status BpActivityTaskManager::getTaskBounds(int32_t taskId, int32_t* left, int32_t* top, int32_t* right, int32_t* bottom) {
  ::android::Parcel _aidl_data;
  ::android::Parcel _aidl_reply;
  ::android::status_t _aidl_ret_status = ::android::OK;
  ::android::binder::Status _aidl_status;
  int32_t nonNull = 0;
  *left = *top = *right = *bottom = 0;
  _aidl_ret_status = _aidl_data.writeInterfaceToken(getInterfaceDescriptor());
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_data.writeInt32(taskId);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = remote()->transact(::android::IBinder::FIRST_CALL_TRANSACTION + 31 /* getTaskBounds */, _aidl_data, &_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_status.readFromParcel(_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  if (!_aidl_status.isOk()) {
    return _aidl_status;
  }
  // Rect: non-null marker, then Rect.writeToParcel's fields
  _aidl_ret_status = _aidl_reply.readInt32(&nonNull);
  if (((_aidl_ret_status) != (::android::OK)) || !nonNull) {
    goto _aidl_error;
  }
  for (int32_t *v : {left, top, right, bottom}) {
    _aidl_ret_status = _aidl_reply.readInt32(v);
    if (((_aidl_ret_status) != (::android::OK))) {
      goto _aidl_error;
    }
  }
  _aidl_error:
  _aidl_status.setFromStatusT(_aidl_ret_status);
  return _aidl_status;
}

::android::binder::Status BpActivityTaskManager::resizeTask(int32_t taskId, int32_t left, int32_t top, int32_t right, int32_t bottom, int32_t resizeMode, bool* _aidl_return) {
  ::android::Parcel _aidl_data;
  ::android::Parcel _aidl_reply;
  ::android::status_t _aidl_ret_status = ::android::OK;
  ::android::binder::Status _aidl_status;
  _aidl_ret_status = _aidl_data.writeInterfaceToken(getInterfaceDescriptor());
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_data.writeInt32(taskId);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  // in Rect bounds: non-null marker, then Rect.writeToParcel's fields
  _aidl_ret_status = _aidl_data.writeInt32(1);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  for (int32_t v : {left, top, right, bottom}) {
    _aidl_ret_status = _aidl_data.writeInt32(v);
    if (((_aidl_ret_status) != (::android::OK))) {
      goto _aidl_error;
    }
  }
  _aidl_ret_status = _aidl_data.writeInt32(resizeMode);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = remote()->transact(::android::IBinder::FIRST_CALL_TRANSACTION + 48 /* resizeTask */, _aidl_data, &_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_status.readFromParcel(_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  if (!_aidl_status.isOk()) {
    return _aidl_status;
  }
  _aidl_ret_status = _aidl_reply.readBool(_aidl_return);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_error:
  _aidl_status.setFromStatusT(_aidl_ret_status);
  return _aidl_status;
}

::android::binder::Status BpActivityTaskManager::getRootTaskInfo(int32_t windowingMode, int32_t activityType, ::std::vector<int32_t>* childTaskIds) {
  ::android::Parcel _aidl_data;
  ::android::Parcel _aidl_reply;
  ::android::status_t _aidl_ret_status = ::android::OK;
  ::android::binder::Status _aidl_status;
  int32_t nonNull = 0;
  int32_t rect;
  childTaskIds->clear();
  _aidl_ret_status = _aidl_data.writeInterfaceToken(getInterfaceDescriptor());
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_data.writeInt32(windowingMode);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_data.writeInt32(activityType);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = remote()->transact(::android::IBinder::FIRST_CALL_TRANSACTION + 54 /* getRootTaskInfo */, _aidl_data, &_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_status.readFromParcel(_aidl_reply);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  if (!_aidl_status.isOk()) {
    return _aidl_status;
  }
  // RootTaskInfo (null without such a root task): non-null marker, then
  // its writeToParcel: bounds (typed Rect: marker and 4 ints), childTaskIds
  // (int array), the rest not needed
  _aidl_ret_status = _aidl_reply.readInt32(&nonNull);
  if (((_aidl_ret_status) != (::android::OK)) || !nonNull) {
    goto _aidl_error;
  }
  _aidl_ret_status = _aidl_reply.readInt32(&nonNull);
  if (((_aidl_ret_status) != (::android::OK))) {
    goto _aidl_error;
  }
  for (int i = 0; nonNull && i < 4; i++) {
    _aidl_ret_status = _aidl_reply.readInt32(&rect);
    if (((_aidl_ret_status) != (::android::OK))) {
      goto _aidl_error;
    }
  }
  _aidl_ret_status = _aidl_reply.readInt32Vector(childTaskIds);
  _aidl_error:
  _aidl_status.setFromStatusT(_aidl_ret_status);
  return _aidl_status;
}

}  // namespace app

}  // namespace android
#include <android/app/BnActivityTaskManager.h>
#include <binder/Parcel.h>

namespace android {

namespace app {

::android::status_t BnActivityTaskManager::onTransact(uint32_t _aidl_code, const ::android::Parcel& _aidl_data, ::android::Parcel* _aidl_reply, uint32_t _aidl_flags) {
  ::android::status_t _aidl_ret_status = ::android::OK;
  switch (_aidl_code) {
  case ::android::IBinder::FIRST_CALL_TRANSACTION + 20 /* setFocusedTask */:
  {
    int32_t in_taskId;
    if (!(_aidl_data.checkInterface(this))) {
      _aidl_ret_status = ::android::BAD_TYPE;
      break;
    }
    _aidl_ret_status = _aidl_data.readInt32(&in_taskId);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    ::android::binder::Status _aidl_status(setFocusedTask(in_taskId));
    _aidl_ret_status = _aidl_status.writeToParcel(_aidl_reply);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    if (!_aidl_status.isOk()) {
      break;
    }
  }
  break;
  case ::android::IBinder::FIRST_CALL_TRANSACTION + 21 /* removeTask */:
  {
    int32_t in_taskId;
    bool _aidl_return;
    if (!(_aidl_data.checkInterface(this))) {
      _aidl_ret_status = ::android::BAD_TYPE;
      break;
    }
    _aidl_ret_status = _aidl_data.readInt32(&in_taskId);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    ::android::binder::Status _aidl_status(removeTask(in_taskId, &_aidl_return));
    _aidl_ret_status = _aidl_status.writeToParcel(_aidl_reply);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    if (!_aidl_status.isOk()) {
      break;
    }
    _aidl_ret_status = _aidl_reply->writeBool(_aidl_return);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
  }
  break;
  case ::android::IBinder::FIRST_CALL_TRANSACTION + 22 /* removeAllVisibleRecentTasks */:
  {
    if (!(_aidl_data.checkInterface(this))) {
      _aidl_ret_status = ::android::BAD_TYPE;
      break;
    }
    ::android::binder::Status _aidl_status(removeAllVisibleRecentTasks());
    _aidl_ret_status = _aidl_status.writeToParcel(_aidl_reply);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    if (!_aidl_status.isOk()) {
      break;
    }
  }
  break;
  case ::android::IBinder::FIRST_CALL_TRANSACTION + 13 /* startActivityFromRecents */:
  {
    int32_t in_taskId;
    int32_t in_nonNull;
    int32_t _aidl_return;
    if (!(_aidl_data.checkInterface(this))) {
      _aidl_ret_status = ::android::BAD_TYPE;
      break;
    }
    _aidl_ret_status = _aidl_data.readInt32(&in_taskId);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    // Only null options are supported
    _aidl_ret_status = _aidl_data.readInt32(&in_nonNull);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    if (in_nonNull) {
      _aidl_ret_status = ::android::BAD_VALUE;
      break;
    }
    ::android::binder::Status _aidl_status(startActivityFromRecents(in_taskId, &_aidl_return));
    _aidl_ret_status = _aidl_status.writeToParcel(_aidl_reply);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    if (!_aidl_status.isOk()) {
      break;
    }
    _aidl_ret_status = _aidl_reply->writeInt32(_aidl_return);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
  }
  break;
  case ::android::IBinder::FIRST_CALL_TRANSACTION + 31 /* getTaskBounds */:
  {
    int32_t in_taskId;
    int32_t bounds[4];
    if (!(_aidl_data.checkInterface(this))) {
      _aidl_ret_status = ::android::BAD_TYPE;
      break;
    }
    _aidl_ret_status = _aidl_data.readInt32(&in_taskId);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    ::android::binder::Status _aidl_status(getTaskBounds(in_taskId, &bounds[0], &bounds[1], &bounds[2], &bounds[3]));
    _aidl_ret_status = _aidl_status.writeToParcel(_aidl_reply);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    if (!_aidl_status.isOk()) {
      break;
    }
    _aidl_ret_status = _aidl_reply->writeInt32(1);
    for (int32_t v : bounds) {
      if (((_aidl_ret_status) != (::android::OK))) {
        break;
      }
      _aidl_ret_status = _aidl_reply->writeInt32(v);
    }
  }
  break;
  case ::android::IBinder::FIRST_CALL_TRANSACTION + 48 /* resizeTask */:
  {
    int32_t in_taskId;
    int32_t in_nonNull;
    int32_t in_bounds[4];
    int32_t in_resizeMode;
    bool _aidl_return;
    if (!(_aidl_data.checkInterface(this))) {
      _aidl_ret_status = ::android::BAD_TYPE;
      break;
    }
    _aidl_ret_status = _aidl_data.readInt32(&in_taskId);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    _aidl_ret_status = _aidl_data.readInt32(&in_nonNull);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    if (!in_nonNull) {
      _aidl_ret_status = ::android::UNEXPECTED_NULL;
      break;
    }
    for (int32_t &v : in_bounds) {
      _aidl_ret_status = _aidl_data.readInt32(&v);
      if (((_aidl_ret_status) != (::android::OK))) {
        break;
      }
    }
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    _aidl_ret_status = _aidl_data.readInt32(&in_resizeMode);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    ::android::binder::Status _aidl_status(resizeTask(in_taskId, in_bounds[0], in_bounds[1], in_bounds[2], in_bounds[3], in_resizeMode, &_aidl_return));
    _aidl_ret_status = _aidl_status.writeToParcel(_aidl_reply);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
    if (!_aidl_status.isOk()) {
      break;
    }
    _aidl_ret_status = _aidl_reply->writeBool(_aidl_return);
    if (((_aidl_ret_status) != (::android::OK))) {
      break;
    }
  }
  break;
  default:
  {
    _aidl_ret_status = ::android::BBinder::onTransact(_aidl_code, _aidl_data, _aidl_reply, _aidl_flags);
  }
  break;
  }
  if (_aidl_ret_status == ::android::UNEXPECTED_NULL) {
    _aidl_ret_status = ::android::binder::Status::fromExceptionCode(::android::binder::Status::EX_NULL_POINTER).writeToParcel(_aidl_reply);
  }
  return _aidl_ret_status;
}

}  // namespace app

}  // namespace android
