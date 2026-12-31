#ifndef GAME_PLAYER_PLAYERCONTROLBUKUU_H
#define GAME_PLAYER_PLAYERCONTROLBUKUU_H

#include "Game/Player/PlayerControl.h"
#include "Game/System/BitSet.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraRequest;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

namespace Player {
namespace Control {

/* Player::Control::Bukuu (class name from RTTI): the control with which the user moves the player
 * freely through the air, 0x20 bytes (see Update; "bukuu" is Japanese for flying). The names of the
 * members are inferred. */
class Bukuu : public ControlBase {
  public:
    Bukuu(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Bukuu();
    /* Sends the player a ClrVelocityCommand, a Player::StartExternalControlCommand with 0 and a
     * Player::SetMotionCommand with STATE_AIR_SHOT and 0.0f (all with 2 as the base constructor's
     * second argument). When the player is a Player::Player, keeps in m_cameraRequest what
     * CreateCameraRequest makes, with 0x401, from the camera mode that CreateCameraMode creates for
     * 3, 0 and the m_userID of the player. Then calls PlayerBase::SetInvincible for the player with
     * true and clears m_flags. Neither argument is read. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Sends the player a Player::EndExternalControlCommand (with 2), resets m_cameraRequest with
     * ReleaseCameraRequest when the player is a Player::Player and calls PlayerBase::SetInvincible
     * for the player with false. The argument is not read. */
    virtual void Finalize(Type::Id nextId);
    virtual void Update(float dt);

    /* Allocates a Bukuu for the player and constructs it only when the allocation succeeds;
     * returns the result, which is null when it fails (name inferred, as Approach::Create). */
    static ControlBase *Create(const boost::shared_ptr<PlayerBase> &player);

    /* "Bukuu", which the constructor passes to the base (name inferred). */
    static const char *s_name;

    /* 0x14 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraRequest> m_cameraRequest;
    /* Bit 0 is set once Update has seen the player in the behaviour ExternalControl; Initialize
     * clears it. */
    /* 0x1C */ BitSet32 m_flags;
};
CHECK_SIZEOF(Bukuu, 0x20);

} // namespace Control
} // namespace Player

#endif
