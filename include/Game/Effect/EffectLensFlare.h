#ifndef GAME_EFFECT_EFFECTLENSFLARE_H
#define GAME_EFFECT_EFFECTLENSFLARE_H

#include "Game/Effect/EffectElement.h"
#include "layout_check.h"

namespace Effect {
namespace System {

/* Class and base names are recorded in RTTI; method and member names are inferred. */
class EffectLensFlare : public EffectElement {
  public:
    EffectLensFlare(EffectElementDefinition *definition, EffectLaunchInfo *info,
                    EffectManager *manager);
    virtual ~EffectLensFlare();
    virtual void Update(float deltaTime);

    /* 0xFC */ unsigned int m_definitionFlags;
    /* 0x100 */ float m_progress;
    /* 0x104 */ float m_duration;
};
CHECK_SIZEOF_GC(EffectLensFlare, 0x108);

} // namespace System
} // namespace Effect

#endif
