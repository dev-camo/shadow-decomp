/* Effect::PJS::EffectParticle3DPJS constructor and destructor (file name inferred from the class
 * name). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Effect/EffectParticle3DPJS.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/ClumpAttribute.h"

namespace Effect {
namespace PJS {

EffectParticle3DPJS::~EffectParticle3DPJS() {}

EffectParticle3DPJS::EffectParticle3DPJS(System::EffectElementDefinition *definition,
                                         System::EffectLaunchInfo *info,
                                         System::EffectManager *manager)
    : EffectParticle3DUSA(definition, info, manager) {
    if (!IsActive()) {
        return;
    }
    if (m_clump) {
        WorldParm parm = GetClumpWorldParm(m_clump);
        if (parm != WORLD_PARM_NONE) {
            WorldIndex index = GetWorldIndex(parm);
            m_world = LandManager::Instance()->GetWorld(index);
        }
    }
}

} // namespace PJS
} // namespace Effect
