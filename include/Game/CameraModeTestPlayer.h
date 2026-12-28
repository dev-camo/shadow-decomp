#ifndef GAME_CAMERAMODETESTPLAYER_H
#define GAME_CAMERAMODETESTPLAYER_H

#include "Game/PJSCameraMode.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeTestPlayer (class name from RTTI): a camera mode that follows the character
 * info that PlayerManager::GetPlayerByUser returns for the mode's m_unitIndex, turned with the
 * floats of the first element of fn_80051734's object. It adds no members (Create allocates 0xAC
 * bytes). The virtual functions are declared in the order of its vtable (0x8053C1E0). */
class CameraModeTestPlayer : public PJSCameraMode {
  public:
    /* Defined in the class (inferred): Create constructs the mode in place (0x801C60A0-0x801C60B0)
     * and the file has no out-of-line copy. */
    CameraModeTestPlayer(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex)
        : PJSCameraMode(params, unitIndex) {}
    /* Creates a mode with new (0x801C6070; name inferred). PJSCameraFactory's constructor
     * registers it with the id 2 and the name "TestPlayer" (0x801D0504). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns 2, the id of this mode in PJSCameraFactory (0x801C6068). */
    virtual int GetId();
    /* 0x801C6118. */
    virtual void OnUpdate(SonicteamUSA::System::Camera::CameraRequest *request, float dt);
    /* 0x801C60CC. */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* Does nothing (0x801C60C8). */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C6454. */
    virtual ~CameraModeTestPlayer();
};
CHECK_SIZEOF(CameraModeTestPlayer, 0xAC);

} // namespace PJSCamera

#endif
