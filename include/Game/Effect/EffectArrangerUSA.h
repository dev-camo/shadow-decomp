#ifndef GAME_EFFECT_EFFECTARRANGERUSA_H
#define GAME_EFFECT_EFFECTARRANGERUSA_H

#include "Game/Effect/EffectArrangerRW3.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* SonicteamUSA::System::Effect::EffectArrangerUSA (class name and base from RTTI). Only the
 * constructor, the destructor and the object size (from the element factories' allocations) are
 * represented; its own members are not mapped. */
class EffectArrangerUSA : public ::Effect::RW3::EffectArrangerRW3 {
  public:
    EffectArrangerUSA(::Effect::System::EffectElementDefinition *definition,
                      ::Effect::System::EffectLaunchInfo *info,
                      ::Effect::System::EffectManager *manager);
    virtual ~EffectArrangerUSA();
};
CHECK_SIZEOF_GC(EffectArrangerUSA, 0x11C);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
