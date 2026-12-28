#ifndef GAME_CAMERAMODETESTPLAYERNOROT_H
#define GAME_CAMERAMODETESTPLAYERNOROT_H

#include "Game/PJSCameraMode.h"
#include "Game/Geometry.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::CameraModeTestPlayerNoRot (class name from RTTI): a camera mode that keeps its eye at
 * an offset from the position of the character info that PlayerManager::GetPlayerByUser returns for
 * the mode's m_unitIndex and turns that offset with the floats of the first element of
 * fn_80051734's object. Create allocates 0xB8 bytes. The virtual functions are declared in the
 * order of its vtable (0x8053C220). */
class CameraModeTestPlayerNoRot : public PJSCameraMode {
  public:
    /* 0x801C68AC. */
    CameraModeTestPlayerNoRot(const SonicteamUSA::System::Camera::CameraModeParam *params,
                              int unitIndex);
    /* Creates a mode with new (0x801C64B4; name inferred). PJSCameraFactory's constructor
     * registers it with the id 3 and the name "TestPlayerNoRot" (0x801D0520). */
    static SonicteamUSA::System::Camera::CameraMode *
    Create(const SonicteamUSA::System::Camera::CameraModeParam *params, int unitIndex);

    /* Returns 3, the id of this mode in PJSCameraFactory (0x801C64AC). */
    virtual int GetId();
    /* 0x801C65C0. */
    virtual void OnUpdate(SonicteamUSA::System::Camera::CameraRequest *request, float dt);
    /* 0x801C6508. */
    virtual void OnSwitchOn(SonicteamUSA::System::Camera::CameraRequest *request);
    /* Does nothing (0x801C6504). */
    virtual void OnSwitchOff(SonicteamUSA::System::Camera::CameraRequest *request);
    /* 0x801C6854. */
    virtual ~CameraModeTestPlayerNoRot();

    /* The eye minus the position of the character info that OnUpdate or OnSwitchOn looks up, stored
     * by each of them. The constructor does not initialise it, and OnUpdate reads it without
     * checking that OnSwitchOn stored it, so the update assumes it was initialised. */
    /* 0xAC */ Vector3 field_0xAC;
};
CHECK_OFFSETOF(CameraModeTestPlayerNoRot, field_0xAC, 0xAC);
CHECK_SIZEOF(CameraModeTestPlayerNoRot, 0xB8);

} // namespace PJSCamera

#endif
