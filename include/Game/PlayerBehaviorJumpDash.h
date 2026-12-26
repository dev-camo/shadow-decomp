#ifndef GAME_PLAYERBEHAVIORJUMPDASH_H
#define GAME_PLAYERBEHAVIORJUMPDASH_H

#include "Game/PlayerBase.h"
#include "Game/PlayerBehavior.h"
#include "Game/PlayerMotionEventArgs.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::JumpDash (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player jump-dash behaviour (0x28 bytes). Parameter, helper and private member names are
 * inferred. */
class JumpDash : public Behavior {
  public:
    /* Leaves m_state, m_timer and m_accelTimer uninitialized; Initialize() must run before
     * Update(). */
    JumpDash(const boost::shared_ptr<PlayerBase> &player);
    virtual ~JumpDash();
    /* Returns field_0x9 of the character's record in lbl_804F1834 when the ability HomingAttack is
     * set, and false otherwise. m_player must be non-null and its character in bounds
     * (unchecked). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters JumpDash: sets the status bit JumpDash and resets the status bit
     * IgnoreSearchPathUntilLeft. When the status bit SuperFlight is set, sets the ability
     * UseWeapon, plays STATE_SUPER_JUMP_DASH (blend 5.0f), and calls TurnToMoveDirection(m_player,
     * 1.0f) when the status bit HasInput is set; otherwise sets the status bit Gravity, plays
     * STATE_JUMP_DASH (blend 5.0f), and installs fn_800880F8 bound to a raw this pointer as
     * m_player->m_collisionEventHandler (Finalize() must clear it before JumpDash is destroyed).
     * Always sets m_state = 0, plays sound 4 on m_sound, starts trail effect 5.0f on m_effect, sets
     * the status bit BehaviorAttack, and starts attack 5 on m_attack. m_player and referenced
     * sub-tasks must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits JumpDash: resets the status bits Gravity, JumpDash and BehaviorAttack and the ability
     * UseWeapon, clears m_player->m_collisionEventHandler, stops the trail effect on m_effect, and
     * stops the attack on m_attack. m_player and referenced sub-tasks must be non-null
     * (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Steps JumpDash using the player's forward vector (PlayerBase::GetForward): state 0 seeds
     * m_timer = 0.4f, m_accelTimer = 2.0f, adds forward * 180.0f to field_0x18, increments m_state
     * and falls through to state 1; state 1 subtracts dt from m_accelTimer, incrementing m_state
     * when it drops below 0.0f and otherwise adding forward * 430.0f to field_0x24. Always adds
     * m_inputVector * 220.0f to field_0x24, runs PlayerBase::UpdatePosition,
     * TurnToMoveDirection(m_player, 6.5f * dt), and MoveWithCollision(m_player, 0), decrements
     * m_timer by dt, requests Fall when m_timer <= 0.0f, and requests Landing when the status bit
     * OnGround is set (the executer may decline either). m_player and m_executer must be non-null
     * (unchecked). */
    virtual void Update(float dt);

    /* Allocates a JumpDash for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Collision callback bound to m_player->m_collisionEventHandler: when the attributes of the
     * range that was hit (GetRangeAttr) clear g_noWallHangAttribute and share a bit with
     * g_wallHangAttribute, requests WallHang with the hit's face normal and event.charInfo;
     * otherwise (or if WallHang is declined) requests Fall. event.result, its hit, m_player and
     * m_executer must be non-null (unchecked). */
    void fn_800880F8(CollisionEventArgs &event);

    /* 0x1C */ int m_state;
    /* 0x20 */ float m_timer;
    /* 0x24 */ float m_accelTimer;
};
CHECK_SIZEOF(JumpDash, 0x28);

extern const BehaviorDesc g_jumpDashBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
