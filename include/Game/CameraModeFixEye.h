#ifndef GAME_CAMERAMODEFIXEYE_H
#define GAME_CAMERAMODEFIXEYE_H

#include "Game/PJSCameraMode.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeFixEye (class name from RTTI): a camera mode that keeps its eye and takes
 * its look point from the target information of its camera unit. It adds no members (Create
 * allocates 0xAC bytes). The virtual functions are declared in the order of its vtable
 * (0x8053BF78). */
class CameraModeFixEye : public PJSCameraMode {
  public:
    /* 0x801C0C3C. */
    CameraModeFixEye(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);
    /* Creates a mode with new (0x801C0AE8; name inferred). PJSCameraFactory's constructor
     * registers it with the id 7 (0x801D0574). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns 7, the id of this mode in PJSCameraFactory (0x801C0AE0). */
    virtual int GetId();
    /* 0x801C0B40. */
    virtual void OnUpdate(SonicteamUSA::System::Camera::CameraRequest *request, float dt);
    /* Do nothing (0x801C0B3C, 0x801C0B38). */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C0BE4. */
    virtual ~CameraModeFixEye();
};
CHECK_SIZEOF(CameraModeFixEye, 0xAC);

} // namespace PJSCamera

#endif
