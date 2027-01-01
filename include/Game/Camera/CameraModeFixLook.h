#ifndef GAME_CAMERA_CAMERAMODEFIXLOOK_H
#define GAME_CAMERA_CAMERAMODEFIXLOOK_H

#include "Game/Camera/PJSCameraCollision.h"
#include "Game/Camera/PJSCameraMode.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeFixLook (class name from RTTI): a camera that stands behind the target of
 * its camera unit and looks past it at the look point of its parameters. Create allocates 0xBC
 * bytes. The virtual functions are declared in the order of its vtable (0x8053BFF8). */
class CameraModeFixLook : public PJSCameraMode {
  public:
    /* 0x801C12A0: takes the view from the mode's copy of the parameters, and the two offsets from
     * the first two of its m_float. */
    CameraModeFixLook(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns Mode::FixLook (0x801C0FE0). */
    virtual int GetId();
    /* 0x801C1134. */
    virtual void OnUpdate(float dt, SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C103C. */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* Does nothing (0x801C1038). */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C1238. */
    virtual ~CameraModeFixLook();

    /* How far the eye is behind a point above the target, and how far this point is above the
     * target, along the target's up direction. The E3 2005 prototype (G9SJ8P) displays them as
     * "BehindOfst" and "HeadOfst" (0x802192A4; names inferred from these labels). */
    /* 0xAC */ float m_behindOffset;
    /* 0xB0 */ float m_headOffset;
    /* The collision process that OnSwitchOn chose. Null when the request wants none or its
     * allocation failed. */
    /* 0xB4 */ boost::shared_ptr<Collision::ProcessBase> m_process;

  private:
    /* Reconstruction safeguards: the native copy and assignment are not recovered. */
    CameraModeFixLook(const CameraModeFixLook &);
    CameraModeFixLook &operator=(const CameraModeFixLook &);
};
CHECK_OFFSETOF_GC(CameraModeFixLook, m_behindOffset, 0xAC);
CHECK_OFFSETOF_GC(CameraModeFixLook, m_headOffset, 0xB0);
CHECK_OFFSETOF_GC(CameraModeFixLook, m_process, 0xB4);
CHECK_SIZEOF_GC(CameraModeFixLook, 0xBC);
CHECK_SIZEOF_PS2(CameraModeFixLook, 0xE0);

} // namespace PJSCamera

#endif
