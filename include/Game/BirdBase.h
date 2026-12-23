#ifndef GAME_BIRDBASE_H
#define GAME_BIRDBASE_H

#include "Game/TVehicleBase.h"
#include "Game/UnkPathFollower_801B42E0.h"
#include "Game/VehicleAttack.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkModel_8022F058.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliAttack;
class AttackCallbackParam;
} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA

/* Parameter table passed to Vehicle::BirdBase::BirdBase::BirdBase (placeholder name; 23 floats,
 * 0x5C bytes, stored at BirdBase::m_params). Individual field meanings are not yet recovered. */
struct UnkBirdBaseParams_8053B5E8 {
    /* 0x00 */ float field_0x00;
    /* 0x04 */ float field_0x04;
    /* 0x08 */ float field_0x08;
    /* 0x0C */ float field_0x0C;
    /* 0x10 */ float field_0x10;
    /* 0x14 */ float field_0x14;
    /* 0x18 */ float field_0x18;
    /* 0x1C */ float field_0x1C;
    /* 0x20 */ float field_0x20;
    /* 0x24 */ float field_0x24;
    /* 0x28 */ float field_0x28;
    /* 0x2C */ float field_0x2C;
    /* 0x30 */ float field_0x30;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ float field_0x38;
    /* 0x3C */ float field_0x3C;
    /* 0x40 */ float field_0x40;
    /* 0x44 */ float field_0x44;
    /* 0x48 */ float field_0x48;
    /* 0x4C */ float field_0x4C;
    /* 0x50 */ float field_0x50;
    /* 0x54 */ float field_0x54;
    /* 0x58 */ float field_0x58;
};
CHECK_SIZEOF(UnkBirdBaseParams_8053B5E8, 0x5C);

namespace Vehicle {
class AirWingCamera;
namespace BirdBase {

class BirdBase;

/* Vehicle::BirdBase::BirdModelBase (class name from RTTI, with no bases): 0x8-byte base class for
 * flying-vehicle model wrappers (e.g. Vehicle::AirWingModel, Vehicle::AirBoltModel). Holds an
 * opaque 0x14-byte Impl via boost::scoped_ptr at 0x4. */
class BirdModelBase {
  public:
    struct Impl;

    /* What the model plays (names inferred). An enum: the state takes four bytes here and one byte
     * in the PS2 release (SLUS-21261), where fn_802C9500 stores it at 0x5B3740. */
    enum State {
        STATE_IDLE = 0,   /* motion 0 */
        STATE_FLY = 1,    /* motion 1, 2 or 3, by the climb of the owner's velocity */
        STATE_CLIMB = 2,  /* motion 2, the one for a climb; no caller sets this state */
        STATE_DAMAGE = 3, /* motion 4, then STATE_FLY */
    };

    /* Allocates the 0x14-byte Impl and stores it in m_impl (null if allocation fails). Impl's
     * constructor allocates a 0x4-byte inner model wrapper (USA 0x8022F058), which separately
     * allocates a 0x6C-byte underlying state object (storing null on allocation failure), using
     * owner (retained as a borrowed pointer for the lifetime of this model) and desc. The
     * wrapper's forwarding methods pass that underlying state through without a null check.
     * Methods below that reach the wrapper therefore require m_impl, the wrapper, and its
     * underlying 0x6C-byte state to be non-null; state-only methods (fn_802C8F60, fn_802C9044)
     * require only m_impl to be non-null. */
    BirdModelBase(BirdBase *owner, const UnkModelDesc_804CD5E4 *desc);
    virtual ~BirdModelBase();

    /* Forwards parameters to Impl's inner model wrapper (UnkModel_8022F058::fn_8022EC24, which
     * keeps the pointer; requires m_impl, the wrapper, and its underlying 0x6C-byte state to be
     * non-null). */
    void fn_802C8F14(const Unk801A35ACParameters *parameters);
    /* Clears Impl's flag bit 1 and, if flag bit 0 is set, invokes the inner model wrapper's
     * fn_8022EC6C and clears flag bit 0 (requires m_impl to be non-null, and both the wrapper and
     * its underlying 0x6C-byte state to be non-null when bit 0 is set). */
    void fn_802C8F3C();
    /* Sets Impl's flag bit 1 (state-only; requires only m_impl to be non-null). */
    void fn_802C8F60();
    /* Queries the float value from Impl's inner model wrapper (requires m_impl, the wrapper, and
     * its underlying 0x6C-byte state to be non-null). */
    float fn_802C8F98();
    /* Returns a borrowed pointer to matrix index from Impl's inner model wrapper (requires m_impl,
     * the wrapper, and its underlying 0x6C-byte state to be non-null). The callee at USA
     * 0x8022FCE8 computes frames + index * 0x34 + 4 without a range check, so index must address
     * an existing frame in the live frame array; the returned pointer remains valid only while the
     * inner model is alive. */
    Matrix34 *fn_802C8FC4(int index);
    /* Updates Impl's inner model wrapper transform from position and rotation (requires m_impl,
     * the wrapper, and its underlying 0x6C-byte state to be non-null). */
    void fn_802C9000(const Vector3 *position, const UnkRotation3 *rotation);
    /* Sets Impl's state to state and resets its substate to 0 (state-only; requires only m_impl to
     * be non-null). */
    void fn_802C9044(State state);
    /* Advances Impl's state machine and updates its inner model wrapper by dt (requires m_impl,
     * the wrapper, and its underlying 0x6C-byte state to be non-null; STATE_FLY also reads
     * owner->field_0x18). */
    void fn_802C9068(float dt);

