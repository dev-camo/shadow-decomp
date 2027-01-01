#ifndef GAME_CAMERA_PJSCAMERATARGETINFO_H
#define GAME_CAMERA_PJSCAMERATARGETINFO_H

#include "Game/Camera/CameraTargetInfo.h"
#include "Game/Player/PlayerStatus.h"
#include "Game/Math/Geometry.h"
#include "layout_check.h"

namespace PJSCamera {

/* PJSCamera::PJSCameraTargetInfo (class name from RTTI, with CameraTargetInfo as its only base):
 * the target information of this game, which PJSCameraFactory creates. */
class PJSCameraTargetInfo : public SonicteamUSA::System::Camera::CameraTargetInfo {
  public:
    PJSCameraTargetInfo();

    virtual void Reset();
    virtual void Copy(const SonicteamUSA::System::Camera::CameraTargetInfo *other);
    virtual ~PJSCameraTargetInfo();

    /* PlayerBase::m_status of the player (name inferred). */
    /* 0x40 */ Player::PlayerStatusFlags m_playerStatus;
    /* The player's sub stick (name inferred), which stays 0 while play is stopped or the player
     * ignores the input. The stage camera takes a squared length of 0.0001 or more for a movement
     * of the stick. */
    /* 0x4C */ Vector2 m_subStick;
};
CHECK_OFFSETOF_GC(PJSCameraTargetInfo, m_playerStatus, 0x40);
CHECK_OFFSETOF_GC(PJSCameraTargetInfo, m_subStick, 0x4C);
CHECK_SIZEOF_GC(PJSCameraTargetInfo, 0x54);
CHECK_SIZEOF_PS2(PJSCameraTargetInfo, 0x80);

} // namespace PJSCamera

#endif
