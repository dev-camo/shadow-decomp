/* SonicteamUSA::System::Effect::EffectRayUSA (class name from RTTI). File name inferred from the
 * class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/EffectRayUSA.h"
#include "Game/UnkEffectFileData.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Sets m_renderGroup from the definition's field_0x4C (0: 0, 1 or 2 by m_definitionFlags bits 2
 * and 3; 1 and 2: 3; 3: 4; other values leave the base's value). */
EffectRayUSA::EffectRayUSA(::Effect::System::UnkEffectElementData6 *definition,
                           ::Effect::System::EffectLaunchInfo *info,
                           ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectRayRW3(definition, info, manager) {
    m_size -= sizeof(::Effect::RW3::EffectRayRW3);
    m_size += sizeof(EffectRayUSA);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    switch (definition->field_0x4C) {
    case 0:
        if ((m_definitionFlags & 4) != 0) {
            if ((m_definitionFlags & 8) != 0) {
                m_renderGroup = 1;
            } else {
                m_renderGroup = 2;
            }
        } else {
            m_renderGroup = 0;
        }
        break;
    case 1:
        m_renderGroup = 3;
        break;
    case 3:
        m_renderGroup = 4;
        break;
    case 2:
        m_renderGroup = 3;
        break;
    }
}

/* After the base update, a pending m_commandFlags bit 1 switches m_renderGroup to 5 (saving the
 * old value) when bit 2 is set, or restores the saved value when bit 2 is clear, then clears
 * bit 1. */
void EffectRayUSA::Update(float dt) {
    ::Effect::RW3::EffectRayRW3::Update(dt);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) != 0 &&
        (m_flags & ::Effect::System::ELEMENT_FLAG_4) == 0) {
        if ((m_commandFlags & 2) != 0) {
            if ((m_commandFlags & 4) != 0) {
                if (m_renderGroup != 5) {
                    m_savedRenderGroup = m_renderGroup;
                    m_renderGroup = 5;
                }
            } else if (m_renderGroup == 5) {
                m_renderGroup = m_savedRenderGroup;
            }
            m_commandFlags &= ~2U;
        }
    }
}

EffectRayUSA::~EffectRayUSA() {}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
