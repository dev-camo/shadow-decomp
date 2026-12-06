#ifndef GAME_ADJUSTONLYAOV_H
#define GAME_ADJUSTONLYAOV_H

#include "Game/CameraAdjust.h"
#include "Game/CameraModeUser.h"
#include "Game/ExternalCameraRequest.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::AdjustOnlyAov (class name from RTTI): the camera adjuster with the id 3 in
 * PJSCameraFactory, registered under "OnlyAov". It adds no members (Create allocates 0xB0 bytes).
 * The virtual functions are declared in the order of its vtable (0x8053C3BC). */
class AdjustOnlyAov : public SonicteamUSA::System::Camera::CameraAdjust {
  public:
    /* Expanded in Create; no out-of-line copy exists. */
    AdjustOnlyAov(const UnkCameraParams_8000B31C &params) : CameraAdjust(params) {}
    /* Creates an adjuster with new (0x801CFCD4; name inferred). PJSCameraFactory's constructor
     * registers it with the id 3 (0x801D0690). */
    static SonicteamUSA::System::Camera::CameraAdjust *
    Create(const UnkCameraParams_8000B31C &params);

    /* Returns 3 (0x801CFCCC). */
    virtual int UnkSlot0();
    /* Does nothing (0x801CFD48). */
    virtual void UnkSlot1(const UnkCameraModePoints_8000AA70 *points,
                          SonicteamUSA::System::Camera::CameraMode *mode);
    /* 0x801CFD24. */
    virtual void UnkSlot2(SonicteamUSA::System::Camera::CameraMode *mode, float arg1);
    /* 0x801CFD4C. */
    virtual ~AdjustOnlyAov();
};
CHECK_SIZEOF(AdjustOnlyAov, 0xB0);

} // namespace PJSCamera

#endif
