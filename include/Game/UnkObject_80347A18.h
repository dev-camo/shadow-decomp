#ifndef GAME_UNKOBJECT_80347A18_H
#define GAME_UNKOBJECT_80347A18_H

#include "Game/TVehicleBase.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct Unk801A35ACParameters;

/* The 0x1C4-byte object that UnkObject_80347A18 owns (placeholder name after its constructor, USA
 * (GUPE8P) 0x8034808C, which receives the vehicle and a frame matrix). Its layout is not
 * recovered here: the members below only show the stored pointer to the Unk801A35ACParameters
 * at 0x194 (fn_80347770 stores it, then reloads it for its null test), flags at 0x188
 * (UnkBitFlags_80014E04) and two floats at 0x1A8 and 0x1AC. */
class UnkObject_8034808C;

/* The 4-byte object that Vehicle::Walker keeps at 0x9C when its vehicle type is 6 (WalkerCannon)
 * (placeholder name after its constructor, USA (GUPE8P) 0x80347A18). It owns a UnkObject_8034808C
 * through a boost::scoped_ptr (operator-> kept out of line at 0x803477CC, the pointer's
 * destructor at 0x803479A8), and its members forward to that object. Its code lies at
 * 0x80347770-0x80347A70, in a file that is not decompiled; the members are named after their
 * addresses and their behaviour is read from their bodies. Return types are inferred: a member
 * declared void may pass on its callee's result, which no caller here reads. */
class UnkObject_80347A18 {
  public:
    /* 0x80347A18: allocates the UnkObject_8034808C for vehicle and frame, the matrix that
     * Walker takes from its model's frame 3. */
    UnkObject_80347A18(Vehicle::TVehicleBase *vehicle, Fn8040Matrix34 *frame);
    /* 0x8034795C. */
    ~UnkObject_80347A18();

    /* 0x80347770: stores parameters at 0x194 of the owned object and, when it is null, sets its
     * floats at 0x1A8 and 0x1AC to the float at USA (GUPE8P) 0x805FA310. Walker passes the
     * parameters it gives its model (fn_801B6208). */
    void fn_80347770(const Unk801A35ACParameters *parameters);
    /* 0x803477D4 and 0x803477F8: call fn_80347D10 and fn_80347D74 on the owned object. */
    void fn_803477D4();
    void fn_803477F8();
    /* 0x8034781C: clears flag 3 of the owned object, then calls fn_80347D10 on it. */
    void fn_8034781C();
    /* 0x8034785C, 0x80347888, 0x803478B4, 0x803478E0 and 0x8034790C: set flag 3, clear flag 0,
     * set flag 0, clear flag 1 and set flag 1 of the owned object. */
    void fn_8034785C();
    void fn_80347888();
    void fn_803478B4();
    void fn_803478E0();
    void fn_8034790C();
    /* 0x80347938: calls fn_80347DD8(dt) on the owned object. */
    void fn_80347938(float dt);

  private:
    /* 0x0 */ boost::scoped_ptr<UnkObject_8034808C> m_impl;

    /* Copying is not recovered (declared only, as in C++03). */
    UnkObject_80347A18(const UnkObject_80347A18 &);
    UnkObject_80347A18 &operator=(const UnkObject_80347A18 &);
};
CHECK_SIZEOF(UnkObject_80347A18, 0x4);

#endif
