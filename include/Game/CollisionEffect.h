#ifndef GAME_COLLISIONEFFECT_H
#define GAME_COLLISIONEFFECT_H

#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

/* The object these methods forward to (placeholder name). Defined in Game/CollisionEffect.cpp. */
class UnkCollisionEffectState_80344650;

/* Original RTTI name (from the RTTI of the counted block that holds it). Each method below
 * forwards to a function of the state that m_impl holds (0x803444B0, USA, returns the state's
 * first byte); they are the ones the EggPawn file calls through EnemyWalkerCommon, and their
 * names and parameter spellings are inferred from those calls. m_impl is a boost::scoped_ptr: its
 * destructor (0x80344598, USA) passes the pointer to checked_delete (0x803445E4), which calls the
 * state's deleting destructor (0x80344B7C with 1). It also makes the class non-copyable. */
class CollisionEffect {
  public:
    bool fn_803444B0();
    /* Forwards to the state's 0x80344650 with no other argument; Vehicle::TVehicleCarMove calls
     * it in place of fn_803444E0 when there is nothing to show. */
    void fn_803444BC();
    void fn_803444E0(const Fn8040Vector3 *position, const Fn8040Vector3 *direction, int arg2,
                     unsigned int type);
    void fn_80344504(const Fn8040Vector3 *position, const Fn8040Vector3 *direction, int arg2,
                     unsigned int type);
    void fn_80344528(float dt);

    /* Creates the state with new (0x80344608, USA). */
    CollisionEffect();
    /* Deletes the state through the scoped pointer (0x8034454C, USA). */
    ~CollisionEffect();

    /* 0x0 */ boost::scoped_ptr<UnkCollisionEffectState_80344650> m_impl;
};
CHECK_SIZEOF(CollisionEffect, 0x4);

/* Set (fn_80344420) or restore (fn_803443CC) entry 14 of the collision effects' table and of the
 * player's (placeholder names; behaviour from their bodies). */
extern "C" {
void fn_80344420();
void fn_803443CC();
}

#endif
