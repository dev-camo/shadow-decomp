#ifndef GAME_UNKOBJECT_80347A18_H
#define GAME_UNKOBJECT_80347A18_H

#include "Game/TVehicleBase.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct MaterialParam;

/* The 0x1C4-byte cannon model that UnkObject_80347A18 owns (placeholder name after its
 * constructor, USA (GUPE8P) 0x8034808C, which receives the vehicle and a frame matrix). Defined in
 * Game/UnkObject_80347A18.cpp. */
class UnkObject_8034808C;

/* The 4-byte object that Vehicle::Walker keeps at 0x9C when its vehicle kind is 6 (WalkerCannon)
 * (placeholder name after its constructor, USA (GUPE8P) 0x80347A18). It owns a UnkObject_8034808C
 * through a boost::scoped_ptr (operator-> kept out of line at 0x803477CC, the pointer's
 * destructor at 0x803479A8), and its members forward to that object. Defined in
 * Game/UnkObject_80347A18.cpp; the members are named after their addresses and their behaviour
 * is read from their bodies. Return types are inferred: a member declared void may pass on its
 * callee's result, which no caller here reads. */
class UnkObject_80347A18 {
  public:
    /* 0x80347A18: allocates the UnkObject_8034808C for vehicle and frame, the matrix that
     * Walker takes from its model's frame 3. */
    UnkObject_80347A18(Vehicle::TVehicleBase *vehicle, Matrix34 *frame);
    /* 0x8034795C. */
    ~UnkObject_80347A18();

    /* 0x80347770: stores parameters at 0x194 of the owned object and, when it is null, sets its
     * floats at 0x1A8 and 0x1AC to the float at USA (GUPE8P) 0x805FA310. Walker passes the
     * parameters it gives its model (TVehicleBase::SetMaterialParam). */
    void SetMaterialParam(const MaterialParam *parameters);
    /* 0x803477D4 and 0x803477F8: show and hide the cannon's clump. */
    void fn_803477D4();
    void fn_803477F8();
    /* 0x8034781C: stops the blinking (flag 3 of the owned object), then shows the clump. */
    void fn_8034781C();
    /* 0x8034785C, 0x80347888, 0x803478B4, 0x803478E0 and 0x8034790C: set flag 3, clear flag 0,
     * set flag 0, clear flag 1 and set flag 1 of the owned object: start blinking, stop and start
     * aiming at targets, stop and start firing (meanings from the owned object's update). */
    void fn_8034785C();
    void fn_80347888();
    void fn_803478B4();
    void fn_803478E0();
    void fn_8034790C();
    /* 0x80347938: updates the owned object (visibility, model, shots and material parameters). */
    void fn_80347938(float dt);

  private:
    /* 0x0 */ boost::scoped_ptr<UnkObject_8034808C> m_impl;

    /* Copying is not recovered (declared only, as in C++03). */
    UnkObject_80347A18(const UnkObject_80347A18 &);
    UnkObject_80347A18 &operator=(const UnkObject_80347A18 &);
};
CHECK_SIZEOF(UnkObject_80347A18, 0x4);

#endif
