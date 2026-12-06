#ifndef GAME_EFFECTGLOBALPARAMUSA_H
#define GAME_EFFECTGLOBALPARAMUSA_H

#include "Game/EffectGlobalParamRW3.h"
#include "Game/EffectManagerPJS.h"
#include "rw/rwcore.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* 0xC-byte parameter record that EffectManagerUSA reads and applies through its object at 0x54
 * and EffectGlobalParamUSA keeps two of (placeholder name; original type name unknown). The
 * out-of-line constructor (0x8002893C) clears both bytes, sets field_0x4 to 8 and field_0x8 to
 * opaque white. */
struct UnkRecord_8002893C {
    UnkRecord_8002893C();

    /* 0x00 */ unsigned char field_0x0;
    /* 0x01 */ unsigned char field_0x1;
    /* 0x04 */ int field_0x4;
    /* 0x08 */ RwRGBA field_0x8;
};
CHECK_SIZEOF(UnkRecord_8002893C, 0xC);

/* Class and base names are recorded in RTTI; member names are inferred. Handles parameter
 * records of type 4 through EffectManagerUSA, as EffectGlobalParamRW3 does for types 0 to 3. */
class EffectGlobalParamUSA : public ::Effect::RW3::EffectGlobalParamRW3 {
  public:
    EffectGlobalParamUSA(::Effect::System::UnkEffectElementData8 *definition,
                         ::Effect::System::EffectLaunchInfo *info,
                         ::Effect::System::EffectManager *manager);
    virtual ~EffectGlobalParamUSA();
    virtual void Update(float dt);

    /* 0x1F4 */ UnkRecord_8002893C m_initial4;
    /* 0x200 */ UnkRecord_8002893C m_target4;
};
CHECK_SIZEOF(EffectGlobalParamUSA, 0x20C);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
