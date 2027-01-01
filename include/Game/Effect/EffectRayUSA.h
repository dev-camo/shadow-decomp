#ifndef GAME_EFFECT_EFFECTRAYUSA_H
#define GAME_EFFECT_EFFECTRAYUSA_H

#include "Game/Effect/EffectRayRW3.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* SonicteamUSA::System::Effect::EffectRayUSA (class and base names from RTTI). Update keeps
 * m_renderGroup's previous value in m_savedRenderGroup (name inferred) while holding m_renderGroup
 * at RENDER_GROUP_GLARE. */
class EffectRayUSA : public ::Effect::RW3::EffectRayRW3 {
  public:
    /* Requires a non-null definition when m_flags bit 0 is set after base construction. */
    EffectRayUSA(::Effect::System::EffectElementDefinition *definition,
                 ::Effect::System::EffectLaunchInfo *info,
                 ::Effect::System::EffectManager *manager);
    virtual ~EffectRayUSA() {}
    virtual void Update(float dt);

    /* 0x138 */ int m_savedRenderGroup;
};
CHECK_SIZEOF_GC(EffectRayUSA, 0x13C);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
