#ifndef GAME_PLAYERBEHAVIORLIGHTDASH_H
#define GAME_PLAYERBEHAVIORLIGHTDASH_H

#include "Game/PlayerBehavior.h"
#include "Game/AudioLoopHandle.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class Target;

namespace Player {
namespace Behavior {

/* Player::Behavior::LightDash (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player light-dash behaviour (0x5C bytes in USA (GUPE8P); 0x60 bytes in Japan (GUPJ8P) and PAL
 * (GUPP8P)). m_lastDistance has its name from the debug display of the E3 2005 prototype (G9SJ8P,
 * 0x800A442C), which labels it "Last Distance"; the other names are inferred. */
class LightDash : public Behavior {
  public:
    /* Leaves m_dir, m_targetPos, m_lastDistance and (in Japan/PAL) m_stuckTimer uninitialized;
     * Initialize() must run before Update() or Finalize(). */
    LightDash(const boost::shared_ptr<PlayerBase> &player);
    virtual ~LightDash();
    /* Returns true when the ability LightDash is set and m_player->m_target->GetNearestTarget()
     * locks a live Target with flag bit 0x8 set. m_player and m_player->m_target (when the ability
     * is set) must be non-null (unchecked). */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters LightDash: clears the status bits OnGround and IgnoreSearchPathUntilLeft, sets the
     * status bits KeepRotation, KeepGroundNormal and BehaviorAttack, copies m_worldUp to m_normal,
     * plays STATE_JUMP_DASH (blend 0.0f), starts a belt (Effect::StartBelt, width 5.0f) and the
     * attack KIND_DASH, captures m_target from m_player->m_target->GetNearestTarget(), computes
     * m_targetPos from m_target.lock()->fn_801E73EC(&m_player->m_position) (must lock non-null,
     * unchecked) and m_dir toward it, resets m_lastDistance (and Japan/PAL m_stuckTimer) to 0.0f,
     * and starts looped sound 0xE on m_player->m_sound into m_sound. m_player and its m_motion,
     * m_attack, m_effect, m_sound and m_target must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits LightDash: clears the status bits KeepRotation, KeepGroundNormal and BehaviorAttack,
     * stops the belt, ends the attack, scales m_player->field_0x18 by 0.5f * (m_lastDistance /
     * s_searchRange) + 0.5f, and stops m_sound. m_player, m_player->m_attack and m_player->m_effect
     * must be non-null (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Empty override. */
    virtual void OnCommand(CharCommand *command);
    /* Advances along the chain of targets: updates velocity along the unit direction to
     * m_targetPos, checks clearance via fn_80089764() (requesting Fall and returning early if
     * blocked; the executer may decline), steps player position via PlayerBase::UpdatePosition(),
     * and when the dot product of direction-to-target and player forward is negative advances
     * through targets (sending a UseCommand to each target's owner if live and searching for the
     * next target via fn_80089A4C(); if m_target expires, restores dir = m_dir, requests Fall and
     * breaks out of the loop, still updating position/rotation/collision below). Updates
     * m_position, m_rotation (GetFacingRotation), collision (MoveWithCollision) and clears the
     * status bit OnGround. In Japan (GUPJ8P) and PAL (GUPP8P), if squared displacement from
     * m_previousPosition to m_position is below s_stuckDist^2, accumulates m_stuckTimer by dt and
     * requests Fall once > 1.0f (returning early); otherwise resets m_stuckTimer to 0.0f. m_player,
     * m_player->m_executer (on transition requests), m_player->m_target (in fn_80089A4C) and
     * m_target.lock() inside the advance loop after !m_target.expired() must be non-null
     * (unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void PrintDebug();

    /* Allocates a LightDash for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* Searches from one unit along dir from pos in a 45-degree cone via
     * m_player->m_target->FindTargetInCone (mask 8, cos(45 deg)) and returns the target if live,
     * active (flag bit 0 set) and closer than s_searchRange; otherwise returns an empty weak_ptr.
     * m_player and m_player->m_target must be non-null (unchecked). */
    boost::weak_ptr<Target> fn_80089A4C(const Vector3 &pos, const Vector3 &dir);
    /* Tests the segment from m_player->m_position to m_targetPos with FindLineHit (mask 0x1A93,
     * flags 0x40000, mode 2). Returns true if no hit (distance <= 0.0f) or if the hit collision
     * object has not expired and its kind (GetKind) is 4 or 5 (colli.lock() must be non-null when
     * !colli.expired(), unchecked); false otherwise. m_player must be non-null (unchecked). */
    bool fn_80089764();

    /* 0x1C */ boost::weak_ptr<Target> m_target;
    /* 0x24 */ Vector3 m_dir;
    /* 0x30 */ Vector3 m_targetPos;
    /* 0x3C */ float m_lastDistance;
#if !defined(VERSION_GUPE8P)
    /* 0x40 */ float m_stuckTimer;
    /* 0x44 */ AudioLoopHandle m_sound;
#else
    /* 0x40 */ AudioLoopHandle m_sound;
#endif
};
#if !defined(VERSION_GUPE8P)
CHECK_SIZEOF(LightDash, 0x60);
#else
CHECK_SIZEOF(LightDash, 0x5C);
#endif

extern const BehaviorDesc g_lightDashBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
