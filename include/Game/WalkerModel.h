#ifndef GAME_WALKERMODEL_H
#define GAME_WALKERMODEL_H

#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct MaterialParam;
struct UnkRotation3;

namespace Vehicle {

/* The 0x38-byte object that WalkerModel owns (constructor at USA (GUPE8P) 0x8020F198, which
 * receives the vehicle). Class name from the type name of a boost::bind of one of its members,
 * boost::_bi::bind_t<void, boost::_mfi::mf1<void, Vehicle::WalkerModelImpl,
 * Vehicle::MotionEventArgs &>, ...> (USA 0x804EE4C0), whose bound object is the one that holds the
 * model at 0x14 and the flags at 0x18. Its layout is not recovered here: the members below only
 * show that it keeps an int at 0x0, a model (VehicleModel) at 0x14 and flags at 0x18
 * (UnkBitFlags_80014E04). */
class WalkerModelImpl;

/* The 4-byte object that Vehicle::Walker allocates and keeps at 0xA0 (constructor at USA (GUPE8P)
 * 0x8020E39C). Name inferred: it owns a WalkerModelImpl through a boost::scoped_ptr, the usual
 * shape of a class and its implementation object (operator-> kept out of line at 0x8020E0E4, the
 * pointer's destructor at 0x8020E32C), and its members forward to that object or its model. Both
 * classes are defined in Game/WalkerModel.cpp; the members are named after their addresses and
 * their behaviour is read from their bodies. Return types are inferred: a member declared void may
 * pass on its callee's result, which no caller reads. */
class WalkerModel {
  public:
    /* 0x8020E39C: allocates the WalkerModelImpl for vehicle. */
    explicit WalkerModel(TVehicleBase *vehicle);
    /* 0x8020E2E0. */
    ~WalkerModel();

    /* 0x8020DF48 and 0x8020DFD0: add resource numbers to the resource requests
     * (RequestResourceByIndex), nine and six of them. Neither reads an object, so both are declared
     * static (inferred). */
    static void fn_8020DF48();
    static void fn_8020DFD0();

    /* 0x8020E034: the flags at 0x18 of the owned object. */
    UnkBitFlags_80014E04 *fn_8020E034();
    /* 0x8020E040: the model's fn_8022EC48 (whether its motion has ended). */
    bool fn_8020E040();
    /* 0x8020E068: passes parameters to the model's SetMaterialParam. */
    void SetMaterialParam(const MaterialParam *parameters);
    /* 0x8020E090: shows the model. Flag 0 records that it is hidden; when the flag is set, the
     * model's fn_8022EC6C sets bit 0x4 (rpATOMICRENDER) on each atomic of its clumps that does
     * not have bit 0x8 set, and the flag is cleared. */
    void fn_8020E090();
    /* 0x8020E0EC: hides the model. When flag 0 is clear, the model's fn_8022EC90 clears that bit
     * on the same atomics and the flag is set. Neither member changes the motion. */
    void fn_8020E0EC();
    /* 0x8020E140: whether flag 1 is set. */
    bool fn_8020E140();
    /* 0x8020E16C: calls fn_8020EFC8 on the owned object. */
    void fn_8020E16C();
    /* 0x8020E190: sets flag 1. */
    void fn_8020E190();
    /* 0x8020E1BC: the model's fn_8022EEC4 (current motion frame), or the float at USA (GUPE8P)
     * 0x805F6AB8 when there is no model. const is inferred: the original loads m_impl before it
     * saves the link register, which the const form gives and the non-const forms tried do not. */
    float fn_8020E1BC() const;
    /* 0x8020E1F4: the model's GetFrameMatrix(index), the matrix of a frame; the model is not
     * checked for null here. */
    Matrix34 *fn_8020E1F4(int index);
    /* 0x8020E22C: passes position and rotation to the model's fn_8022EF78 when there is a
     * model. */
    void fn_8020E22C(const Vector3 *position, const UnkRotation3 *rotation);
    /* 0x8020E274: calls fn_8020F044(dt) on the owned object. */
    void fn_8020E274(float dt);
    /* 0x8020E298: the int at 0x0 of the owned object. */
    int fn_8020E298();
    /* 0x8020E2BC: calls fn_8020F024(value) on the owned object. */
    void fn_8020E2BC(int value);

  private:
    /* 0x0 */ boost::scoped_ptr<WalkerModelImpl> m_impl;

    /* Copying is not recovered (declared only, as in C++03). */
    WalkerModel(const WalkerModel &);
    WalkerModel &operator=(const WalkerModel &);
};
CHECK_SIZEOF(WalkerModel, 0x4);

} // namespace Vehicle

#endif
