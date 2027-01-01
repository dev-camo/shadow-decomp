#ifndef GAME_CAMERA_CAMERAMODEFIXEYE_H
#define GAME_CAMERA_CAMERAMODEFIXEYE_H

#include "Game/Camera/PJSCameraMode.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeFixEye (class name from RTTI): a camera that stays at the eye of its
 * parameters and looks at the target of its camera unit. It adds no members (Create allocates 0xAC
 * bytes). The virtual functions are declared in the order of its vtable (0x8053BF78). */
class CameraModeFixEye : public PJSCameraMode {
  public:
    /* 0x801C0C3C. */
    CameraModeFixEye(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns Mode::FixEye (0x801C0AE0). */
    virtual int GetId();
    /* 0x801C0B40. */
    virtual void OnUpdate(float dt, SonicteamUSA::System::Camera::CameraRequest *request);
    /* Do nothing (0x801C0B3C, 0x801C0B38). */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C0BE4. */
    virtual ~CameraModeFixEye();
};
CHECK_SIZEOF_GC(CameraModeFixEye, 0xAC);
CHECK_SIZEOF_PS2(CameraModeFixEye, 0xD0);

} // namespace PJSCamera

#endif
