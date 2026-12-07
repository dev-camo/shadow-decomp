#ifndef GAME_BIRDBASE_H
#define GAME_BIRDBASE_H

#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliAttack;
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
namespace BirdBase {

class BirdBase;

/* Model resource descriptor passed to BirdModelBase's constructor (placeholder name; 0x1C bytes,
 * layout inferred from AirWingModel's static descriptor at USA 0x804CD5E4). */
struct UnkBirdModelDesc_804CD5E4 {
    /* 0x00 */ const void *field_0x00;
    /* 0x04 */ s32 field_0x04;
    /* 0x08 */ const u32 *field_0x08;
    /* 0x0C */ s32 field_0x0C;
    /* 0x10 */ const u32 *field_0x10;
    /* 0x14 */ s32 field_0x14;
    /* 0x18 */ s32 field_0x18;
};
CHECK_SIZEOF(Vehicle::BirdBase::UnkBirdModelDesc_804CD5E4, 0x1C);

/* Vehicle::BirdBase::BirdModelBase (class name from RTTI, with no bases): 0x8-byte base class for
 * flying-vehicle model wrappers (e.g. Vehicle::AirWingModel, Vehicle::AirBoltModel). Holds an
 * opaque 0x14-byte Impl via boost::scoped_ptr at 0x4. */
class BirdModelBase {
  public:
    struct Impl;

    /* Allocates the 0x14-byte Impl and stores it in m_impl (null if allocation fails). Impl's
     * constructor allocates a 0x4-byte inner model wrapper (USA 0x8022F058), which separately
     * allocates a 0x6C-byte underlying state object (storing null on allocation failure), using
     * owner (retained as a borrowed pointer for the lifetime of this model) and desc. The
     * wrapper's forwarding methods pass that underlying state through without a null check.
     * Methods below that reach the wrapper therefore require m_impl, the wrapper, and its
     * underlying 0x6C-byte state to be non-null; state-only methods (fn_802C8F60, fn_802C9044)
     * require only m_impl to be non-null. */
    BirdModelBase(BirdBase *owner, const UnkBirdModelDesc_804CD5E4 *desc);
    virtual ~BirdModelBase();

    /* Forwards arg0 to Impl's inner model wrapper (requires m_impl, the wrapper, and its
     * underlying 0x6C-byte state to be non-null). */
    void fn_802C8F14(int arg0);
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
    Fn8040Matrix34 *fn_802C8FC4(int index);
    /* Updates Impl's inner model wrapper transform from position and rotation (requires m_impl,
     * the wrapper, and its underlying 0x6C-byte state to be non-null). */
    void fn_802C9000(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    /* Sets Impl's state to state and resets its substate to 0 (state-only; requires only m_impl to
     * be non-null). */
    void fn_802C9044(int state);
    /* Advances Impl's state machine and updates its inner model wrapper by dt (requires m_impl,
     * the wrapper, and its underlying 0x6C-byte state to be non-null; state 1 also reads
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
    BirdBase(int type, const UnkBirdBaseParams_8053B5E8 *params);
    virtual ~BirdBase();
    virtual void SetPosition(const Fn8040Vector3 *position, const UnkRotation3 *rotation);
    virtual void OnCommand(CharCommand *command);
    virtual void fn_801B6348();
    virtual void Update(float dt);
    virtual void fn_801B62C4();
    virtual void fn_801B6254();
    virtual bool fn_801B6244();
    virtual bool fn_801B622C();
    virtual float fn_801B6224();
    virtual void fn_801B6208();

    /* 0x09C */ UnkBitFlags_80014E04 field_0x9C;
    /* 0x0A0 */ BirdModelBase *m_model; /* name inferred */
    /* 0x0A4 */ u8 field_0xA4[0xEC - 0xA4];
    /* 0x0EC */ float field_0xEC;
    /* 0x0F0 */ u8 field_0xF0[0xF4 - 0xF0];
    /* 0x0F4 */ const UnkBirdBaseParams_8053B5E8 *m_params; /* name inferred */
    /* 0x0F8 */ u8 field_0xF8[0x10C - 0xF8];
    /* 0x10C */ boost::shared_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> field_0x10C;
    /* 0x114 */ UnkBitFlags_80014E04 field_0x114;
    /* 0x118 */ float field_0x118;
    /* 0x11C */ float field_0x11C;
};
CHECK_SIZEOF(Vehicle::BirdBase::BirdBase, 0x120);

} // namespace BirdBase
} // namespace Vehicle

extern "C" {
/* Empty helper called at the start of AirWing::~AirWing (0x802CAD5C). */
void fn_802CAD5C(Vehicle::BirdBase::BirdBase *bird);
/* Post-model setup called by AirWing::fn_801B634C (0x802CAD60). */
void fn_802CAD60(Vehicle::BirdBase::BirdBase *bird);
/* Stores the borrowed matrix pointer at 0x10 of the live inner object at 0x28 of arg0 (0x8034F250;
 * arg0 and its 0x28 inner object must be non-null, and the consumer must stop using matrix before
 * the model owning it is replaced or destroyed). */
void fn_8034F250(void *arg0, Fn8040Matrix34 *matrix);
}

#endif
