/* EffectGlobalParam methods; original filename unknown. */
#include "Game/Effect/EffectGlobalParam.h"
#include "Game/Effect/EffectFileData.h"

namespace Effect {
namespace System {

EffectGlobalParam::EffectGlobalParam(EffectElementDefinition *definition, EffectLaunchInfo *info,
                                     EffectManager *manager)
    : EffectElement(definition, info, manager), m_definitionFlags(0) {
    m_size -= sizeof(EffectElement);
    m_size += sizeof(EffectGlobalParam);
    if (!IsActive()) {
        return;
    }
    const EffectGlobalParamDefinition *data =
        static_cast<const EffectGlobalParamDefinition *>(definition);
    m_paramData = data->paramData;
    m_duration = data->duration;
    m_definitionFlags = data->flags;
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
