#ifndef GAME_CAMERA_CAMERAMODETESTPLAYER_H
#define GAME_CAMERA_CAMERAMODETESTPLAYER_H

#include "Game/Camera/PJSCameraMode.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeTestPlayer (class name from RTTI): a camera that follows the player of its
 * camera unit and turns around the player with the second stick of the first pad. PJSCameraFactory
 * registers the mode, but nothing in the GameCube releases asks for it. It adds no members (Create
 * allocates 0xAC bytes). The virtual functions are declared in the order of its vtable
 * (0x8053C1E0). */
class CameraModeTestPlayer : public PJSCameraMode {
  public:
    /* Defined in the class (inferred): Create constructs the mode in place (0x801C60A0-0x801C60B0)
     * and the file has no out-of-line copy. */
    CameraModeTestPlayer(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex)
        : PJSCameraMode(params, unitIndex) {}
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns Mode::TestPlayer (0x801C6068). */
    virtual int GetId();
    /* 0x801C6118. */
    virtual void OnUpdate(float dt, SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C60CC. */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* Does nothing (0x801C60C8). */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C6454. */
    virtual ~CameraModeTestPlayer();
};
CHECK_SIZEOF_GC(CameraModeTestPlayer, 0xAC);
CHECK_SIZEOF_PS2(CameraModeTestPlayer, 0xD0);

} // namespace PJSCamera

#endif
