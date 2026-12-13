#ifndef GAME_PLAYERBEHAVIORSPINDASH_H
#define GAME_PLAYERBEHAVIORSPINDASH_H

#include "Game/PlayerBehavior.h"
#include "Game/UnkSoundHandle_801D3DC8.h"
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
 * the player spin-dash behaviour with id 0x12 (0x54 bytes). Parameter, helper and private member
 * names are inferred. */
class SpinDash : public Behavior {
  public:
    /* Leaves m_state, m_savedHeight, m_chargeTimer, m_dashTimer and m_released uninitialized;
     * fn_802EB4B8() must run before Update(). */
    SpinDash(const boost::shared_ptr<PlayerBase> &player);
    virtual ~SpinDash();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters SpinDash: sets player flags 0x3E and 0 and field_0xA0 bit 1, requests motion state
     * 0xC with argument 5.0f via m_player->field_0x230->fn_8006CB7C, zeroes m_player->field_0x18,
     * saves m_player->field_0x274 into m_savedHeight, resets m_chargeTimer to 0.0f, m_state to 0
     * and m_released to false, starts looped sound 0xC on m_player->field_0x240 into m_sound, and
     * spawns effect 0x31F via fn_800A2794 into m_effect. m_player, m_player->field_0x230,
     * m_player->field_0x23C and m_player->field_0x240 must be non-null (unchecked). */
    virtual void fn_802EB4B8(int previousId, const InitializeArgs &args);
    /* Exits SpinDash: clears player flags 0x3E, 0 and 9 and resets field_0xA0 bit 1, restores
     * m_player->field_0x274 to m_savedHeight, calls fn_8008ECDC(), stops m_sound, and if m_effect
     * has not expired requests it to stop (m_effect must lock non-null, unchecked). m_player,
     * m_player->field_0x234 and m_player->field_0x23C must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Handles commands:
     * - 0x107: sets m_released to true, stops m_sound and marks command->m_flags |= 2.
     * - 0x104: when !fn_8008EC04(), marks command->m_flags |= 2.
     * - 0x113: when !fn_8008EC04(), plays sound 0 on m_player->field_0x240 and marks
     *   command->m_flags |= 2.
     * command, m_player and m_player->field_0x240 (on 0x113 with !fn_8008EC04()) must be non-null
     * (unchecked). */
    virtual void fn_80072420(CharCommand *command);
    /* Dispatches on m_state (0: fn_8008F1AC, 1: fn_8008F044, 2: fn_8008ED8C), runs
     * fn_80079720(m_player.get()) and fn_8009728C(m_player, 0), updates m_effect's transform and
     * ELEMENT_FLAG_8 when m_effect has not expired, and when m_state == 2 checks whether the
     * velocity component parallel to field_0x1C8 exceeds the perpendicular component and
     * fn_8008EC04() succeeds (clamping the parallel component to s_maxAirSpeed if above it and
     * requesting behaviour 2, returning early). Otherwise sets or resets field_0xA0 bit 1
     * according to player flag 2. */
    virtual void Update(float dt);
    /* Empty override. */
    virtual void fn_80076CA4();

    /* Allocates a SpinDash for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* State 0 (crouching): steps height down via fn_8008EC40(true) and advances m_state to 1 when
     * reached. */
    void fn_8008F1AC(float dt);
    /* State 1 (charging): increments m_chargeTimer by dt (requesting behaviour 0 when > 10.0f),
     * turns toward input via fn_80093AF8(m_player, 2.0f * dt), and when m_released is set launches
     * the dash (sets flag 9, calls fn_8008ED2C(), sets m_dashTimer = 2.0f * min(m_chargeTimer,
     * 1.0f), sets velocity to forward * (850.0f * charge + 150.0f), plays sound 0xD, triggers
     * vibration 1, clears flag 0x3E and sets m_state = 2). */
    void fn_8008F044(float dt);
    /* State 2 (dashing): steers velocity on ground, removes any positive component along
     * field_0x1C8, counts m_dashTimer down by dt, and once m_dashTimer <= 0.0f or speed^2 <
     * 22500.0f either exits to Ground (if fn_800A9E1C and fn_8008EC04() succeed) or clamps speed
     * to 150.0f and resets m_dashTimer to 0.0f. */
    void fn_8008ED8C(float dt);
    /* Starts the dash trail effect (fn_800A2D54), sets player flag 0x35 and starts attack 5. */
    void fn_8008ED2C();
    /* Stops the dash trail effect (fn_800A2D30), clears player flag 0x35 and ends attack. */
    void fn_8008ECDC();
    /* Steps m_player->field_0x274 down toward s_minHeight (when lower is true) or up toward
     * m_savedHeight (when false) by s_heightStep; returns true when the target is reached. */
    bool fn_8008EC40(bool lower);
    /* Checks overhead clearance via fn_80096D3C(m_player, 2.0f * m_savedHeight -
     * m_player->field_0x274). */
    bool fn_8008EC04();
#if !defined(VERSION_GUPE8P)
    /* Japan (GUPJ8P) / PAL (GUPP8P) only: overhead clearance check via fn_80096FF0(m_player,
     * 2.0f * m_savedHeight - m_player->field_0x274). */
    bool fn_8008EDB4();
#endif

    /* 0x1C */ int m_state;
    /* 0x20 */ float m_savedHeight;
    /* 0x24 */ float m_chargeTimer;
    /* 0x28 */ float m_dashTimer;
#if !defined(VERSION_GUPE8P)
    /* 0x2C */ float m_stuckTimer;
    /* 0x30 */ bool m_released;
    /* 0x34 */ UnkSoundHandle_801D3DC8 m_sound;
    /* 0x50 */ boost::weak_ptr< ::Effect::System::EffectElement> m_effect;
#else
    /* 0x2C */ bool m_released;
    /* 0x30 */ UnkSoundHandle_801D3DC8 m_sound;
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
