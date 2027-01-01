#ifndef GAME_EFFECT_EFFECTLOCUSUSA_H
#define GAME_EFFECT_EFFECTLOCUSUSA_H

#include "Game/Effect/EffectLocusRW3.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Original RTTI name. Extends EffectLocusRW3 with saved m_renderGroup state in m_savedRenderGroup
 * (name inferred). On an active, unpaused effect, Update saves the current group when switching to
 * RENDER_GROUP_GLARE and restores it when leaving that group (driven by COMMAND_GLARE_CHANGED and
 * COMMAND_GLARE_ENABLED in m_commandFlags). */
class EffectLocusUSA : public ::Effect::RW3::EffectLocusRW3 {
  public:
    /* Requires non-null definition when ELEMENT_ACTIVE is set in m_flags after base
     * construction. */
    EffectLocusUSA(::Effect::System::EffectElementDefinition *definition,
                   ::Effect::System::EffectLaunchInfo *info,
                   ::Effect::System::EffectManager *manager);
    virtual ~EffectLocusUSA() {}
    virtual void Update(float dt);

    /* 0x17C */ int m_savedRenderGroup;
};
CHECK_SIZEOF_GC(EffectLocusUSA, 0x180);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
