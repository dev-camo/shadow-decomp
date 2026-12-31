#ifndef GAME_PLAYER_PLAYERBARRIER_H
#define GAME_PLAYER_PLAYERBARRIER_H

#include "Game/Common/ItemKind.h"
#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Player {

class PlayerBase;

/* The 0x18-byte implementation object that Barrier's constructor creates (class name inferred). */
class BarrierImpl;

/* Player::Barrier (class name and base from RTTI): a 0x30-byte task that Player::Effect's
 * implementation creates (PlayerEffect.cpp). Its constructor (USA (GUPE8P) 0x8033DE30)
 * allocates a 0x18-byte implementation object owned via boost::scoped_ptr at 0x28; Update and the
 * three methods below forward to it without a null check, so the allocation must succeed. Method
 * and member names below are inferred from behaviour.
 *
 * Preconditions on the forwarded operations:
 * - player must be non-null.
 * - When player->m_motion is non-null, player->m_effect must be non-null on effect-start paths, and
 *   the effects in the slots EFFECT_SLOT_BARRIER and EFFECT_SLOT_INVINCIBLE of m_motion->m_effects
 *   must remain live until lock().
 * - A non-null child barrier task stored by a previous kind change must remain live until
 *   EndBarrier() clears the raw pointer on clear (ClearBarrierImmediate / ClearBarrier) or
 *   replacement (HandleItem); by contrast, ~Barrier() clears that pointer before calling
 *   EndBarrierImmediate() so destruction does not dereference the child task.
 * - A live sound manager (AudioManager::Instance()) is required on barrier activation
 *   (AudioManager::Play) and when PLAYER_JINGLE_INVINCIBLE starts and stops (the stop is reachable
 *   from timer expiry in Update, from ~Barrier(), or from cleanup after an invincibility item).
 * - When HandleItem changes the barrier kind to 2 (heat) or 3 (magnet), the respective factory
 *   preconditions in PlayerBarrierHeatEffect.h (CreateBarrierHeatEffect) and
 *   PlayerBarrierMagnetEffect.h (CreateBarrierMagnetEffect) apply. */
class Barrier : public Task {
  public:
    Barrier(Task *parent, const boost::shared_ptr<PlayerBase> &player);
    virtual ~Barrier();
    virtual void Update(float dt);

    /* If the status bit Barrier is set, clears ELEMENT_ACTIVE on the barrier effect and ends the
     * active barrier (finishes the stored child task when there is one, clears the pointer, and
     * clears the status bit). */
    void ClearBarrierImmediate();
    /* If the status bit Barrier is set, requests stop on the barrier effect and ends the active
     * barrier (dereferencing any non-null stored child task before clearing the pointer). */
    void ClearBarrier();
    /* Applies an item; other kinds do nothing:
     * - ITEM_BARRIER: normal barrier (COMMON_EFFECT_BARRIER_NORMAL).
     * - ITEM_HEAT_BARRIER: heat barrier (COMMON_EFFECT_BARRIER_FIRE, CreateBarrierHeatEffect; see
     *   PlayerBarrierHeatEffect.h for factory preconditions).
     * - ITEM_MAGNET_BARRIER: magnet barrier (COMMON_EFFECT_BARRIER_THUNDER,
     *   CreateBarrierMagnetEffect; see PlayerBarrierMagnetEffect.h for factory preconditions).
     * - ITEM_UNBEATEN: invincibility (COMMON_EFFECT_INVINCIBLE, 15.0f timer,
     *   PLAYER_JINGLE_INVINCIBLE). */
    void HandleItem(ItemKind item);

    /* 0x28 */ boost::scoped_ptr<BarrierImpl> m_impl;

  private:
    Barrier(const Barrier &);
    Barrier &operator=(const Barrier &);
};
CHECK_SIZEOF(Barrier, 0x30);

} // namespace Player

#endif
