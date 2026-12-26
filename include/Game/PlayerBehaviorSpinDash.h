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
 * the player spin-dash behaviour with id 0x12 (0x54 bytes in USA (GUPE8P); 0x58 bytes in Japan
 * (GUPJ8P) and PAL (GUPP8P)). Parameter, helper and private member names are inferred. */
class SpinDash : public Behavior {
  public:
    /* Leaves m_state, m_savedRadius, m_chargeTimer, m_dashTimer, m_stuckTimer (Japan/PAL) and
     * m_released uninitialized. Initialize() must run before Update(), fn_802EB454() or
     * fn_80072420() (it sets m_savedRadius before clearance checks and exit, initializes m_state,
     * m_chargeTimer, m_released, and in Japan/PAL m_stuckTimer); m_dashTimer is assigned on launch
     * when state 1 transitions to state 2. */
    SpinDash(const boost::shared_ptr<PlayerBase> &player);
    virtual ~SpinDash();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters SpinDash: sets the status bits UpFollowsGround and Gravity and the ability Jump,
     * requests motion state 0xC with argument 5.0f via m_player->field_0x230->fn_8006CB7C, zeroes
     * m_player->field_0x18, saves m_player->m_radius into m_savedRadius, resets m_chargeTimer to
     * 0.0f (and m_stuckTimer to 0.0f in Japan/PAL), m_state to 0 and m_released to false, starts
     * looped sound 0xC on m_player->field_0x240 into m_sound, and spawns effect 0x31F via
     * fn_800A2794 into m_effect. m_player, m_player->field_0x230, m_player->field_0x23C and
     * m_player->field_0x240 must be non-null (unchecked). */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits SpinDash: clears the status bits UpFollowsGround, Gravity and SpinDash and resets the
     * ability Jump, restores m_player->m_radius to m_savedRadius, calls fn_8008ECDC(), stops
     * m_sound, and if m_effect has not expired requests it to stop (m_effect must lock non-null,
     * unchecked). m_player, m_player->field_0x234 and m_player->field_0x23C must be non-null
     * (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Handles commands:
     * - 0x107: sets m_released to true, stops m_sound and marks the command as received.
     * - 0x104: when !fn_8008EC04(), marks the command as received.
     * - 0x113: when !fn_8008EC04(), plays sound 0 on m_player->field_0x240 and marks the command as
     *   received.
     * command, m_player and m_player->field_0x240 (on 0x113 with !fn_8008EC04()) must be non-null
     * (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Dispatches on m_state (0: fn_8008F1AC, 1: fn_8008F044, 2: fn_8008ED8C), runs
     * m_player->fn_80079720() and fn_8009728C(m_player, 0), and when m_effect has not expired
     * updates its transform from motion record 0 and sets or clears ELEMENT_FLAG_8. When m_state ==
     * 2, if the velocity component parallel to field_0x1C8 exceeds the perpendicular component and
     * fn_8008EC04() succeeds, clamps the parallel component to s_maxAirSpeed if above it, requests
     * behaviour 2 (the executer may decline) and returns early. In Japan (GUPJ8P) and PAL (GUPP8P),
     * still in state 2, if the status bit HasInput is set and squared displacement from
     * m_player->field_0xD0 to m_player->m_position is below 0.25f (s_stuckDist^2), increments
     * m_stuckTimer by dt and, once m_stuckTimer >= 0.1f and fn_8008EDB4() succeeds, calls
     * fn_8008ECDC() and requests Ground (InitializeArgsGround(false), which the executer may
     * decline); otherwise resets m_stuckTimer to 0.0f. Finally sets or resets the ability Jump
     * according to the status bit OnGround. m_player must be non-null; when !m_effect.expired(),
     * m_effect.lock(), m_player->field_0x230, its motion record 0 and motion->field_0x0 must be
     * non-null; m_player->field_0x22C (on transition requests), m_player->field_0x234 and
     * m_player->field_0x23C (on fn_8008ED2C/fn_8008ECDC), and m_player->field_0x240 (on launch in
     * state 1) must be non-null (all unchecked). */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void fn_80076CA4();

    /* Allocates a SpinDash for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* State 0 (crouching): steps the radius down via fn_8008EC40(true) and advances m_state to 1
     * when it is reached. */
    void fn_8008F1AC(float dt);
    /* State 1 (charging): increments m_chargeTimer by dt; when > 10.0f requests behaviour 0 via
     * m_player->field_0x22C->fn_800A7F14(InitializeArgs(0)) (Japan/PAL return immediately from this
     * helper even if the request fails, whereas USA continues and can still steer or launch;
     * Update() continues in all three regions). Calls fn_80093AF8(m_player, 2.0f * dt), and when
     * m_released is set launches the dash (sets the status bit SpinDash, calls fn_8008ED2C(), sets
     * m_dashTimer = 2.0f * min(m_chargeTimer, 1.0f), sets velocity to forward * (850.0f * charge +
     * 150.0f), plays sound 0xD, triggers vibration 1, clears the status bit UpFollowsGround and
     * sets m_state = 2). */
    void fn_8008F044(float dt);
    /* State 2 (dashing): if the status bit HasInput is set, saves m_player->m_rotation, calls
     * fn_80093AF8(m_player, 2.0f * dt) and rotates m_player->field_0x18 from the saved rotation
     * into the updated rotation; otherwise calls fn_80093BA0(m_player, m_player->field_0x18, 2.0f *
     * dt). Removes any non-negative component of field_0x18 along field_0x1C8, counts m_dashTimer
     * down by dt, and when m_dashTimer <= 0.0f or speed^2 < 22500.0f either calls fn_8008ECDC() and
     * requests Ground (InitializeArgsGround(false), which the executer may decline) when
     * fn_800A9E1C(m_player) and fn_8008EC04() succeed, or normalizes field_0x18 via
     * Vector3::Normalized and multiplies by 150.0f (which can increase a low speed, or yields zero
     * below the normalization threshold) and resets m_dashTimer to 0.0f. */
    void fn_8008ED8C(float dt);
    /* Starts the dash trail effect (fn_800A2D54), sets the status bit BehaviorAttack and starts
     * attack 5. */
    void fn_8008ED2C();
    /* Stops the dash trail effect (fn_800A2D30), clears the status bit BehaviorAttack and ends
     * attack. */
    void fn_8008ECDC();
    /* Steps m_player->m_radius down toward s_minRadius (when lower is true) or up toward
     * m_savedRadius (when false) by s_radiusStep; returns true when the target is reached. */
    bool fn_8008EC40(bool lower);
    /* Checks overhead clearance via fn_80096D3C(m_player, 2.0f * m_savedRadius -
     * m_player->m_radius). */
    bool fn_8008EC04();
#if !defined(VERSION_GUPE8P)
    /* Japan (GUPJ8P) / PAL (GUPP8P) only: overhead clearance check via fn_80096FF0(m_player,
     * 2.0f * m_savedRadius - m_player->m_radius). */
    bool fn_8008EDB4();
#endif

    /* 0x1C */ int m_state;
    /* 0x20 */ float m_savedRadius;
    /* 0x24 */ float m_chargeTimer;
    /* 0x28 */ float m_dashTimer;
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

} // namespace Behavior
} // namespace Player

/* SpinDash's behaviour record (placeholder name, USA (GUPE8P) address 0x804B0DB4). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804B0DB4;

#endif
