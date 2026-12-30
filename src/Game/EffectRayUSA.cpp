/* SonicteamUSA::System::Effect::EffectRayUSA (class name from RTTI). File name inferred from the
 * class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/EffectRayUSA.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectFileData.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Sets m_renderGroup from the definition's blendMode (EFFECT_BLEND_NORMAL: OPAQ, PUNCH, or TRANS
 * by EFFECT_DEF_ALPHA_BLEND and EFFECT_DEF_PUNCH_THROUGH; EFFECT_BLEND_ADD and
 * EFFECT_BLEND_MULTIPLY: RENDER_GROUP_ADD; EFFECT_BLEND_SUB: RENDER_GROUP_SUB; other values leave
 * the base's value). */
EffectRayUSA::EffectRayUSA(::Effect::System::EffectElementDefinition *definition,
                           ::Effect::System::EffectLaunchInfo *info,
                           ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectRayRW3(definition, info, manager) {
    m_size -= sizeof(::Effect::RW3::EffectRayRW3);
    m_size += sizeof(EffectRayUSA);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    const ::Effect::System::EffectRayDefinition *data =
        static_cast<const ::Effect::System::EffectRayDefinition *>(definition);
    switch (data->blendMode) {
    case ::Effect::System::EFFECT_BLEND_NORMAL:
        if ((m_definitionFlags & ::Effect::System::EFFECT_DEF_ALPHA_BLEND) != 0) {
            if ((m_definitionFlags & ::Effect::System::EFFECT_DEF_PUNCH_THROUGH) != 0) {
                m_renderGroup = ::Effect::System::RENDER_GROUP_PUNCH;
            } else {
                m_renderGroup = ::Effect::System::RENDER_GROUP_TRANS;
            }
        } else {
            m_renderGroup = ::Effect::System::RENDER_GROUP_OPAQ;
        }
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

/* After the base update, if the element is still active and not paused and COMMAND_GLARE_CHANGED
 * is set in m_commandFlags, saves the current group and switches m_renderGroup to
 * RENDER_GROUP_GLARE when COMMAND_GLARE_ENABLED is set (skipping the save if already in
 * RENDER_GROUP_GLARE), or restores m_savedRenderGroup when leaving RENDER_GROUP_GLARE, then
 * clears COMMAND_GLARE_CHANGED. When inactive or paused, COMMAND_GLARE_CHANGED stays pending. */
void EffectRayUSA::Update(float dt) {
    ::Effect::RW3::EffectRayRW3::Update(dt);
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

EffectRayUSA::~EffectRayUSA() {}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
