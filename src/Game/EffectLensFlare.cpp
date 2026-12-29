/* EffectLensFlare methods; original filename unknown. */
#include "Game/EffectLensFlare.h"
#include "Game/EffectFileData.h"

namespace Effect {
namespace System {

EffectLensFlare::EffectLensFlare(EffectLensFlareDefinition *definition, EffectLaunchInfo *info,
                                 EffectManager *manager)
    : EffectElement(definition, info, manager), m_definitionFlags(0) {
    m_size -= sizeof(EffectElement);
    m_size += sizeof(EffectLensFlare);
    if ((m_flags & ELEMENT_ACTIVE) == 0) {
        return;
    }
    m_definitionFlags = definition->flags;
    m_duration = definition->duration;
}

EffectLensFlare::~EffectLensFlare() {}

void EffectLensFlare::Update(float deltaTime) {
    if ((m_flags & ELEMENT_ACTIVE) == 0) {
        return;
    }
    if ((m_flags & ELEMENT_PAUSED) != 0) {
        return;
    }
    if ((m_flags & ELEMENT_UPDATED) != 0) {
        m_elapsed += deltaTime;
    }
    if (m_elapsed > 0.0001f + m_duration) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    if (m_duration > 0.0001f) {
        m_progress = m_elapsed / m_duration;
    } else {
        m_progress = 1.0f;
    }
    if (m_progress > 1.0f) {
        m_progress = 1.0f;
    }
}

} // namespace System
} // namespace Effect
