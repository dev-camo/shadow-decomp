/* SonicteamUSA::System::Effect::EffectRayUSA (class name from RTTI). File name inferred from the
 * class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/EffectRayUSA.h"
#include "Game/EffectCommandExec.h"
#include "Game/UnkEffectFileData.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Sets m_renderGroup from the definition's blendMode (0: 0, 1 or 2 by EFFECT_DEF_ALPHA_BLEND and
 * EFFECT_DEF_PUNCH_THROUGH; 1 and 2: 3; 3: 4; other values leave the base's value). */
EffectRayUSA::EffectRayUSA(::Effect::System::UnkEffectElementData6 *definition,
                           ::Effect::System::EffectLaunchInfo *info,
                           ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectRayRW3(definition, info, manager) {
    m_size -= sizeof(::Effect::RW3::EffectRayRW3);
    m_size += sizeof(EffectRayUSA);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    switch (definition->blendMode) {
    case 0:
        if ((m_definitionFlags & ::Effect::System::EFFECT_DEF_ALPHA_BLEND) != 0) {
            if ((m_definitionFlags & ::Effect::System::EFFECT_DEF_PUNCH_THROUGH) != 0) {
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

/* After the base update, when COMMAND_GLARE_CHANGED is set in m_commandFlags, saves the current
 * group and switches m_renderGroup to 5 when COMMAND_GLARE_ENABLED is set (skipping the save if
 * already in group 5), or restores m_savedRenderGroup when leaving group 5, then clears
 * COMMAND_GLARE_CHANGED. */
void EffectRayUSA::Update(float dt) {
    ::Effect::RW3::EffectRayRW3::Update(dt);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) != 0 &&
        (m_flags & ::Effect::System::ELEMENT_PAUSED) == 0) {
        if ((m_commandFlags & ::Effect::System::COMMAND_GLARE_CHANGED) != 0) {
            if ((m_commandFlags & ::Effect::System::COMMAND_GLARE_ENABLED) != 0) {
                if (m_renderGroup != 5) {
                    m_savedRenderGroup = m_renderGroup;
                    m_renderGroup = 5;
                }
            } else if (m_renderGroup == 5) {
                m_renderGroup = m_savedRenderGroup;
            }
            m_commandFlags &= ~static_cast<unsigned int>(::Effect::System::COMMAND_GLARE_CHANGED);
        }
    }
}

EffectRayUSA::~EffectRayUSA() {}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
