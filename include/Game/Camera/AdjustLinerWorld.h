#ifndef GAME_CAMERA_ADJUSTLINERWORLD_H
#define GAME_CAMERA_ADJUSTLINERWORLD_H

#include "Game/Camera/CameraAdjust.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::AdjustLinerWorld (class name from RTTI): the adjuster that moves the eye and the look
 * point each in a straight line. */
class AdjustLinerWorld : public SonicteamUSA::System::Camera::CameraAdjust {
  public:
    /* Expanded in Create; no out-of-line copy exists. */
    AdjustLinerWorld(const SonicteamUSA::System::Camera::CameraAdjustParam &params)
        : CameraAdjust(params) {}
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraAdjust *
    Create(const SonicteamUSA::System::Camera::CameraAdjustParam &params);

    virtual int GetId();
    virtual void OnStart(const SonicteamUSA::System::Camera::CameraView *view,
                         SonicteamUSA::System::Camera::CameraMode *mode);
    virtual void AdjustPoints(SonicteamUSA::System::Camera::CameraMode *mode, float dt);
    virtual ~AdjustLinerWorld();
};
CHECK_SIZEOF_GC(AdjustLinerWorld, 0xB0);
CHECK_SIZEOF_PS2(AdjustLinerWorld, 0xF0);

} // namespace PJSCamera

#endif
