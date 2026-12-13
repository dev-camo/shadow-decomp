#ifndef GAME_EFFECTMANAGERUSA_H
#define GAME_EFFECTMANAGERUSA_H

#include "Game/EffectManagerRW3.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Defined in Game/EffectGlobalParamUSA.h. */
struct UnkRecord_8002893C;

/* SonicteamUSA::System::Effect::EffectManagerUSA (class name and bases from RTTI): vtable
 * 0x8051CA58, whose destructor slot holds an out-of-line copy (0x80028C3C) of the inline destructor
 * that Effect::PJS::EffectManagerPJS's destructor expands. Its constructor is inline too. Of its
 * virtual functions only the two RW3 slots it overrides are declared (implementations 0x80028BA4
 * and 0x80027770); the member at 0x54, which neither the constructor nor the destructor touches,
 * is not mapped. */
class EffectManagerUSA : public ::Effect::RW3::EffectManagerRW3 {
  public:
    EffectManagerUSA() {}
    virtual ~EffectManagerUSA() {}
    /* Declared before CreateElement: this makes fn_80437C14, which is defined with the class's
     * other out-of-line members, the first non-inline virtual function, so the vtable and RTTI
     * are emitted in that file (USA (GUPE8P) 0x8051CA58) and not in CreateElement's. Both are
     * overrides, so the order leaves the vtable layout unchanged. */
    virtual void fn_80437C14(RpClump *clump, unsigned char flag, int count, const RwRGBA &color);
    virtual ::Effect::System::EffectElement *
    CreateElement(::Effect::System::UnkEffectElementData *definition,
                  ::Effect::System::EffectLaunchInfo *info);
    /* Returns the record that fn_80028AE8 gets from the object at 0x54, or a default-constructed
     * record when that pointer is null. */
    UnkRecord_8002893C fn_800288D8();
    /* Passes parameters to fn_80028B0C with the object at 0x54; does nothing when that pointer is
     * null. */
    void fn_80028984(const UnkRecord_8002893C &parameters);

    /* The seven render passes, one per effect draw task, each rendering one group (names inferred
     * from the task classes that call them, EffectDrawOpaqTask through EffectDrawShimmerTask). */
    void DrawOpaq();
    void DrawPunch();
    void DrawTrans();
    void DrawAdd();
    void DrawSub();
    /* Renders group 5 inside an update of the effect system's camera; does nothing unless the
     * effect system is an EffectSystemUSA and the camera update begins. */
    void DrawGlare();
    void DrawShimmer();

    /* 0x54 */ u8 field_0x54[0x58 - 0x54];

  private:
    EffectManagerUSA(const EffectManagerUSA &);
    EffectManagerUSA &operator=(const EffectManagerUSA &);
};
CHECK_SIZEOF(EffectManagerUSA, 0x58);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
