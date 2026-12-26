#ifndef GAME_PLAYERBEHAVIORFALL_H
#define GAME_PLAYERBEHAVIORFALL_H

#include "Game/PlayerBehavior.h"
#include "Game/TBlockManage.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Effect {
namespace System {
class EffectElement;
}
} // namespace Effect

namespace Player {
namespace Behavior {

/* Player::Behavior::Fall (class name from RTTI, with Player::Behavior::Behavior as its base): the
 * player falling behaviour (0x60 bytes). Parameter, helper and private member names are
 * inferred. */
class Fall : public Behavior {
  public:
    /* Leaves m_timer and m_effectMatrix uninitialized; Initialize() must run before Update(). */
    Fall(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Fall();
    /* Always returns true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters Fall: clears the status bit OnGround, sets the status bit Gravity and the abilities
     * LightDash and UseWeapon, and sets m_timer to 0.5f (required before Update() reads it). Then
     * by previousId:
     * - HomingJump: sets the abilities HomingAttack and Attack and starts the trail effect
     *   (fn_800806D0).
     * - Jump: sets the ability Attack, sets m_timer to 0.0f and, unless the status bit HoldObject
     *   is set, sets the ability HomingAttack and starts the trail effect.
     * - JumpDash: sets m_timer to 0.0f and starts the trail effect.
     * - ChaosControl: stores the blocks at the position (TBlockManage::CreateBlockCheck) in
     *   m_blockCheck.
     *
     * Unless previousId is Type::HomingJump, plays STATE_FALL (blend 10.0f) on m_player->m_motion.
     * m_player and m_player->m_motion must be non-null (unchecked); starting the trail effect also
     * needs m_player->m_attack and m_player->m_effect. */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits Fall: stops the trail effect (fn_80080628), clears the status bit Gravity and resets
     * the abilities LightDash, UseWeapon, Attack and HomingAttack. m_player must be non-null
     * (unchecked), and m_player->m_attack when the character's trail flag is set. */
    virtual void Finalize(Type::Id nextId);
    /* Empty override. */
    virtual void OnCommand(CharCommand *command);
    /* Requires Initialize() to have initialized m_timer before the first call. Adds m_inputVector
     * times 220.0f to m_player->field_0x24. Unless m_blockCheck is set and one of its blocks is
     * still loading, releases m_blockCheck, runs PlayerBase::UpdatePosition and, when the status
     * bit HasInput is set and the status bit ParallelMove is not, TurnToMoveDirection(m_player,
     * 15.0f * dt). Then runs MoveWithCollision(m_player, 0), refreshes m_effectMatrix (fn_80080784)
     * and subtracts dt from m_timer. Once m_timer reaches 0.0f it stays at 0.0f and every update
     * calls FindHangEdge; when that finds a hold point, Update() requests EdgeHang
     * (InitializeArgsEdgeHang) and returns at once, whether the executer accepts or declines.
     * Otherwise, while m_effect is live, mirrors m_player->IsHidden() onto its ELEMENT_FLAG_8; then
     * requests Landing either when the record at m_player->m_ground is active (byte 0x24 and bit 0
     * of the word at 0x18), its vector at 0xC points against m_player->field_0x18 and its float at
     * 0x20 is below GetLandingDistance(m_player), or when the status bit OnGround is set. Each
     * request can be declined, leaving Fall active. m_player, m_player->m_executer (when a request
     * is made), m_player->m_motion and m_player->m_ground must be non-null (unchecked); m_effect
     * must stay live between its expiry check and lock(). */
    virtual void Update(float dt);

    /* Allocates a Fall for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Recomputes m_effectMatrix from the matrix of the node NODE_EFFECT, a translation by
     * -m_player->GetRadius() along y and a rotation by -90 degrees (Matrix34::RotationX). */
    void fn_80080784();
    /* When the character's trail flag (field_0xA of its record in lbl_804F1834) is set: sets the
     * status bit BehaviorAttack, starts attack 4 on m_player->m_attack, creates the character's
     * trail effect on m_player->m_effect at m_effectMatrix into m_effect and refreshes the
     * matrix. */
    void fn_800806D0();
    /* When the character's trail flag is set: clears the status bit BehaviorAttack, ends the attack
     * on m_player->m_attack and, if m_effect is live, clears its ELEMENT_ACTIVE flag and releases
     * it. */
    void fn_80080628();

    /* 0x1C */ float m_timer;
    /* 0x20 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
    /* 0x28 */ Matrix34 m_effectMatrix;
    /* 0x58 */ boost::shared_ptr<TBlockManage::forBlockCheck> m_blockCheck;
};
CHECK_SIZEOF(Fall, 0x60);

extern const BehaviorDesc g_fallBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
