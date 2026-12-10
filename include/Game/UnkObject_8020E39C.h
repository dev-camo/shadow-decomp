#ifndef GAME_UNKOBJECT_8020E39C_H
#define GAME_UNKOBJECT_8020E39C_H

#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct Unk801A35ACParameters;
struct UnkRotation3;

/* The 0x38-byte object that UnkObject_8020E39C owns (placeholder name after its constructor, USA
 * (GUPE8P) 0x8020F198, which receives the vehicle). Its layout is not recovered here: the members
 * below only show that it keeps an int at 0x0, a model (UnkModel_8022F058) at 0x14 and flags at
 * 0x18 (UnkBitFlags_80014E04). */
class UnkObject_8020F198;

/* The 4-byte object that Vehicle::Walker allocates and keeps at 0xA0 (placeholder name after its
 * constructor, USA (GUPE8P) 0x8020E39C). It owns a UnkObject_8020F198 through a boost::scoped_ptr
 * (operator-> kept out of line at 0x8020E0E4, the pointer's destructor at 0x8020E32C), and its
 * members forward to that object or its model. Its code lies at 0x8020DF48-0x8020E3EC, in a file
 * that is not decompiled; the members are named after their addresses and their behaviour is read
 * from their bodies. Return types are inferred: a member declared void may pass on its callee's
 * result, which no caller here reads. */
class UnkObject_8020E39C {
  public:
    /* 0x8020E39C: allocates the UnkObject_8020F198 for vehicle. */
    explicit UnkObject_8020E39C(Vehicle::TVehicleBase *vehicle);
    /* 0x8020E2E0. */
    ~UnkObject_8020E39C();

    /* 0x8020DF48 and 0x8020DFD0: add resource numbers to the resource list (fn_8006B50C), nine
     * and six of them. Neither reads an object, so both are declared static (inferred). */
    static void fn_8020DF48();
    static void fn_8020DFD0();

    /* 0x8020E034: the flags at 0x18 of the owned object. */
    UnkBitFlags_80014E04 *fn_8020E034();
    /* 0x8020E040: the model's fn_8022EC48 (whether its motion has ended). */
    bool fn_8020E040();
    /* 0x8020E068: passes parameters to the model's fn_8022EC24. */
    void fn_8020E068(const Unk801A35ACParameters *parameters);
    /* 0x8020E090: when flag 0 is set, calls the model's fn_8022EC6C and clears the flag. */
    void fn_8020E090();
    /* 0x8020E0EC: when flag 0 is clear, calls the model's fn_8022EC90 and sets the flag. */
    void fn_8020E0EC();
    /* 0x8020E140: whether flag 1 is set. */
    bool fn_8020E140();
    /* 0x8020E16C: calls fn_8020EFC8 on the owned object. */
    void fn_8020E16C();
    /* 0x8020E190: sets flag 1. */
    void fn_8020E190();
    /* 0x8020E1BC: the model's fn_8022EEC4 (current motion frame), or the float at USA (GUPE8P)
     * 0x805F6AB8 when there is no model. */
    float fn_8020E1BC();
    /* 0x8020E1F4: the model's fn_8022EEE8(index), the matrix of a frame; the model is not
     * checked for null here. */
    Fn8040Matrix34 *fn_8020E1F4(int index);
    /* 0x8020E22C: passes position and rotation to the model's fn_8022EF78 when there is a
     * model. */
    void fn_8020E22C(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* 0x8020E274: calls fn_8020F044(dt) on the owned object. */
    void fn_8020E274(float dt);
    /* 0x8020E298: the int at 0x0 of the owned object. */
    int fn_8020E298();
    /* 0x8020E2BC: calls fn_8020F024(value) on the owned object. */
    void fn_8020E2BC(int value);

  private:
    /* 0x0 */ boost::scoped_ptr<UnkObject_8020F198> m_impl;

    /* Copying is not recovered (declared only, as in C++03). */
    UnkObject_8020E39C(const UnkObject_8020E39C &);
    UnkObject_8020E39C &operator=(const UnkObject_8020E39C &);
};
CHECK_SIZEOF(UnkObject_8020E39C, 0x4);

#endif
