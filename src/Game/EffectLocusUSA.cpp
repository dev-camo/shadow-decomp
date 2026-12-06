/* SonicteamUSA::System::Effect::EffectLocusUSA (class name from RTTI). File name inferred from
 * class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/EffectLocusUSA.h"
#include "Game/UnkEffectFileData.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Initializes EffectLocusUSA and adjusts m_size for this subclass (requires non-null definition
 * when m_flags bit 0 is set). */
EffectLocusUSA::EffectLocusUSA(::Effect::System::UnkEffectElementData7 *definition,
                               ::Effect::System::EffectLaunchInfo *info,
                               ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectLocusRW3(definition, info, manager) {
    m_size -= sizeof(::Effect::RW3::EffectLocusRW3);
    m_size += sizeof(EffectLocusUSA);
    if ((m_flags & 1) == 0) {
        return;
    }
    switch (definition->field_0x3C) {
    case 0:
        field_0x30 = 2;
        break;
    case 1:
        field_0x30 = 3;
        break;
    case 3:
        field_0x30 = 4;
        break;
    case 2:
        field_0x30 = 3;
        break;
    }
}

void EffectLocusUSA::Update(float dt) {
    ::Effect::RW3::EffectLocusRW3::Update(dt);
    if ((m_flags & 1) != 0 && (m_flags & 4) == 0) {
        if ((m_commandFlags & 2) != 0) {
            if ((m_commandFlags & 4) != 0) {
                if (field_0x30 != 5) {
                    field_0x17C = field_0x30;
                    field_0x30 = 5;
                }
            } else if (field_0x30 == 5) {
                field_0x30 = field_0x17C;
            }
            m_commandFlags &= ~2U;
        }
    }
}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
