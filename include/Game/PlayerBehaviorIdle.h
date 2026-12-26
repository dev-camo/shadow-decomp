#ifndef GAME_PLAYERBEHAVIORIDLE_H
#define GAME_PLAYERBEHAVIORIDLE_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Idle (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player idle behaviour with id 0x0 (0x20 bytes). Parameter and private member names are
 * inferred. */
class Idle : public Behavior {
  public:
    /* Leaves m_idleCount uninitialized; Initialize() must run before fn_80072420() handles
     * command 0x132. */
    Idle(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Idle();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Idle: sets the status bits UpFollowsGround and Gravity, resets the ability
     * StickToGround, sets the abilities Jump, LightDash, SpinDash, Attack, UseWeapon and
     * WaitTalking, enables motion mode via m_player->field_0x230->fn_800AA700(true), plays motion 0
     * with blend 5.0f, and resets m_idleCount = 0 (required before fn_80072420() reads it).
     * m_player and m_player->field_0x230 must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits Idle: clears the status bits Gravity, UpFollowsGround and StandStill, resets the
     * abilities Jump, LightDash, SpinDash, Attack, UseWeapon and WaitTalking, and calls
     * m_player->field_0x230->fn_800AA700(false). m_player and m_player->field_0x230 must be
     * non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Requires Initialize() to have initialized m_idleCount before handling command 0x132. For
     * command id 0x132, increments m_idleCount; when m_idleCount >= 5 and the status bit HoldObject
     * is clear, resets m_idleCount = 0, calls m_player->field_0x230->fn_800AA7B8(-2.0f), and marks
     * the command as received; otherwise calls fn_800AA7B8(-1.0f). command, m_player, and
     * m_player->field_0x230 (when command->m_type == 0x132) must be non-null (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Does nothing when the status bit Loaded2 is clear. Otherwise calls m_player->fn_80079720()
     * and fn_8009728C(m_player, 0), sets the status bit StandStill iff fn_8009330C(m_player) is
     * true, HasInput is clear, m_player->field_0x18 has squared length < 0.0001f, and OnGround is
     * set (clearing StandStill otherwise), and then requests behaviour 2 via
     * fn_800A7F14(InitializeArgs(2)) when OnGround is clear, or Ground via
     * fn_800A7F14(InitializeArgsGround(false)) when Vector3::LengthSquared(m_player->field_0x18) >
     * 25.0f or HasInput is set (in either case the executer can decline, leaving Idle active).
     * m_player and m_player->field_0x22C (when a transition is requested) must be non-null
     * (unchecked). */
    virtual void Update(float dt);

    /* Allocates an Idle for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ int m_idleCount;
};
CHECK_SIZEOF(Idle, 0x20);

} // namespace Behavior
} // namespace Player

/* Idle's behaviour record (placeholder name, USA GUPE8P address 0x804B0518). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0518;

#endif
