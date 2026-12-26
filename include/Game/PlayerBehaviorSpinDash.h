#ifndef GAME_PLAYERBEHAVIORSPINDASH_H
#define GAME_PLAYERBEHAVIORSPINDASH_H

#include "Game/PlayerBehavior.h"
#include "Game/AudioLoopHandle.h"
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

/* Player::Behavior::SpinDash (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player spin-dash behaviour (0x54 bytes in USA (GUPE8P); 0x58 bytes in Japan (GUPJ8P) and PAL
 * (GUPP8P)). m_chargeTime and m_rollingRest have their names from the debug display of the E3 2005
 * prototype (G9SJ8P, 0x800AA5A4), which labels them "ChargeTime" and "RollingRest"; the other names
 * are inferred. */
class SpinDash : public Behavior {
  public:
    /* Leaves m_mode, m_savedRadius, m_chargeTime, m_rollingRest, m_stuckTimer (Japan/PAL) and
     * m_released uninitialized. Initialize() must run before Update(), Finalize() or OnCommand()
     * (it sets m_savedRadius before clearance checks and exit, initializes m_mode, m_chargeTime,
     * m_released, and in Japan/PAL m_stuckTimer); m_rollingRest is assigned on launch when state 1
     * transitions to state 2. */
    SpinDash(const boost::shared_ptr<PlayerBase> &player);
    virtual ~SpinDash();
    /* Always returns true. */
    virtual bool CanInitialize(Type::Id previousId, const InitializeArgs &args);
    /* Enters SpinDash: sets the status bits UpFollowsGround and Gravity and the ability Jump, plays
     * STATE_SPIN (blend 5.0f), zeroes m_player->field_0x18, saves m_player->m_radius into
     * m_savedRadius, resets m_chargeTime to 0.0f (and m_stuckTimer to 0.0f in Japan/PAL), m_mode
     * to 0 and m_released to false, starts looped sound 0xC on m_player->m_sound into m_sound, and
     * creates effect 0x31F, which m_effect keeps. m_player, m_player->m_motion, m_player->m_effect
     * and m_player->m_sound must be non-null (unchecked). */
    virtual void Initialize(Type::Id previousId, const InitializeArgs &args);
    /* Exits SpinDash: clears the status bits UpFollowsGround, Gravity and SpinDash and resets the
     * ability Jump, restores m_player->m_radius to m_savedRadius, calls fn_8008ECDC(), stops
     * m_sound, and if m_effect has not expired requests it to stop (m_effect must lock non-null,
     * unchecked). m_player, m_player->m_attack and m_player->m_effect must be non-null
     * (unchecked). */
    virtual void Finalize(Type::Id nextId);
    /* Handles commands:
     * - 0x107: sets m_released to true, stops m_sound and marks the command as received.
     * - 0x104: when !fn_8008EC04(), marks the command as received.
     * - 0x113: when !fn_8008EC04(), plays sound 0 on m_player->m_sound and marks the command as
     *   received.
     * command, m_player and m_player->m_sound (on 0x113 with !fn_8008EC04()) must be non-null
     * (unchecked). */
    virtual void OnCommand(CharCommand *command);
    /* Dispatches on m_mode (0: fn_8008F1AC, 1: fn_8008F044, 2: fn_8008ED8C), runs
     * m_player->UpdatePosition() and MoveWithCollision(m_player, 0), and when m_effect has not
     * expired updates its transform from the node NODE_EFFECT and sets or clears ELEMENT_FLAG_8.
     * When m_mode == 2, if the velocity component parallel to m_normal exceeds the perpendicular
     * component and fn_8008EC04() succeeds, clamps the parallel component to s_maxAirSpeed if above
     * it, requests Fall (the executer may decline) and returns early. In Japan (GUPJ8P) and PAL
     * (GUPP8P), still in state 2, if the status bit HasInput is set and squared displacement from
     * m_player->m_previousPosition to m_player->m_position is below 0.25f (s_stuckDist^2),
     * increments m_stuckTimer by dt and, once m_stuckTimer >= 0.1f and fn_8008EDB4() succeeds,
     * calls fn_8008ECDC() and requests Ground (InitializeArgsGround(false), which the executer may
     * decline); otherwise resets m_stuckTimer to 0.0f. Finally sets or resets the ability Jump
     * according to the status bit OnGround. m_player must be non-null; when !m_effect.expired(),
     * m_effect.lock(), m_player->m_motion and the matrix of its node NODE_EFFECT must be non-null;
     * m_player->m_executer (on transition requests), m_player->m_attack and m_player->m_effect (on
     * fn_8008ED2C/fn_8008ECDC), and m_player->m_sound (on launch in state 1) must be non-null (all
     * unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void PrintDebug();

    /* Allocates a SpinDash for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);
    static void OnFactoryCreate(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* State 0 (crouching): steps the radius down via fn_8008EC40(true) and advances m_mode to 1
     * when it is reached. */
    void fn_8008F1AC(float dt);
    /* State 1 (charging): increments m_chargeTime by dt; when > 10.0f requests Idle via
     * m_player->m_executer->ChangeBehavior(InitializeArgs(Type::Idle)) (Japan/PAL return
     * immediately from this helper even if the request fails, whereas USA continues and can still
     * steer or launch; Update() continues in all three regions). Calls
     * TurnToMoveDirection(m_player, 2.0f * dt), and when m_released is set launches the dash (sets
     * the status bit SpinDash, calls fn_8008ED2C(), sets m_rollingRest = 2.0f * min(m_chargeTime,
     * 1.0f), sets velocity to forward * (850.0f * charge + 150.0f), plays sound 0xD, triggers
     * vibration 1, clears the status bit UpFollowsGround and sets m_mode = 2). */
    void fn_8008F044(float dt);
    /* State 2 (dashing): if the status bit HasInput is set, saves m_player->m_rotation, calls
     * TurnToMoveDirection(m_player, 2.0f * dt) and rotates m_player->field_0x18 from the saved
     * rotation into the updated rotation; otherwise calls TurnToDirection(m_player,
     * m_player->field_0x18, 2.0f * dt). Removes any non-negative component of field_0x18 along
     * m_normal, counts m_rollingRest down by dt, and when m_rollingRest <= 0.0f or speed^2 <
     * 22500.0f either calls fn_8008ECDC() and requests Ground (InitializeArgsGround(false), which
     * the executer may decline) when IsMotionEnd(m_player) and fn_8008EC04() succeed, or normalizes
     * field_0x18 via Vector3::Normalized and multiplies by 150.0f (which can increase a low speed,
     * or yields zero below the normalization threshold) and resets m_rollingRest to 0.0f. */
    void fn_8008ED8C(float dt);
    /* Starts a belt (Effect::StartBelt), sets the status bit BehaviorAttack and starts the attack
     * KIND_DASH. */
    void fn_8008ED2C();
    /* Stops the belt, clears the status bit BehaviorAttack and ends the attack. */
    void fn_8008ECDC();
    /* Steps m_player->m_radius down toward s_minRadius (when lower is true) or up toward
     * m_savedRadius (when false) by s_radiusStep; returns true when the target is reached. */
    bool fn_8008EC40(bool lower);
    /* Checks overhead clearance via HasHeadroom(m_player, 2.0f * m_savedRadius -
     * m_player->m_radius). */
    bool fn_8008EC04();
#if !defined(VERSION_GUPE8P)
    /* Japan (GUPJ8P) / PAL (GUPP8P) only: overhead clearance check via
     * HasVerticalHeadroom(m_player, 2.0f * m_savedRadius - m_player->m_radius). */
    bool fn_8008EDB4();
#endif

    /* 0x1C */ int m_mode;
    /* 0x20 */ float m_savedRadius;
    /* 0x24 */ float m_chargeTime;
    /* 0x28 */ float m_rollingRest;
#if !defined(VERSION_GUPE8P)
    /* 0x2C */ float m_stuckTimer;
    /* 0x30 */ bool m_released;
    /* 0x34 */ AudioLoopHandle m_sound;
    /* 0x50 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
#else
    /* 0x2C */ bool m_released;
    /* 0x30 */ AudioLoopHandle m_sound;
    /* 0x4C */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
#endif
};
#if !defined(VERSION_GUPE8P)
CHECK_SIZEOF(SpinDash, 0x58);
#else
CHECK_SIZEOF(SpinDash, 0x54);
#endif

extern const BehaviorDesc g_spinDashBehaviorDesc;

} // namespace Behavior
} // namespace Player

#endif
