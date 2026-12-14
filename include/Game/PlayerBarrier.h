#ifndef GAME_PLAYERBARRIER_H
#define GAME_PLAYERBARRIER_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {

class PlayerBase;

/* The 0x18-byte object that Barrier's constructor creates with fn_8033E5F8 (placeholder name; its
 * original class name is unknown). */
class UnkBarrierObject_8033E5F8;

/* Player::Barrier (class name and base from RTTI): a 0x30-byte task that Player::Effect's
 * implementation creates (Game/PlayerEffect.cpp). Its constructor (USA (GUPE8P) 0x8033DE30)
 * allocates a 0x18-byte implementation object owned via boost::scoped_ptr at 0x28; Update and the
 * three methods below forward to it without a null check, so the allocation must succeed.
 *
 * Preconditions on the forwarded operations:
 * - player must be non-null.
 * - When player->field_0x230 is non-null, player->field_0x23C must be non-null on effect-start
 *   paths, and non-expired EffectElement weak pointers in field_0x230->field_0x28[1..2] must
 *   remain live until lock().
 * - A non-null child barrier task stored by a previous kind change must remain live until
 *   EndBarrier() clears the raw pointer on clear (fn_8033DCBC / fn_8033DCE0) or replacement
 *   (fn_8033DD04); by contrast, ~Barrier() clears that pointer before calling EndBarrierImmediate()
 *   so destruction does not dereference the child task.
 * - A live sound manager (UnkSoundManagerSingleton_80053164::Instance()) is required on barrier
 *   activation (fn_801D560C) and
 *   across invincibility jingle start (fn_801D3888(5)) and stop (fn_801D3838(5), reachable from
 *   timer expiry in Update, from ~Barrier(), or from cleanup after an invincibility item).
 * - When fn_8033DD04 changes the barrier kind to 2 (heat) or 3 (magnet), the respective factory
 *   preconditions in PlayerBarrierHeatEffect.h (fn_8033FBA0) and PlayerBarrierMagnetEffect.h
 *   (fn_8034064C) apply. */
class Barrier : public Task {
  public:
    Barrier(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~Barrier();
    virtual void Update(float dt);

    /* If bit 0x20 of player->field_0xA8 is set, clears ELEMENT_ACTIVE on the barrier effect and
     * ends the active barrier (dereferences any non-null stored child task to set m_flags |= 1,
     * clears the pointer, and clears bit 0x20). */
    void fn_8033DCBC();
    /* If bit 0x20 of player->field_0xA8 is set, requests stop on the barrier effect and ends the
     * active barrier (dereferencing any non-null stored child task before clearing the pointer). */
    void fn_8033DCE0();
    /* Applies a barrier/invincibility item: 1 = normal barrier (0x22E), 2 = heat barrier (0x238,
     * fn_8033FBA0; see PlayerBarrierHeatEffect.h for factory preconditions), 3 = magnet barrier
     * (0x231, fn_8034064C; see PlayerBarrierMagnetEffect.h for factory preconditions), 4 =
     * invincibility (0x26D, 15.0f timer, jingle 5 via fn_801D3888/fn_801D3838); other values do
     * nothing. */
    void fn_8033DD04(int arg0);

    /* 0x28 */ boost::scoped_ptr<UnkBarrierObject_8033E5F8> field_0x28;

  private:
    Barrier(const Barrier &);
    Barrier &operator=(const Barrier &);
};
CHECK_SIZEOF(Barrier, 0x30);

} // namespace Player

#endif
