#ifndef GAME_EFFECTOBJECTPJS_H
#define GAME_EFFECTOBJECTPJS_H

#include "Game/EffectObjectRW3.h"
#include "Game/UnkString_8004F888.h"
#include "Game/fn_80027D5C.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* SonicteamUSA::System::Effect::EffectObjectUSA (class name and base from RTTI). Its constructor
 * (USA (GUPE8P) 0x80027B9C) constructs Unk801A35ACParameters at 0x134, subtracts the base
 * contribution of 0x134 from m_size and adds 0x160; its destructor is at 0x80027A4C and its
 * Update override at 0x80027AB4. */
class EffectObjectUSA : public ::Effect::RW3::EffectObjectRW3 {
  public:
    EffectObjectUSA(::Effect::System::UnkEffectElementData4 *definition,
                    ::Effect::System::EffectLaunchInfo *info,
                    ::Effect::System::EffectManager *manager);
    virtual ~EffectObjectUSA();
    virtual void Update(float deltaTime);

    /* 0x134 */ Unk801A35ACParameters field_0x134;
};
CHECK_SIZEOF(EffectObjectUSA, 0x160);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

namespace Effect {
namespace PJS {

/* Effect::PJS::EffectObjectPJS (class name and base from RTTI). Adds the registry key string at
 * 0x160, subtracts the base contribution of 0x160 from m_size and adds 0x16C. */
class EffectObjectPJS : public SonicteamUSA::System::Effect::EffectObjectUSA {
  public:
    EffectObjectPJS(System::UnkEffectElementData4 *definition, System::EffectLaunchInfo *info,
                    System::EffectManager *manager);
    virtual ~EffectObjectPJS();

    /* 0x160 */ UnkString_8004F888 m_key; /* name inferred */
};
CHECK_SIZEOF(EffectObjectPJS, 0x16C);

} // namespace PJS
} // namespace Effect

#endif
