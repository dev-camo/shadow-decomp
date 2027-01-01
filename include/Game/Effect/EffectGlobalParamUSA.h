#ifndef GAME_EFFECT_EFFECTGLOBALPARAMUSA_H
#define GAME_EFFECT_EFFECTGLOBALPARAMUSA_H

#include "Game/Effect/EffectGlobalParamRW3.h"
#include "Game/Effect/VolumeShadowParam.h"
#include "rw/rwcore.h"
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Class and base names are recorded in RTTI; member names are inferred. Handles
 * EFFECT_GLOBAL_PARAM_VOLUME_SHADOW records through EffectManagerUSA, as EffectGlobalParamRW3
 * does for EFFECT_GLOBAL_PARAM_GLARE through EFFECT_GLOBAL_PARAM_FULL_SCREEN_SHIMMER. */
class EffectGlobalParamUSA : public ::Effect::RW3::EffectGlobalParamRW3 {
  public:
    EffectGlobalParamUSA(::Effect::System::EffectElementDefinition *definition,
                         ::Effect::System::EffectLaunchInfo *info,
                         ::Effect::System::EffectManager *manager);
    virtual ~EffectGlobalParamUSA();
    virtual void Update(float dt);

    /* 0x1F4 */ VolumeShadowParam m_initialVolumeShadow;
    /* 0x200 */ VolumeShadowParam m_targetVolumeShadow;
};
CHECK_SIZEOF_GC(EffectGlobalParamUSA, 0x20C);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
