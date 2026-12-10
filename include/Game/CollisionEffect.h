#ifndef GAME_COLLISIONEFFECT_H
#define GAME_COLLISIONEFFECT_H

#include "Game/fn_8040_vector_types.h"
#include "layout_check.h"

/* The object these methods forward to (placeholder name); its type is not recovered. */
struct UnkCollisionEffectState_80344650;

/* The member at CollisionEffect 0x0 (placeholder name): it holds the pointer to the state, and
 * its destructor (0x80344598, USA) passes that pointer to 0x803445E4, which calls the state's
 * deleting destructor (0x80344B7C with 1). */
class UnkCollisionEffectHolder_80344598 {
  public:
    ~UnkCollisionEffectHolder_80344598();

    /* 0x0 */ UnkCollisionEffectState_80344650 *m_state;

  private:
    // Not copyable: the destructor deletes the state (declared only, as in C++03).
    UnkCollisionEffectHolder_80344598(const UnkCollisionEffectHolder_80344598 &);
    UnkCollisionEffectHolder_80344598 &operator=(const UnkCollisionEffectHolder_80344598 &);
};
CHECK_SIZEOF(UnkCollisionEffectHolder_80344598, 0x4);

/* Original RTTI name (from the RTTI of the counted block that holds it). Each method below
 * forwards to a function of the state its member at 0x0 holds (0x803444B0, USA, returns the
 * state's first byte); they are
 * the ones the EggPawn file calls through EnemyWalkerCommon, and their names and parameter
 * spellings are inferred from those calls. */
class CollisionEffect {
  public:
    bool fn_803444B0();
    /* Forwards to the state's 0x80344650 with no other argument; Vehicle::TVehicleCarMove calls
     * it in place of fn_803444E0 when there is nothing to show. */
    void fn_803444BC();
    void fn_803444E0(const Fn8040Vector3 *position, const Fn8040Vector3 *vector, int arg2,
                     unsigned int arg3);
    void fn_80344504(const Fn8040Vector3 *position, const Fn8040Vector3 *vector, int arg2,
                     unsigned int arg3);
    void fn_80344528(float dt);

    /* Creates the state with new and stores it at 0x0 (0x80344608, USA). */
    CollisionEffect();
    /* Destroys the member at 0x0 (0x8034454C, USA). */
    ~CollisionEffect();

    /* 0x0 */ UnkCollisionEffectHolder_80344598 field_0x0;

  private:
    // Not copyable: the member at 0x0 deletes the state (declared only, as in C++03).
    CollisionEffect(const CollisionEffect &);
    CollisionEffect &operator=(const CollisionEffect &);
};
CHECK_SIZEOF(CollisionEffect, 0x4);

#endif
