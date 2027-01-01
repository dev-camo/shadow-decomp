#ifndef GAME_EFFECT_EFFECTSHIMMERUSA_H
#define GAME_EFFECT_EFFECTSHIMMERUSA_H

#include "Game/Effect/EffectShimmerRW3.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* SonicteamUSA::System::Effect::EffectShimmerUSA (class name and base from RTTI). The constructor
 * is inline: the effect manager's element factory constructs it in place and sets m_renderGroup
 * to RENDER_GROUP_SHIMMER. */
class EffectShimmerUSA : public ::Effect::RW3::EffectShimmerRW3 {
  public:
    EffectShimmerUSA(::Effect::System::EffectElementDefinition *definition,
                     ::Effect::System::EffectLaunchInfo *info,
                     ::Effect::System::EffectManager *manager)
        : EffectShimmerRW3(definition, info, manager) {
        m_renderGroup = ::Effect::System::RENDER_GROUP_SHIMMER;
    }
    virtual ~EffectShimmerUSA() {}
};
CHECK_SIZEOF_GC(EffectShimmerUSA, 0x1D8);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
