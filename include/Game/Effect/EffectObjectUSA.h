#ifndef GAME_EFFECT_EFFECTOBJECTUSA_H
#define GAME_EFFECT_EFFECTOBJECTUSA_H

#include "Game/Effect/EffectObjectRW3.h"
#include "Game/System/MaterialParam.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* SonicteamUSA::System::Effect::EffectObjectUSA (class name and base from RTTI): an effect object
 * that loads its model from the resource file and keeps one material parameter record for it. */
class EffectObjectUSA : public ::Effect::RW3::EffectObjectRW3 {
  public:
    EffectObjectUSA(::Effect::System::EffectElementDefinition *definition,
                    ::Effect::System::EffectLaunchInfo *info,
                    ::Effect::System::EffectManager *manager);
    virtual ~EffectObjectUSA() {}
    virtual void Update(float deltaTime);

    /* Material parameters applied to m_clump with SetClumpMaterialParam. */
    /* 0x134 */ MaterialParam m_materialParam;
};
CHECK_SIZEOF_GC(EffectObjectUSA, 0x160);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
