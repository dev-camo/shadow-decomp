/* Effect::PJS::EffectParticle3DPJS constructor and destructor (file name inferred from the class
 * name). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/EffectParticle3DPJS.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"

namespace Effect {
namespace PJS {

EffectParticle3DPJS::~EffectParticle3DPJS() {}

EffectParticle3DPJS::EffectParticle3DPJS(const System::UnkEffectElementData5 *definition,
                                         System::EffectLaunchInfo *info,
                                         System::EffectManager *manager)
    : EffectParticle3DUSA(definition, info, manager) {
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    if (m_clump != 0) {
        int slot = fn_80169364(m_clump);
        if (slot != 0) {
            int index = fn_80169350(slot);
            m_world = UnkManager_8003A840::Instance()->GetWorld(index);
        }
    }
}

} // namespace PJS
} // namespace Effect
