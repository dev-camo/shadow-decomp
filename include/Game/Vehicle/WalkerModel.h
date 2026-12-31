#ifndef GAME_VEHICLE_WALKERMODEL_H
#define GAME_VEHICLE_WALKERMODEL_H

#include "Game/Vehicle/TVehicleBase.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

struct MaterialParam;
struct Angle3;

namespace Vehicle {

/* The 0x38-byte object that WalkerModel owns (constructor at USA (GUPE8P) 0x8020F198, which
 * receives the vehicle). Class name from the type name of a boost::bind of one of its members,
 * boost::_bi::bind_t<void, boost::_mfi::mf1<void, Vehicle::WalkerModelImpl,
 * Vehicle::MotionEventArgs &>, ...> (USA 0x804EE4C0), whose bound object is the one that holds the
 * model at 0x14 and the flags at 0x18. Its layout is not recovered here: the members below only
 * show that it keeps an int at 0x0, a model (VehicleModel) at 0x14 and flags at 0x18 (BitSet32). */
class WalkerModelImpl;

/* The 4-byte object that Vehicle::Walker allocates and keeps at 0xA0 (constructor at USA (GUPE8P)
 * 0x8020E39C). Name inferred: it owns a WalkerModelImpl through a boost::scoped_ptr, the usual
 * shape of a class and its implementation object (operator-> kept out of line at 0x8020E0E4, the
 * pointer's destructor at 0x8020E32C), and its members forward to that object or its model. Both
 * classes are defined in WalkerModel.cpp; State, Flag and member names (except
 * SetMaterialParam, and with GetFrameMatrix mirroring VehicleModel::GetFrameMatrix) are inferred
 * from their bodies and Walker.cpp. Return types are inferred: a member declared void may pass on
 * its callee's result, which no caller reads. */
class WalkerModel {
  public:
    /* What the model plays (names inferred). An enum: the state takes four bytes here and one
     * byte in the PS2 release (SLUS-21261), where WalkerModelImpl::SetState stores it with sb at
     * 0x4D503C and WalkerModel::GetState reads it with lb at 0x4D42B4. State 2 has no handler. */
    enum State {
        STATE_GROUND = 0, /* MOTION_IDLE, MOTION_WALK or MOTION_MID_RUN by owner speed */
        STATE_DAMAGE = 1, /* MOTION_DAMAGE, then returns to STATE_GROUND */
        STATE_JUMP = 3,   /* MOTION_JUMP_A with OnMotionEvent for MOTION_EVENT_ATTRIBUTE */
        STATE_FALL = 4,   /* MOTION_JUMP_C */
        STATE_LAND = 5,   /* MOTION_JUMP_D */
        STATE_HOVER = 6   /* frame 4/5 effects and MOTION_HOVER */
    };

    /* The motions: the rows of the descriptors' two motion tables. They are named after the
     * walker's motions in GUN_JUMP.MTP. */
    enum Motion {
        MOTION_IDLE,
        MOTION_WALK,
        MOTION_MID_RUN,
        MOTION_TOP_RUN,
        MOTION_DAMAGE,
        MOTION_DAMAGE_AIR_A,
        MOTION_DAMAGE_AIR_B,
        MOTION_DAMAGE_AIR_C,
        MOTION_BREAK_A,
        MOTION_BREAK_B,
        MOTION_BREAK_C,
        MOTION_JUMP_A,
        MOTION_JUMP_B,
        MOTION_JUMP_C,
        MOTION_JUMP_D,
        MOTION_HOVER,
        MOTION_COUNT
    };

    /* Bit indices of WalkerModelImpl::m_flags (names inferred). */
    enum Flag {
        FLAG_HIDDEN = 0,     /* clumps currently hidden */
        FLAG_BLINKING = 1,   /* alternates visibility every other frame */
        FLAG_JUMP_LAUNCH = 3 /* set by OnMotionEvent on MOTION_EVENT_ATTRIBUTE */
    };

    /* 0x8020E39C: allocates the WalkerModelImpl for vehicle. */
    explicit WalkerModel(TVehicleBase *vehicle);
    /* 0x8020E2E0. */
    ~WalkerModel();

    /* 0x8020DF48 and 0x8020DFD0: add the walker cannon's nine or the walker's six resource
     * numbers to the resource requests (RequestResourceByIndex). Neither reads an object, so both
     * are declared static (inferred). */
    static void RequestWalkerCannonResources();
    static void RequestWalkerResources();

    /* 0x8020E034: the flags at 0x18 of the owned object. */
    BitSet32 *GetFlags();
    /* 0x8020E040: the model's IsMotionFinished (whether its motion has ended). */
    bool IsMotionFinished();
    /* 0x8020E068: passes parameters to the model's SetMaterialParam. */
    void SetMaterialParam(const MaterialParam *parameters);
    /* 0x8020E090: shows the model. FLAG_HIDDEN records that it is hidden; when the flag is set,
     * the model's Show sets bit 0x4 (rpATOMICRENDER) on each atomic of its clumps that does not
     * have bit 0x8 set, and the flag is cleared. */
    void Show();
    /* 0x8020E0EC: hides the model. When FLAG_HIDDEN is clear, the model's Hide clears that bit on
     * the same atomics and the flag is set. Neither member changes the motion. */
    void Hide();
    /* 0x8020E140: whether FLAG_BLINKING is set. */
    bool IsBlinking();
    /* 0x8020E16C: stops blinking (clears FLAG_BLINKING and shows the model). */
    void StopBlink();
    /* 0x8020E190: sets FLAG_BLINKING. */
    void StartBlink();
    /* 0x8020E1BC: the model's GetFrame (current motion frame), or the float at USA (GUPE8P)
     * 0x805F6AB8 when there is no model. const is inferred: the original loads m_impl before it
     * saves the link register, which the const form gives and the non-const forms tried do not. */
    float GetMotionFrame() const;
    /* 0x8020E1F4: the model's GetFrameMatrix(index), the matrix of a frame; the model is not
     * checked for null here. */
    Matrix34 *GetFrameMatrix(int index);
    /* 0x8020E22C: passes position and rotation to the model's SetTransform when there is a
     * model. */
    void SetTransform(const Vector3 *position, const Angle3 *rotation);
    /* 0x8020E274: advances the owned object by dt. */
    void Update(float dt);
    /* 0x8020E298: the state at 0x0 of the owned object. */
    State GetState();
    /* 0x8020E2BC: switches the owned object to state. */
    void ChangeState(State state);

  private:
    /* 0x0 */ boost::scoped_ptr<WalkerModelImpl> m_impl;

    /* Copying is not recovered (declared only, as in C++03). */
    WalkerModel(const WalkerModel &);
    WalkerModel &operator=(const WalkerModel &);
};
CHECK_SIZEOF(WalkerModel, 0x4);

} // namespace Vehicle

#endif
