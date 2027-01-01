#ifndef GAME_CAMERA_CAMERAMODEUSER_H
#define GAME_CAMERA_CAMERAMODEUSER_H

#include "Game/System/Callback.h"
#include "Game/Camera/CameraMode.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraModeUser (class name from RTTI): the camera mode without a
 * behavior of its own. It calls the callbacks that its creator sets, and the creator's update
 * callback works out the view. */
class CameraModeUser : public CameraMode {
  public:
    /* The arguments of the update callback (class name from RTTI; member names inferred). */
    class UpdateEventArgs {
      public:
        /* 0x0 */ float m_dt;
        /* 0x4 */ CameraRequest *m_request;
    };
    /* The arguments of the two switch callbacks (class name from RTTI; member name inferred). */
    class SwitchEventArgs {
      public:
        /* 0x0 */ CameraRequest *m_request;
    };

    CameraModeUser(const CameraModeParam *params, int unitIndex);

    /* The create function that CameraFactory registers (name inferred). */
    static CameraMode *Create(const CameraModeParam *params, int unitIndex);

    virtual int GetId();
    /* The three functions call the callback of their kind unless it is empty. */
    virtual void OnUpdate(float dt, CameraRequest *request);
    virtual void OnSwitchOn(CameraRequest *request);
    virtual void OnSwitchOff(CameraRequest *request);
    virtual ~CameraModeUser();

    /* 0xAC */ CallbackSlot<void, SwitchEventArgs &> m_switchOnCallback;
    /* 0xB8 */ CallbackSlot<void, SwitchEventArgs &> m_switchOffCallback;
    /* 0xC4 */ CallbackSlot<void, UpdateEventArgs &> m_updateCallback;
};
CHECK_SIZEOF(CameraModeUser::UpdateEventArgs, 0x8);
CHECK_SIZEOF(CameraModeUser::SwitchEventArgs, 0x4);
CHECK_OFFSETOF_GC(CameraModeUser, m_switchOnCallback, 0xAC);
CHECK_OFFSETOF_GC(CameraModeUser, m_switchOffCallback, 0xB8);
CHECK_OFFSETOF_GC(CameraModeUser, m_updateCallback, 0xC4);
CHECK_SIZEOF_GC(CameraModeUser, 0xD0);
CHECK_SIZEOF_PS2(CameraModeUser, 0x100);

/* Create and release a camera mode that runs the callbacks which the caller sets afterwards (see
 * CreateCameraMode and ReleaseCameraMode; names inferred). */
boost::shared_ptr<CameraModeUser> CreateCameraModeUser(const CameraModeParam *params,
                                                       int unitIndex);
void ReleaseCameraModeUser(boost::shared_ptr<CameraModeUser> &mode);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

typedef SonicteamUSA::System::Camera::CameraModeUser::UpdateEventArgs CameraUpdateEventArgs;

/* The type of CameraModeUser's update callback (name inferred). */
typedef boost::function1<void, CameraUpdateEventArgs &> CameraUpdateCallback;

/* The type of CameraModeUser's switch callbacks (name inferred). */
typedef boost::function1<void, SonicteamUSA::System::Camera::CameraModeUser::SwitchEventArgs &>
    CameraSwitchCallback;

#endif
