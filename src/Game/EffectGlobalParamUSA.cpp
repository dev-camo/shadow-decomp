/* SonicteamUSA::System::Effect::EffectGlobalParamUSA (class name from RTTI). File name inferred
 * from the class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/EffectGlobalParamUSA.h"
#include "Game/EffectManagerUSA.h"
#include "Game/EffectGlobalParamData.h"
#include "Game/EffectFileData.h"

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
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    EffectManagerUSA *usaManager = dynamic_cast<EffectManagerUSA *>(m_manager);
    if (usaManager != 0) {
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
    if (manager != 0) {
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
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    if ((m_flags & ::Effect::System::ELEMENT_PAUSED) != 0) {
        return;
    }
    EffectManagerUSA *manager = dynamic_cast<EffectManagerUSA *>(m_manager);
    if (manager == 0) {
        return;
    }
    switch (m_paramData->type) {
    case ::Effect::System::EFFECT_GLOBAL_PARAM_VOLUME_SHADOW: {
        VolumeShadowParam result = m_targetVolumeShadow;
        if (m_progress < 0.9999f) {
            if (result.m_enable || m_initialVolumeShadow.m_enable) {
                result.m_enable = true;
            } else {
                result.m_enable = false;
            }
            if (result.m_overlapMax != m_initialVolumeShadow.m_overlapMax) {
                /* The original converts the interpolated value to a signed 32-bit integer and keeps
                 * only its low 8 bits in this int field. The value must be finite with a truncated
                 * result that fits in s32 (native conversion without a range check). */
                result.m_overlapMax = static_cast<unsigned char>(
                    static_cast<s32>(result.m_overlapMax * m_progress +
                                     m_initialVolumeShadow.m_overlapMax * (1.0f - m_progress)));
            }
            if (result.m_color.red != m_initialVolumeShadow.m_color.red) {
                result.m_color.red =
                    static_cast<int>(result.m_color.red * m_progress +
                                     m_initialVolumeShadow.m_color.red * (1.0f - m_progress));
            }
            if (result.m_color.blue != m_initialVolumeShadow.m_color.blue) {
                result.m_color.blue =
                    static_cast<int>(result.m_color.blue * m_progress +
                                     m_initialVolumeShadow.m_color.blue * (1.0f - m_progress));
            }
            if (result.m_color.green != m_initialVolumeShadow.m_color.green) {
                result.m_color.green =
                    static_cast<int>(result.m_color.green * m_progress +
                                     m_initialVolumeShadow.m_color.green * (1.0f - m_progress));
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
