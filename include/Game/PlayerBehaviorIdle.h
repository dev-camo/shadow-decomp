#ifndef GAME_PLAYERBEHAVIORIDLE_H
#define GAME_PLAYERBEHAVIORIDLE_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Idle (class name from RTTI, with Player::Behavior::Behavior as its base): the
 * player idle behaviour (0x20 bytes). Parameter and private member names are inferred. */
class Idle : public Behavior {
  public:
    /* Leaves m_idleCount uninitialized; Initialize() must run before OnCommand() handles command
     * 0x132. */
    Idle(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Idle();
    /* Always returns true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters Idle: sets the status bits UpFollowsGround and Gravity, resets the ability
     * StickToGround, sets the abilities Jump, LightDash, SpinDash, Attack, UseWeapon and
     * WaitTalking, enables motion mode via m_player->m_motion->fn_800AA700(true), plays motion 0
     * with blend 5.0f, and resets m_idleCount = 0 (required before OnCommand() reads it). m_player
     * and m_player->m_motion must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits Idle: clears the status bits Gravity, UpFollowsGround and StandStill, resets the
     * abilities Jump, LightDash, SpinDash, Attack, UseWeapon and WaitTalking, and calls
     * m_player->m_motion->fn_800AA700(false). m_player and m_player->m_motion must be non-null
     * (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Requires Initialize() to have initialized m_idleCount before handling command 0x132. For
     * command id 0x132, increments m_idleCount; when m_idleCount >= 5 and the status bit HoldObject
     * is clear, resets m_idleCount = 0, calls m_player->m_motion->fn_800AA7B8(-2.0f), and marks the
     * command as received; otherwise calls fn_800AA7B8(-1.0f). command, m_player, and
     * m_player->m_motion (when command->m_type == 0x132) must be non-null (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Does nothing when the status bit Loaded2 is clear. Otherwise calls m_player->UpdatePosition()
     * and MoveWithCollision(m_player, 0), sets the status bit StandStill iff
     * CanStandStill(m_player) is true, HasInput is clear, m_player->field_0x18 has squared length <
     * 0.0001f, and OnGround is set (clearing StandStill otherwise), and then requests Fall via
     * Executer::ChangeBehavior(InitializeArgs(Type::Fall)) when OnGround is clear, or Ground via
     * Executer::ChangeBehavior(InitializeArgsGround(false)) when
     * Vector3::LengthSquared(m_player->field_0x18) > 25.0f or HasInput is set (in either case the
     * executer can decline, leaving Idle active). m_player and m_player->m_executer (when a
     * transition is requested) must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates an Idle for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* 0x1C */ int m_idleCount;
};
CHECK_SIZEOF(Idle, 0x20);

extern const BehaviorDesc g_idleBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
