#ifndef GAME_EFFECT_EFFECTGLOBALPARAMRW3_H
#define GAME_EFFECT_EFFECTGLOBALPARAMRW3_H

#include "Game/Effect/EffectGlobalParam.h"
#include "Game/Effect/EffectScreenParamsRW3.h"

namespace Effect {
namespace RW3 {

/* Class and base names are recorded in RTTI; member names and parameter qualifiers are inferred. */
class EffectGlobalParamRW3 : public System::EffectGlobalParam {
  public:
    EffectGlobalParamRW3(System::EffectElementDefinition *definition,
                         System::EffectLaunchInfo *info, System::EffectManager *manager);
    virtual ~EffectGlobalParamRW3();
    virtual void Update(float deltaTime);

    /* 0x10C */ GlareParam m_initialGlare;
    /* 0x12C */ GlareParam m_targetGlare;
    /* 0x14C */ BlurParam m_initialBlur;
    /* 0x15C */ BlurParam m_targetBlur;
    /* 0x16C */ ScreenColorParam m_initialScreenColor;
    /* 0x177 */ ScreenColorParam m_targetScreenColor;
    /* 0x184 */ FullScreenShimmerParam m_initialShimmer;
    /* 0x1BC */ FullScreenShimmerParam m_targetShimmer;
};
CHECK_SIZEOF_GC(EffectGlobalParamRW3, 0x1F4);

} // namespace RW3
} // namespace Effect

#endif
