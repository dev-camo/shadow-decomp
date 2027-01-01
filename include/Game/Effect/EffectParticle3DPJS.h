#ifndef GAME_EFFECT_EFFECTPARTICLE3DPJS_H
#define GAME_EFFECT_EFFECTPARTICLE3DPJS_H

#include "Game/Effect/EffectParticleUSA.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Effect {
namespace PJS {

/* Effect::PJS::EffectParticle3DPJS (class name and base from RTTI). Adds no members;
 * EffectManagerPJS::CreateElement allocates 0x188 bytes (USA (GUPE8P) 0x801D0C28). */
class EffectParticle3DPJS : public SonicteamUSA::System::Effect::EffectParticle3DUSA {
  public:
    /* When ELEMENT_ACTIVE is set and m_clump is non-null and its model says in which world it is
     * drawn (GetClumpWorldParm), replaces m_world with that world. */
    EffectParticle3DPJS(System::EffectElementDefinition *definition, System::EffectLaunchInfo *info,
                        System::EffectManager *manager);
    virtual ~EffectParticle3DPJS();
};
CHECK_SIZEOF_GC(EffectParticle3DPJS, 0x188);

} // namespace PJS
} // namespace Effect

#endif
