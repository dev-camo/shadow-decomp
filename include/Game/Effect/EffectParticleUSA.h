#ifndef GAME_EFFECT_EFFECTPARTICLEUSA_H
#define GAME_EFFECT_EFFECTPARTICLEUSA_H

#include "Game/Effect/EffectParticle3DRW3.h"
#include "Game/Effect/EffectParticleRW3.h"
#include <dolphin/types.h>
#include "layout_check.h"

struct MaterialParam;

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* SonicteamUSA::System::Effect::EffectParticleUSA (class and base names from RTTI). Update keeps
 * m_renderGroup's previous value in m_savedRenderGroup (name inferred) while holding m_renderGroup
 * at RENDER_GROUP_GLARE. */
class EffectParticleUSA : public ::Effect::RW3::EffectParticleRW3 {
  public:
    EffectParticleUSA(::Effect::System::EffectElementDefinition *definition,
                      ::Effect::System::EffectLaunchInfo *info,
                      ::Effect::System::EffectManager *manager);
    virtual ~EffectParticleUSA();
    virtual void Update(float dt);

    /* 0x148 */ int m_savedRenderGroup;
};
CHECK_SIZEOF_GC(EffectParticleUSA, 0x14C);

/* SonicteamUSA::System::Effect::EffectParticle3DUSA (class name and base from RTTI). Its
 * constructor (USA (GUPE8P) 0x80028034) subtracts the base contribution of 0x17C from m_size and
 * adds 0x188, and zeroes m_materialParams and m_materialParamSet; its destructor (0x80027FA0)
 * deletes both arrays with operator delete[]. */
class EffectParticle3DUSA : public ::Effect::RW3::EffectParticle3DRW3 {
  public:
    EffectParticle3DUSA(::Effect::System::EffectElementDefinition *definition,
                        ::Effect::System::EffectLaunchInfo *info,
                        ::Effect::System::EffectManager *manager);
    virtual ~EffectParticle3DUSA();
    virtual void Update(float deltaTime);

    /* Saves and restores EffectElement::m_renderGroup in Update (0x80027F5C, 0x80027F78; name
     * inferred). */
    /* 0x17C */ int m_savedRenderGroup;
    /* Per-particle parameter array constructed with MaterialParam (0x80028230-0x80028254)
     * and passed to SetClumpMaterialParam in Update (0x80027F0C). */
    /* 0x180 */ MaterialParam *m_materialParams;
    /* One flag per particle: 1 once Update has passed the particle's entry of m_materialParams to
     * SetClumpMaterialParam (name inferred). Update reads the bytes with sign extension
     * (0x80027EF0-0x80027EF4). */
    /* 0x184 */ s8 *m_materialParamSet;
};
CHECK_SIZEOF_GC(EffectParticle3DUSA, 0x188);

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA

#endif
