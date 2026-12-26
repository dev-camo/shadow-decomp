#ifndef GAME_PLAYERBEHAVIORDAMAGE_H
#define GAME_PLAYERBEHAVIORDAMAGE_H

#include "Game/PlayerBehavior.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {
namespace Behavior {

/* Player::Behavior::Damage (class name from RTTI, with Player::Behavior::Behavior as its base):
 * the player damage/knockback behaviour with id 0x1E (0x28 bytes). Parameter, helper, and private
 * member names are inferred. */
class Damage : public Behavior {
  public:
    /* Leaves m_state, m_subState, and m_timer uninitialized; Initialize() must run before
     * Update(). */
    Damage(const boost::shared_ptr<PlayerBase> &player);
    virtual ~Damage();
    /* Always returns true. */
    virtual bool fn_802EB530(int previousId, const InitializeArgs &args);
    /* Enters Damage: args must be an InitializeArgsDamage (converted with a reference dynamic_cast;
     * no other type is handled). Calls m_player->DropHeldObject(), sets the status bits Damage and
     * NoTarget, passes m_player->m_charaColli to fn_80095AD0, and unless the squared length of
     * args' vector is below 0.0001f calls fn_80093BA0(m_player, -vector, 1.0f). With the status bit
     * SuperFlight set it plays motion 0x2D (blend 5.0f), clears the status bit OnGround and sets
     * velocity to PlayerBase::GetForward * -s_flag25KnockbackSpeed; otherwise it sets the status
     * bit Gravity, plays motion 0x29 (blend 5.0f), clears the status bit OnGround, sets velocity to
     * PlayerBase::GetUp * 100.0f - PlayerBase::GetForward * 100.0f and calls fn_800B7D48(m_player,
     * 10). Then plays sound 0xF on m_player->m_sound, calls fn_8034DF48(4, m_player->field_0x54)
     * and discards the returned weak_ptr, and resets m_state = 0, m_subState = 0 and m_timer = 0.0f
     * (required before Update() reads them). m_player, m_player->m_motion, m_player->m_sound and
     * m_player->m_charaColli must be non-null (unchecked); fn_800B7D48's preconditions apply on the
     * path without the status bit SuperFlight. */
    virtual void Initialize(int previousId, const InitializeArgs &args);
    /* Exits Damage: clears the status bits Gravity, Damage and NoTarget, and calls
     * m_player->SetInvincibleTime(2.0f). m_player must be non-null (unchecked). */
    virtual void fn_802EB454(int nextId);
    /* Empty override. */
    virtual void fn_80072420(CharCommand *command);
    /* Requires Initialize() to have initialized m_state, m_subState, and m_timer before the first
     * call. Adds dt to m_timer and dispatches m_state:
     * - 0: advances to m_state = 1, m_subState = 0.
     * - 1: if neither the status bit SuperFlight nor the status bit OnGround is set and m_timer >=
     *   1.5f, requests behaviour 2 (InitializeArgs(2)) via fn_800A7F14 and skips the fn_800A9E1C
     *   check (regardless of whether the executer accepts or declines); otherwise, when
     *   fn_800A9E1C(m_player) is true, advances to m_state = 2, m_subState = 0.
     * - 2: runs fn_8007C9F4().
     * Other states do nothing in the dispatch. Always runs m_player->UpdatePosition() and
     * fn_8009728C(m_player, 0) afterwards (even if a transition request succeeded; the executer
     * keeps a shared pointer to the running behaviour across Update()). m_player,
     * m_player->m_executer (when a transition is requested), and m_player->m_motion (in state 2
     * sub-state 0) must be non-null (unchecked). */
    virtual void Update(float dt);

    /* Allocates a Damage for the player and constructs it when allocation succeeds (name
     * inferred). */
    static Behavior *Create(const boost::shared_ptr<PlayerBase> &player);

  private:
    /* State 2 update: if the status bit SuperFlight is set, requests behaviour 0x22
     * (InitializeArgs(0x22)) and does nothing else (regardless of whether the executer accepts or
     * declines; if it declines, m_state stays 2 and the next Update() repeats the request).
     * Otherwise calls m_player->SetInvincibleTime(2.0f) and dispatches m_subState:
     * - 0: clears the status bit OnGround, adds m_up * 130.0f to field_0x18 (and adds
     *   m_player->GetRideVelocity() when its dot product with field_0x18 is >= 0.0f), plays motion
     *   0xC (blend 15.0f), and increments m_subState to 1.
     * - 1: when fn_800B7B58(m_player) or the status bit OnGround is set, requests behaviour 2
     *   (InitializeArgs(2)) (the executer can decline, leaving Damage active) and increments
     *   m_subState to 2. */
    void fn_8007C9F4();

    /* 0x1C */ int m_state;
    /* 0x20 */ int m_subState;
    /* 0x24 */ float m_timer;
};
CHECK_SIZEOF(Damage, 0x28);

} // namespace Behavior
} // namespace Player

/* Damage's behaviour record (placeholder name, USA GUPE8P address 0x804AFA7C). */
extern const Player::Behavior::UnkBehaviorRecord_80521CC8 lbl_804AFA7C;

#endif
