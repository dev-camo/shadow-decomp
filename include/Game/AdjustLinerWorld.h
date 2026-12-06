#ifndef GAME_ADJUSTLINERWORLD_H
#define GAME_ADJUSTLINERWORLD_H

#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::AdjustLinerWorld (class name from RTTI): the camera adjuster with the id 1 in
 * PJSCameraFactory. It adds no members (Create allocates 0xB0 bytes). The virtual functions are
 * declared in the order of its vtable (0x8053C38C). */
class AdjustLinerWorld : public SonicteamUSA::System::Camera::CameraAdjust {
  public:
    /* Expanded in Create; no out-of-line copy exists. */
    AdjustLinerWorld(const UnkCameraParams_8000B31C &params) : CameraAdjust(params) {}
    /* Creates an adjuster with new (0x801CFB30; name inferred). PJSCameraFactory's constructor
     * registers it with the id 1 (0x801D0660). */
    static SonicteamUSA::System::Camera::CameraAdjust *
    Create(const UnkCameraParams_8000B31C &params);

    /* Returns 1 (0x801CFB28). */
    virtual int UnkSlot0();
    /* Does nothing (0x801CFC70). */
    virtual void UnkSlot1(const UnkCameraModePoints_8000AA70 *points,
                          SonicteamUSA::System::Camera::CameraMode *mode);
    /* 0x801CFB80. */
    virtual void UnkSlot2(SonicteamUSA::System::Camera::CameraMode *mode, float arg1);
    /* 0x801CFC74. */
    virtual ~AdjustLinerWorld();
};
CHECK_SIZEOF(AdjustLinerWorld, 0xB0);

} // namespace PJSCamera

#endif
