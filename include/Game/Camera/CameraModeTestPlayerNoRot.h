#ifndef GAME_CAMERA_CAMERAMODETESTPLAYERNOROT_H
#define GAME_CAMERA_CAMERAMODETESTPLAYERNOROT_H

#include "Game/Camera/PJSCameraMode.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeTestPlayerNoRot (class name from RTTI): a camera that moves with the player
 * of its camera unit and turns around the player only with the second stick of the first pad. Only
 * Player::PlayerControlBukuu asks for it. Create allocates 0xB8 bytes. The virtual functions are
 * declared in the order of its vtable (0x8053C220). */
class CameraModeTestPlayerNoRot : public PJSCameraMode {
  public:
    /* 0x801C68AC. */
    CameraModeTestPlayerNoRot(const SonicteamUSA::System::Camera::CameraModeParam *params,
                              int unitIndex);
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns Mode::TestPlayerNoRot (0x801C64AC). */
    virtual int GetId();
    /* 0x801C65C0. */
    virtual void OnUpdate(float dt, SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C6508. */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* Does nothing (0x801C6504). */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C6854. */
    virtual ~CameraModeTestPlayerNoRot();

    /* The eye as seen from the player. The constructor does not set it, and OnUpdate reads it even
     * when OnSwitchOn did not store it. */
    /* 0xAC */ Vector3 m_eyeOffset;
};
CHECK_OFFSETOF_GC(CameraModeTestPlayerNoRot, m_eyeOffset, 0xAC);
CHECK_SIZEOF_GC(CameraModeTestPlayerNoRot, 0xB8);
CHECK_SIZEOF_PS2(CameraModeTestPlayerNoRot, 0xE0);

} // namespace PJSCamera

#endif