    /* 0x4 */ boost::scoped_ptr<Impl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Vehicle::BirdBase::BirdModelBase, 0x8);

/* Vehicle::BirdBase::BirdBase (class name from RTTI, with CharInfo and Vehicle::TVehicleBase as its
 * bases): 0x120-byte base class for bird/flying vehicles such as AirWing. Layout comes from its
 * constructor (0x802CC0E8) and AirWing's member accesses. */
class BirdBase : public TVehicleBase {
  public:
    /* What the vehicle does (names inferred). An enum, as for the model: the PS2 release
     * (SLUS-21261) reads one byte in Update (0x5B2878). */
    enum State {
        STATE_IDLE = 0,
        STATE_JOIN_PATH = 1, /* a character has got in: flies to the path */
        STATE_FLY = 2,       /* flies along the path */
        STATE_STOP = 3,      /* the character has left */
        STATE_DESTROYED = 4,
    };

    BirdBase(int type, const UnkBirdBaseParams_8053B5E8 *params);
    virtual ~BirdBase();
    virtual void SetPosition(const Vector3 *position, const UnkRotation3 *rotation);
    virtual void OnCommand(CharCommand *command);
    virtual void fn_801B6348(UnkHitArgs_801B6348 &args);
    virtual void Update(float dt);
    virtual void fn_801B62C4(const boost::weak_ptr<CharInfo> &character);
    virtual void fn_801B6254();
    virtual bool fn_801B6244();
    virtual bool fn_801B622C();
    virtual float fn_801B6224();
    virtual void fn_801B6208(const Unk801A35ACParameters *parameters);

    /* Empty; called at the start of the AirWing and AirBolt destructors. */
    void fn_802CAD5C();
    /* Post-model setup: creates the attack object with the two damage callbacks. */
    void fn_802CAD60();

  private:
    /* Sets field_0x9C bit 9 while the attack probe touches a character of type 0x74. */
    void fn_802C977C();
    /* Turns the vehicle from the steering input in field_0xE0, levels it out (bit 7) and limits
     * the pitch and yaw (bit 6), relative to the path frame while on the path (bit 10). */
    void fn_802C98F4(float dt);
    /* Pulls the vehicle back toward the path (bit 5). */
    void fn_802CA11C(float dt);
    /* Keeps the vehicle within m_params->field_0x38 of the path point. */
    void fn_802CA2C0();
    /* Switches to path-relative flight: converts the position, velocity and rotation into the
     * path's frame and sets bit 10. */
    void fn_802CA378();
    /* Attaches to the path at the current position and returns the inverse of the path frame. */
    Matrix34 fn_802CA4C0();
    /* Path-relative flight (bit 10); leaves the path through fn_801B6030 at its end. */
    void fn_802CA594(float dt);
    /* Free flight. */
    void fn_802CA898(float dt);
    void fn_802CA990(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802CA9F8(float damage, const Vector3 *position, const Vector3 *normal);
    void fn_802CAAF8(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    void fn_802CAB54(SonicteamUSA::System::CharaColli::AttackCallbackParam &param);
    /* Takes damage: at 1 or more, once per cooldown (m_params->field_0x54), loses health and
     * vibrates the controller harder. */
    void fn_802CAC14(float damage, const Vector3 *position, const Vector3 *direction);
    /* Goes on to the next substate (field_0xF8) of the state. Matching workaround: an inferred
     * inline member (name inferred). Update calls fn_802CB190 (USA (GUPE8P) 0x802CBABC), which uses
     * it, although the compiler expands a function of that size unless it contains a call that
     * could be expanded as well. Revisit when a release with a copy turns up. */
    void NextStep() {
        field_0xF8++;
    }
    /* The functions of STATE_STOP, STATE_FLY and STATE_JOIN_PATH. */
    void fn_802CB190(float dt);
    void fn_802CB210(float dt);
    void fn_802CB3F4(float dt);

  public:
    /* 0x09C */ UnkBitFlags_80014E04 field_0x9C;
    /* 0x0A0 */ BirdModelBase *m_model; /* name inferred */
    /* 0x0A4 */ Vector3 field_0xA4;
    /* 0x0B0 */ UnkRotation3 field_0xB0;
    /* 0x0BC */ Vector3 field_0xBC;
    /* 0x0C8 */ Vector3 field_0xC8;
    /* 0x0D4 */ Vector3 field_0xD4;
    /* 0x0E0 */ Vector3 field_0xE0; /* steering input of this frame */
    /* 0x0EC */ float field_0xEC;   /* forward acceleration */
    /* 0x0F0 */ float field_0xF0;
    /* 0x0F4 */ const UnkBirdBaseParams_8053B5E8 *m_params; /* name inferred */
    /* The step within the state field_0xFC. */
    /* 0x0F8 */ int field_0xF8;
    /* 0x0FC */ State field_0xFC;
    /* 0x100 */ AirWingCamera *field_0x100;
    /* 0x104 */ UnkPathFollower_801B42E0 field_0x104;
    /* 0x108 */ UnkVehicleAttack_801B4EBC field_0x108;
    /* 0x10C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> field_0x10C;
    /* 0x114 */ UnkBitFlags_80014E04 field_0x114;
    /* 0x118 */ float field_0x118; /* damage cooldown */
    /* 0x11C */ float field_0x11C;
};
CHECK_SIZEOF(Vehicle::BirdBase::BirdBase, 0x120);

} // namespace BirdBase
} // namespace Vehicle

extern "C" {
/* Stores the borrowed matrix pointer at 0x10 of the live inner object at 0x28 of arg0 (0x8034F250;
 * arg0 and its 0x28 inner object must be non-null, and the consumer must stop using matrix before
 * the model owning it is replaced or destroyed). */
void fn_8034F250(void *arg0, Matrix34 *matrix);
}

#endif
