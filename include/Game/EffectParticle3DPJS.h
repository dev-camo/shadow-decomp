#ifndef GAME_EFFECTPARTICLE3DPJS_H
#define GAME_EFFECTPARTICLE3DPJS_H

#include "Game/EffectParticleUSA.h"
#include <dolphin/types.h>
#include "layout_check.h"

namespace Effect {
namespace PJS {

/* Effect::PJS::EffectParticle3DPJS (class name and base from RTTI). Adds no members;
 * EffectManagerPJS::CreateElement allocates 0x188 bytes (USA (GUPE8P) 0x801D0C28). */
class EffectParticle3DPJS : public SonicteamUSA::System::Effect::EffectParticle3DUSA {
  public:
    /* When ELEMENT_ACTIVE is set and m_clump is non-null with a non-zero fn_80169364(m_clump),
     * replaces m_world with the world table entry for fn_80169350(fn_80169364(m_clump)). */
    EffectParticle3DPJS(const System::UnkEffectElementData5 *definition,
                        System::EffectLaunchInfo *info, System::EffectManager *manager);
    virtual ~EffectParticle3DPJS();
};
CHECK_SIZEOF(EffectParticle3DPJS, 0x188);

} // namespace PJS
} // namespace Effect

#endif
