/* SonicteamUSA::System::Effect::EffectGlobalParamUSA (class name from RTTI). File name inferred
 * from the class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Effect/EffectGlobalParamUSA.h"
#include "Game/Effect/EffectManagerUSA.h"
#include "Game/Effect/EffectGlobalParamData.h"
#include "Game/Effect/EffectFileData.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* For an EFFECT_GLOBAL_PARAM_VOLUME_SHADOW record, stores the record that the manager's
 * GetVolumeShadowParam returns as m_initialVolumeShadow and builds m_targetVolumeShadow from the
 * parameter record. Requires m_paramData to be non-null when ELEMENT_ACTIVE is set after base
 * construction and m_manager is an EffectManagerUSA. */
EffectGlobalParamUSA::EffectGlobalParamUSA(::Effect::System::EffectElementDefinition *definition,
                                           ::Effect::System::EffectLaunchInfo *info,
                                           ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectGlobalParamRW3(definition, info, manager) {
    m_size -= sizeof(::Effect::RW3::EffectGlobalParamRW3);
    m_size += sizeof(EffectGlobalParamUSA);
    if (!IsActive()) {
        return;
    }
    EffectManagerUSA *usaManager = dynamic_cast<EffectManagerUSA *>(m_manager);
    if (usaManager) {
        switch (m_paramData->type) {
        case ::Effect::System::EFFECT_GLOBAL_PARAM_VOLUME_SHADOW: {
            m_initialVolumeShadow = usaManager->GetVolumeShadowParam();
            const ::Effect::System::EffectVolumeShadowParamData *data =
                static_cast<const ::Effect::System::EffectVolumeShadowParamData *>(m_paramData);
            if ((m_definitionFlags & ::Effect::System::EFFECT_DEF_ENABLE_PARAM) != 0) {
                m_targetVolumeShadow.m_enable = true;
            } else {
                m_targetVolumeShadow.m_enable = false;
            }
            if ((data->flags & 1) != 0) {
                m_targetVolumeShadow.m_add = true;
            } else {
                m_targetVolumeShadow.m_add = false;
            }
            m_targetVolumeShadow.m_overlapMax = data->overlapMax;
            m_targetVolumeShadow.m_color.red = data->color.red;
            m_targetVolumeShadow.m_color.blue = data->color.blue;
            m_targetVolumeShadow.m_color.green = data->color.green;
            break;
        }
        }
    }
}

/* Passes m_targetVolumeShadow to SetVolumeShadowParam when m_manager is an EffectManagerUSA and the
 * parameter record is EFFECT_GLOBAL_PARAM_VOLUME_SHADOW, whatever m_flags holds; m_paramData must
 * be non-null in the first case. */
EffectGlobalParamUSA::~EffectGlobalParamUSA() {
    EffectManagerUSA *manager = dynamic_cast<EffectManagerUSA *>(m_manager);
    if (manager) {
        switch (m_paramData->type) {
        case ::Effect::System::EFFECT_GLOBAL_PARAM_VOLUME_SHADOW:
            manager->SetVolumeShadowParam(m_targetVolumeShadow);
            break;
        }
    }
}

/* After the base update, when the effect is active and not paused, m_manager is an EffectManagerUSA
 * and the parameter record is EFFECT_GLOBAL_PARAM_VOLUME_SHADOW, passes a copy of
 * m_targetVolumeShadow to SetVolumeShadowParam. While m_progress is below 0.9999 the copy is
 * blended first: m_enable is set when either record's is, and m_overlapMax and each of the red,
 * blue and green bytes that differs from m_initialVolumeShadow's becomes target * m_progress +
 * initial * (1 - m_progress). m_add and alpha are passed on unchanged. */
void EffectGlobalParamUSA::Update(float dt) {
    ::Effect::RW3::EffectGlobalParamRW3::Update(dt);
    if (!IsActive()) {
        return;
    }
    if (IsPaused()) {
        return;
    }
    EffectManagerUSA *manager = dynamic_cast<EffectManagerUSA *>(m_manager);
    if (!manager) {
        return;
    }
    switch (m_paramData->type) {
    case ::Effect::System::EFFECT_GLOBAL_PARAM_VOLUME_SHADOW: {
        VolumeShadowParam result = m_targetVolumeShadow;
        const VolumeShadowParam &initial = m_initialVolumeShadow;
        if (m_progress < 0.9999f) {
            if (result.m_enable || initial.m_enable) {
                result.m_enable = true;
            } else {
                result.m_enable = false;
            }
            if (result.m_overlapMax != initial.m_overlapMax) {
                /* The original keeps only the low 8 bits of the interpolated count. Both counts
                 * have to lie between 0 and 255: the conversion is undefined for other values. */
                result.m_overlapMax = static_cast<unsigned char>(
                    result.m_overlapMax * m_progress + initial.m_overlapMax * (1.0f - m_progress));
            }
            if (result.m_color.red != initial.m_color.red) {
                result.m_color.red =
                    result.m_color.red * m_progress + initial.m_color.red * (1.0f - m_progress);
            }
            if (result.m_color.blue != initial.m_color.blue) {
                result.m_color.blue =
                    result.m_color.blue * m_progress + initial.m_color.blue * (1.0f - m_progress);
            }
            if (result.m_color.green != initial.m_color.green) {
                result.m_color.green =
                    result.m_color.green * m_progress + initial.m_color.green * (1.0f - m_progress);
            }
        }
        manager->SetVolumeShadowParam(result);
        break;
    }
    }
}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
