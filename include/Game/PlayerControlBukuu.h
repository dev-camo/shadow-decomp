#ifndef GAME_PLAYERCONTROLBUKUU_H
#define GAME_PLAYERCONTROLBUKUU_H

#include "Game/PlayerControl.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
struct CameraRequest;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

namespace Player {
namespace Control {

/* Player::Control::Bukuu (class name from RTTI, with Player::Control::ControlBase as its only
 * base): the control with id 5, 0x20 bytes. Its Update moves the player by sending it position
 * commands (see Update). Member names are inferred. */
class Bukuu : public ControlBase {
  public:
    Bukuu(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Bukuu();
    /* Sends the player a ClrVelocityCommand, a Player::StartExternalControlCommand with 0 and a
     * Player::SetMotionCommand with 0x23 and 0.0f (all with 2 as the base constructor's second
     * argument). When the player is a Player::Player, keeps in m_cameraEntry what fn_8026F464
     * makes, with 0x401, from the camera mode that fn_8026F6A4 creates for 3, 0 and the word at
     * 0x54 of the player. Then calls PlayerBase::SetInvincible for the player with true and clears
     * m_flags. Neither argument is read. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Sends the player a Player::EndExternalControlCommand (with 2), resets m_cameraEntry with
     * fn_8026F444 when the player is a Player::Player and calls PlayerBase::SetInvincible for the
     * player with false. The argument is not read. */
    virtual void Finalize(Type::Id nextId);
    virtual void Update(float dt);

    /* Allocates a Bukuu for the player and constructs it only when the allocation succeeds;
     * returns the result, which is null when it fails (name inferred, as Approach::Create). */
    static ControlBase *Create(const boost::shared_ptr<PlayerBase> &player);

    /* "Bukuu", which the constructor passes to the base (name inferred). */
    static const char *s_name;

    /* 0x14 */ boost::shared_ptr<SonicteamUSA::System::Camera::CameraRequest> m_cameraEntry;
    /* Bit 0 is set by the updates in which the player's executer has a current behaviour whose id
     * is 0x20 (Player::Executer::IsBehavior); Initialize clears it. */
    /* 0x1C */ UnkBitFlags_80014E04 m_flags;
};
CHECK_SIZEOF(Bukuu, 0x20);

} // namespace Control
} // namespace Player

#endif
