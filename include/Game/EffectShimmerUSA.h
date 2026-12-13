#ifndef GAME_EFFECTSHIMMERUSA_H
#define GAME_EFFECTSHIMMERUSA_H

#include "Game/EffectShimmerRW3.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* SonicteamUSA::System::Effect::EffectShimmerUSA (class name and base from RTTI). The constructor
 * is inline: the effect manager's element factory constructs it in place and sets field_0x30 to 6. */
class EffectShimmerUSA : public ::Effect::RW3::EffectShimmerRW3 {
  public:
    EffectShimmerUSA(::Effect::System::UnkEffectElementData10 *definition,
                     ::Effect::System::EffectLaunchInfo *info,
                     ::Effect::System::EffectManager *manager)
        : EffectShimmerRW3(definition, info, manager) {
        field_0x30 = 6;
    }
    virtual ~EffectShimmerUSA();
};
CHECK_SIZEOF(EffectShimmerUSA, 0x1D8);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
