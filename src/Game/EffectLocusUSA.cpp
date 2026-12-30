/* SonicteamUSA::System::Effect::EffectLocusUSA (class name from RTTI). File name inferred from
 * class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/EffectLocusUSA.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectFileData.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Initializes EffectLocusUSA and adjusts m_size for this subclass (requires non-null definition
 * when ELEMENT_ACTIVE is set in m_flags). */
EffectLocusUSA::EffectLocusUSA(::Effect::System::EffectElementDefinition *definition,
                               ::Effect::System::EffectLaunchInfo *info,
                               ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectLocusRW3(definition, info, manager) {
    m_size -= sizeof(::Effect::RW3::EffectLocusRW3);
    m_size += sizeof(EffectLocusUSA);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    const ::Effect::System::EffectLocusDefinition *data =
        static_cast<const ::Effect::System::EffectLocusDefinition *>(definition);
    switch (data->blendMode) {
    case ::Effect::System::EFFECT_BLEND_NORMAL:
        m_renderGroup = ::Effect::System::RENDER_GROUP_TRANS;
        break;
    case ::Effect::System::EFFECT_BLEND_ADD:
        m_renderGroup = ::Effect::System::RENDER_GROUP_ADD;
        break;
    case ::Effect::System::EFFECT_BLEND_SUB:
        m_renderGroup = ::Effect::System::RENDER_GROUP_SUB;
        break;
    case ::Effect::System::EFFECT_BLEND_MULTIPLY:
        m_renderGroup = ::Effect::System::RENDER_GROUP_ADD;
        break;
    }
}

void EffectLocusUSA::Update(float dt) {
    ::Effect::RW3::EffectLocusRW3::Update(dt);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) != 0 &&
        (m_flags & ::Effect::System::ELEMENT_PAUSED) == 0) {
        if ((m_commandFlags & ::Effect::System::COMMAND_GLARE_CHANGED) != 0) {
            if ((m_commandFlags & ::Effect::System::COMMAND_GLARE_ENABLED) != 0) {
                if (m_renderGroup != ::Effect::System::RENDER_GROUP_GLARE) {
                    m_savedRenderGroup = m_renderGroup;
                    m_renderGroup = ::Effect::System::RENDER_GROUP_GLARE;
                }
            } else if (m_renderGroup == ::Effect::System::RENDER_GROUP_GLARE) {
                m_renderGroup = m_savedRenderGroup;
            }
            m_commandFlags &= ~static_cast<unsigned int>(::Effect::System::COMMAND_GLARE_CHANGED);
        }
    }
}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
