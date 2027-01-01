#ifndef GAME_CAMERA_CAMERATARGETINFO_H
#define GAME_CAMERA_CAMERATARGETINFO_H

#include "Game/Math/Vector3.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {

/* SonicteamUSA::System::Camera::CameraTargetInfo (class name from RTTI, no bases): what the camera
 * of a unit looks at. The game fills it from the player, or for the position and the velocity from
 * the vehicle that the player drives (UpdateCameraTargets in PlayerPostManager.cpp). The names
 * of all members but the position are inferred from there. */
class CameraTargetInfo {
  public:
    CameraTargetInfo();

    /* The name follows the text "CameraTargetPos is NAN!", which the stage camera of the North
     * American Xbox release prints when one of the three floats is not a number (0x162080, USA
     * (GUPE8P) 0x801CB408). */
    /* 0x00 */ Vector3 m_cameraTargetPos;
    /* 0x0C */ Vector3 m_velocity;
    /* The player's own up and forward directions. */
    /* 0x18 */ Vector3 m_up;
    /* 0x24 */ Vector3 m_forward;
    /* The direction against the gravity, which the fixed camera modes give to their view. */
    /* 0x30 */ Vector3 m_worldUp;
    /* 0x3C: vtable */

    /* Sets the default values, for the constructor of the derived class (name inferred). */
    virtual void Reset() = 0;
    /* Copies other, which has to be of the same derived class (name inferred). That the parameter
     * is a pointer to this class is inferred as well. */
    virtual void Copy(const CameraTargetInfo *other) = 0;
    virtual ~CameraTargetInfo();
};
CHECK_SIZEOF_GC(CameraTargetInfo, 0x40);

} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

#endif
