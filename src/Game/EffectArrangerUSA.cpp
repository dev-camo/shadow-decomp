/* SonicteamUSA::System::Effect::EffectArrangerUSA (class name from RTTI). File name inferred from
 * the class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/EffectArrangerUSA.h"
#include "Game/EffectLaunchInfoUSA.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* With launch information from the USA resource loader, an active arranger keeps its own copy of
 * that information in m_launchInfo (the destructor deletes it). Unchecked: when the allocation
 * fails, m_launchInfo becomes 0. */
EffectArrangerUSA::EffectArrangerUSA(::Effect::System::EffectArrangerDefinition *definition,
                                     ::Effect::System::EffectLaunchInfo *info,
                                     ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectArrangerRW3(definition, info, manager) {
    m_size -= sizeof(::Effect::RW3::EffectArrangerRW3);
    m_size += sizeof(EffectArrangerUSA);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    EffectLaunchInfoUSA *infoUSA = dynamic_cast<EffectLaunchInfoUSA *>(info);
    if (infoUSA != 0) {
        m_launchInfo = new EffectLaunchInfoUSA(infoUSA->m_file, infoUSA->m_resource);
    }
}

/* Deletes m_launchInfo only when it is the USA copy the constructor made. */
EffectArrangerUSA::~EffectArrangerUSA() {
    if (m_launchInfo != 0 && dynamic_cast<EffectLaunchInfoUSA *>(m_launchInfo) != 0) {
        delete m_launchInfo;
        m_launchInfo = 0;
    }
}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
