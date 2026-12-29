#ifndef GAME_EFFECTGLOBALPARAMUSA_H
#define GAME_EFFECTGLOBALPARAMUSA_H

#include "Game/EffectGlobalParamRW3.h"
#include "Game/UnkRecord_8002893C.h"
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
    EffectGlobalParamUSA(::Effect::System::EffectGlobalParamDefinition *definition,
                         ::Effect::System::EffectLaunchInfo *info,
                         ::Effect::System::EffectManager *manager);
    virtual ~EffectGlobalParamUSA();
    virtual void Update(float dt);

    /* 0x1F4 */ UnkRecord_8002893C m_initial4;
    /* 0x200 */ UnkRecord_8002893C m_target4;
};
CHECK_SIZEOF(EffectGlobalParamUSA, 0x20C);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
