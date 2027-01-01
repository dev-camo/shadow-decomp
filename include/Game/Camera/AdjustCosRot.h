#ifndef GAME_CAMERA_ADJUSTCOSROT_H
#define GAME_CAMERA_ADJUSTCOSROT_H

#include "Game/Camera/CameraAdjust.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::AdjustCosRot (class name from RTTI): the adjuster that turns the camera around the
 * target, about the up direction. The rate follows half a cosine wave, so that the movement starts
 * and ends slowly. */
class AdjustCosRot : public SonicteamUSA::System::Camera::CameraAdjust {
  public:
    /* 0x80358F04. */
    AdjustCosRot(const SonicteamUSA::System::Camera::CameraAdjustParam &params);
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraAdjust *
    Create(const SonicteamUSA::System::Camera::CameraAdjustParam &params);

    virtual int GetId();
    virtual void OnStart(const SonicteamUSA::System::Camera::CameraView *view,
                         SonicteamUSA::System::Camera::CameraMode *mode);
    virtual void AdjustPoints(SonicteamUSA::System::Camera::CameraMode *mode, float dt);
    virtual float GetPositionRate(float currentSec, float sec);
    virtual ~AdjustCosRot();

    /* As in AdjustLinerLocal (names inferred). */
    /* 0xB0 */ Vector3 m_startOffset;
    /* 0xBC */ Vector3 m_direction;
    /* 0xC8 */ float m_distance;
};
CHECK_SIZEOF_GC(AdjustCosRot, 0xCC);
CHECK_SIZEOF_PS2(AdjustCosRot, 0x120);

} // namespace PJSCamera

#endif
