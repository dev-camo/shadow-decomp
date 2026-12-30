/* EffectGlobalParam methods; original filename unknown. */
#include "Game/EffectGlobalParam.h"
#include "Game/EffectFileData.h"

namespace Effect {
namespace System {

EffectGlobalParam::EffectGlobalParam(EffectGlobalParamDefinition *definition,
                                     EffectLaunchInfo *info, EffectManager *manager)
    : EffectElement(definition, info, manager), m_definitionFlags(0) {
    m_size -= sizeof(EffectElement);
    m_size += sizeof(EffectGlobalParam);
    if (!IsActive()) {
        return;
    }
    m_paramData = definition->paramData;
    m_duration = definition->duration;
    m_definitionFlags = definition->flags;
}

EffectGlobalParam::~EffectGlobalParam() {}

void EffectGlobalParam::Update(float deltaTime) {
    if (!IsActive()) {
        return;
    }
    if (IsPaused()) {
        return;
    }
    if ((m_flags & ELEMENT_UPDATED) != 0) {
        m_elapsed += deltaTime;
    }
    if (m_elapsed > 0.0001f + m_duration) {
        Deactivate();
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
