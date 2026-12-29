/* Effect::PJS::EffectParticle3DPJS constructor and destructor (file name inferred from the class
 * name). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/EffectParticle3DPJS.h"
#include "Game/LandManager.h"
#include "Game/ClumpAttribute.h"

namespace Effect {
namespace PJS {

EffectParticle3DPJS::~EffectParticle3DPJS() {}

EffectParticle3DPJS::EffectParticle3DPJS(System::EffectParticle3DDefinition *definition,
                                         System::EffectLaunchInfo *info,
                                         System::EffectManager *manager)
    : EffectParticle3DUSA(definition, info, manager) {
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    if (m_clump != 0) {
        WorldParm parm = GetClumpWorldParm(m_clump);
        if (parm != WORLD_PARM_NONE) {
            WorldIndex index = GetWorldIndex(parm);
            m_world = LandManager::Instance()->GetWorld(index);
        }
    }
}

} // namespace PJS
} // namespace Effect
