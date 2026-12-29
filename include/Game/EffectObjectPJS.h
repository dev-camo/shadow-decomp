#ifndef GAME_EFFECTOBJECTPJS_H
#define GAME_EFFECTOBJECTPJS_H

#include "Game/EffectObjectUSA.h"
#include "Game/UnkString_8004F888.h"
#include "layout_check.h"

namespace Effect {
namespace PJS {

/* Effect::PJS::EffectObjectPJS (class name and base from RTTI). Adds the registry key string at
 * 0x160, subtracts the base contribution of 0x160 from m_size and adds 0x16C. */
class EffectObjectPJS : public SonicteamUSA::System::Effect::EffectObjectUSA {
  public:
    EffectObjectPJS(System::EffectObjectDefinition *definition, System::EffectLaunchInfo *info,
                    System::EffectManager *manager);
    virtual ~EffectObjectPJS();

    /* 0x160 */ std::string m_key; /* name inferred */
};
CHECK_SIZEOF(EffectObjectPJS, 0x16C);

} // namespace PJS
} // namespace Effect

#endif
