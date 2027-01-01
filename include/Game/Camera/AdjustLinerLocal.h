#ifndef GAME_CAMERA_ADJUSTLINERLOCAL_H
#define GAME_CAMERA_ADJUSTLINERLOCAL_H

#include "Game/Camera/CameraAdjust.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::AdjustLinerLocal (class name from RTTI): the adjuster that moves the eye in a straight
 * line relative to the target, so that the camera follows the target meanwhile. */
class AdjustLinerLocal : public SonicteamUSA::System::Camera::CameraAdjust {
  public:
    /* 0x801CFAEC. */
    AdjustLinerLocal(const SonicteamUSA::System::Camera::CameraAdjustParam &params);
    /* The create function that PJSCameraFactory registers (name inferred). */
    static SonicteamUSA::System::Camera::CameraAdjust *
    Create(const SonicteamUSA::System::Camera::CameraAdjustParam &params);

    virtual int GetId();
    virtual void OnStart(const SonicteamUSA::System::Camera::CameraView *view,
                         SonicteamUSA::System::Camera::CameraMode *mode);
    virtual void AdjustPoints(SonicteamUSA::System::Camera::CameraMode *mode, float dt);
    virtual ~AdjustLinerLocal();

    /* The start view: the eye relative to the target, the direction from the eye to the look point
     * and the distance between these two (names inferred). */
    /* 0xB0 */ Vector3 m_startOffset;
    /* 0xBC */ Vector3 m_direction;
    /* 0xC8 */ float m_distance;
};
CHECK_SIZEOF_GC(AdjustLinerLocal, 0xCC);
CHECK_SIZEOF_PS2(AdjustLinerLocal, 0x120);

} // namespace PJSCamera

#endif
