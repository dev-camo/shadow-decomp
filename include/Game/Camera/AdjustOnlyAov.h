#ifndef GAME_CAMERA_ADJUSTONLYAOV_H
#define GAME_CAMERA_ADJUSTONLYAOV_H

#include "Game/Camera/CameraAdjust.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::AdjustOnlyAov (class name from RTTI): the adjuster that takes the eye, the look point
 * and the roll of the mode at once, so that only the angle of view and the up direction change
 * gradually. */
class AdjustOnlyAov : public SonicteamUSA::System::Camera::CameraAdjust {
  public:
    /* Expanded in Create; no out-of-line copy exists. */
    AdjustOnlyAov(const SonicteamUSA::System::Camera::CameraAdjustParam &params)
        : CameraAdjust(params) {}
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraAdjust *
    Create(const SonicteamUSA::System::Camera::CameraAdjustParam &params);

    virtual int GetId();
    virtual void OnStart(const SonicteamUSA::System::Camera::CameraView *view,
                         SonicteamUSA::System::Camera::CameraMode *mode);
    virtual void AdjustPoints(SonicteamUSA::System::Camera::CameraMode *mode, float dt);
    virtual ~AdjustOnlyAov();
};
CHECK_SIZEOF_GC(AdjustOnlyAov, 0xB0);
CHECK_SIZEOF_PS2(AdjustOnlyAov, 0xF0);

} // namespace PJSCamera

#endif
