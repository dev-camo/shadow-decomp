#ifndef GAME_CAMERA_CAMERAMODEFREE_H
#define GAME_CAMERA_CAMERAMODEFREE_H

#include "Game/Camera/PJSCameraMode.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeFree (class name from RTTI): a camera that the first pad moves and turns
 * freely. The input of player 1 is ignored meanwhile. PJSCameraFactory registers the mode, but
 * nothing in the GameCube releases asks for it. Create allocates 0xB0 bytes. The virtual functions
 * are declared in the order of its vtable (0x8053C078). */
class CameraModeFree : public PJSCameraMode {
  public:
    /* Defined in the class (inferred): Create constructs the mode in place (0x801C18BC-0x801C18D0)
     * and the file has no out-of-line copy. */
    CameraModeFree(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex)
        : PJSCameraMode(params, unitIndex), m_moveSpeed(2.5f) {}
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns Mode::Free (0x801C1884). */
    virtual int GetId();
    /* 0x801C1A68. */
    virtual void OnUpdate(float dt, SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C1998. */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C18EC. */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C1D40. */
    virtual ~CameraModeFree();

    /* How far the camera moves in an update (2.5 after construction). The E3 2005 prototype
     * (G9SJ8P) displays it as "Move Speed" (0x80219CB0; name inferred from this label). */
    /* 0xAC */ float m_moveSpeed;
};
CHECK_OFFSETOF_GC(CameraModeFree, m_moveSpeed, 0xAC);
CHECK_SIZEOF_GC(CameraModeFree, 0xB0);
CHECK_SIZEOF_PS2(CameraModeFree, 0xE0);

} // namespace PJSCamera

#endif
