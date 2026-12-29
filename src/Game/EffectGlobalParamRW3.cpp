/* EffectGlobalParamRW3 methods; original filename unknown. */
#include "Game/EffectGlobalParamRW3.h"
#include "Game/EffectManagerRW3.h"
#include "Game/EffectGlobalParamData.h"
#include "Game/EffectFileData.h"

namespace Effect {
namespace RW3 {

EffectGlobalParamRW3::EffectGlobalParamRW3(System::EffectGlobalParamDefinition *definition,
                                           System::EffectLaunchInfo *info,
                                           System::EffectManager *manager)
    : System::EffectGlobalParam(definition, info, manager) {
    m_size -= sizeof(System::EffectGlobalParam);
    m_size += sizeof(EffectGlobalParamRW3);
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    EffectManagerRW3 *rwManager = dynamic_cast<EffectManagerRW3 *>(m_manager);
    if (rwManager != 0) {
        switch (m_paramData->type) {
        case System::EFFECT_GLOBAL_PARAM_GLARE: {
            m_initialGlare = rwManager->GetGlareParam();
            const System::EffectGlareParamData *data =
                static_cast<const System::EffectGlareParamData *>(m_paramData);
            if ((m_definitionFlags & System::EFFECT_DEF_ENABLE_PARAM) != 0) {
                m_targetGlare.m_enable = true;
            } else {
                m_targetGlare.m_enable = false;
            }
            if ((data->flags & System::EffectGlareParamData::FLAG_ENABLE_2) != 0) {
                m_targetGlare.m_enable2 = true;
            } else {
                m_targetGlare.m_enable2 = false;
            }
            if ((data->flags & System::EffectGlareParamData::FLAG_ENABLE_4) != 0) {
                m_targetGlare.m_enable4 = true;
            } else {
                m_targetGlare.m_enable4 = false;
            }
            if ((data->flags & System::EffectGlareParamData::FLAG_WRITE_BACK_TO_BASE) != 0) {
                m_targetGlare.m_writeBackToBase = true;
            } else {
                m_targetGlare.m_writeBackToBase = false;
            }
            if ((data->flags & System::EffectGlareParamData::FLAG_GET_RASTER_FROM_BASE) != 0) {
                m_targetGlare.m_getRasterFromBase = true;
            } else {
                m_targetGlare.m_getRasterFromBase = false;
            }
            m_targetGlare.m_alpha2 = data->alpha2;
            m_targetGlare.m_alpha4 = data->alpha4;
            m_targetGlare.m_shift2 = data->shift2;
            m_targetGlare.m_shift4 = data->shift4;
            m_targetGlare.m_xRepeat2 = data->xRepeat2;
            m_targetGlare.m_yRepeat2 = data->yRepeat2;
            m_targetGlare.m_xRepeat4 = data->xRepeat4;
            m_targetGlare.m_yRepeat4 = data->yRepeat4;
            break;
        }
        case System::EFFECT_GLOBAL_PARAM_BLUR: {
            m_initialBlur = rwManager->GetBlurParam();
            const System::EffectBlurParamData *data =
                static_cast<const System::EffectBlurParamData *>(m_paramData);
            if ((m_definitionFlags & System::EFFECT_DEF_ENABLE_PARAM) != 0) {
                m_targetBlur.m_enable = true;
            } else {
                m_targetBlur.m_enable = false;
            }
            m_targetBlur.m_alpha = data->alpha;
            m_targetBlur.m_scale = data->scale;
            m_targetBlur.field_0x8[0] = data->field_0x10;
            m_targetBlur.field_0x8[1] = data->field_0x14;
            break;
        }
        case System::EFFECT_GLOBAL_PARAM_SCREEN_COLOR: {
            m_initialScreenColor = rwManager->GetScreenColorParam();
            const System::EffectScreenColorParamData *data =
                static_cast<const System::EffectScreenColorParamData *>(m_paramData);
            if ((m_definitionFlags & System::EFFECT_DEF_ENABLE_PARAM) != 0) {
                m_targetScreenColor.m_enable = true;
            } else {
                m_targetScreenColor.m_enable = false;
            }
            if ((data->flags & System::EffectScreenColorParamData::FLAG_INVERSE) != 0) {
                m_targetScreenColor.m_inverse = true;
            } else {
                m_targetScreenColor.m_inverse = false;
            }
            if ((data->flags & 0x20) != 0) {
                m_targetScreenColor.field_0x2 = true;
            } else {
                m_targetScreenColor.field_0x2 = false;
            }
            m_targetScreenColor.m_vertexColor.red = data->vertexColor.red;
            m_targetScreenColor.m_vertexColor.green = data->vertexColor.green;
            m_targetScreenColor.m_vertexColor.blue = data->vertexColor.blue;
            m_targetScreenColor.m_vertexColor.alpha = data->vertexColor.alpha;
            m_targetScreenColor.m_bgColor.red = data->bgColor.red;
            m_targetScreenColor.m_bgColor.green = data->bgColor.green;
            m_targetScreenColor.m_bgColor.blue = data->bgColor.blue;
            m_targetScreenColor.m_bgColor.alpha = data->bgColor.alpha;
            break;
        }
        case System::EFFECT_GLOBAL_PARAM_FULL_SCREEN_SHIMMER: {
            m_initialShimmer = rwManager->GetFullScreenShimmerParam();
            const System::EffectFullScreenShimmerParamData *data =
                static_cast<const System::EffectFullScreenShimmerParamData *>(m_paramData);
            if ((m_definitionFlags & System::EFFECT_DEF_ENABLE_PARAM) != 0) {
                m_targetShimmer.m_enable = true;
            } else {
                m_targetShimmer.m_enable = false;
            }
            m_targetShimmer.m_width.m_divisions = data->widthDivisions;
            m_targetShimmer.m_width.m_amplitude = data->widthAmplitude;
            m_targetShimmer.m_width.m_cycle = data->widthCycle;
            m_targetShimmer.m_width.m_waveLength = data->widthWaveLength;
            m_targetShimmer.m_width.m_rangeMin = data->widthRangeMin;
            m_targetShimmer.m_width.m_rangeMax = data->widthRangeMax;
            m_targetShimmer.m_height.m_divisions = data->heightDivisions;
            m_targetShimmer.m_height.m_amplitude = data->heightAmplitude;
            m_targetShimmer.m_height.m_cycle = data->heightCycle;
            m_targetShimmer.m_height.m_waveLength = data->heightWaveLength;
            m_targetShimmer.m_height.m_rangeMin = data->heightRangeMin;
            m_targetShimmer.m_height.m_rangeMax = data->heightRangeMax;
            break;
        }
        }
    }
}

EffectGlobalParamRW3::~EffectGlobalParamRW3() {
    EffectManagerRW3 *manager = dynamic_cast<EffectManagerRW3 *>(m_manager);
    if (manager != 0) {
        switch (m_paramData->type) {
        case System::EFFECT_GLOBAL_PARAM_GLARE:
            manager->SetGlareParam(m_targetGlare);
            break;
        case System::EFFECT_GLOBAL_PARAM_BLUR:
            manager->SetBlurParam(m_targetBlur);
            break;
        case System::EFFECT_GLOBAL_PARAM_SCREEN_COLOR:
            manager->SetScreenColorParam(m_targetScreenColor);
            break;
        case System::EFFECT_GLOBAL_PARAM_FULL_SCREEN_SHIMMER:
            manager->SetFullScreenShimmerParam(m_targetShimmer);
            break;
        }
    }
}

void EffectGlobalParamRW3::Update(float deltaTime) {
    System::EffectGlobalParam::Update(deltaTime);
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    if ((m_flags & System::ELEMENT_PAUSED) != 0) {
        return;
    }
    EffectManagerRW3 *manager = dynamic_cast<EffectManagerRW3 *>(m_manager);
    if (manager == 0) {
        return;
    }
    switch (m_paramData->type) {
    case System::EFFECT_GLOBAL_PARAM_GLARE: {
        GlareParam result = m_targetGlare;
        if (m_progress < 0.9999f) {
            if (result.m_enable || m_initialGlare.m_enable) {
                result.m_enable = true;
            } else {
                result.m_enable = false;
            }
            if (result.m_enable2 || m_initialGlare.m_enable2) {
                result.m_enable2 = true;
            } else {
                result.m_enable2 = false;
            }
            if (result.m_enable4 || m_initialGlare.m_enable4) {
                result.m_enable4 = true;
            } else {
                result.m_enable4 = false;
            }
            if (result.m_alpha2 != m_initialGlare.m_alpha2) {
                result.m_alpha2 = static_cast<int>(result.m_alpha2 * m_progress +
                                                   m_initialGlare.m_alpha2 * (1.0f - m_progress));
            }
            if (result.m_alpha4 != m_initialGlare.m_alpha4) {
                result.m_alpha4 = static_cast<int>(result.m_alpha4 * m_progress +
                                                   m_initialGlare.m_alpha4 * (1.0f - m_progress));
            }
            result.m_shift2 =
                result.m_shift2 * m_progress + m_initialGlare.m_shift2 * (1.0f - m_progress);
            result.m_shift4 =
                result.m_shift4 * m_progress + m_initialGlare.m_shift4 * (1.0f - m_progress);
            if (result.m_xRepeat2 != m_initialGlare.m_xRepeat2) {
                result.m_xRepeat2 =
                    static_cast<int>(result.m_xRepeat2 * m_progress +
                                     m_initialGlare.m_xRepeat2 * (1.0f - m_progress));
            }
            if (result.m_yRepeat2 != m_initialGlare.m_yRepeat2) {
                result.m_yRepeat2 =
                    static_cast<int>(result.m_yRepeat2 * m_progress +
                                     m_initialGlare.m_yRepeat2 * (1.0f - m_progress));
            }
            if (result.m_xRepeat4 != m_initialGlare.m_xRepeat4) {
                result.m_xRepeat4 =
                    static_cast<int>(result.m_xRepeat4 * m_progress +
                                     m_initialGlare.m_xRepeat4 * (1.0f - m_progress));
            }
            if (result.m_yRepeat4 != m_initialGlare.m_yRepeat4) {
                result.m_yRepeat4 =
                    static_cast<int>(result.m_yRepeat4 * m_progress +
                                     m_initialGlare.m_yRepeat4 * (1.0f - m_progress));
            }
        }
        manager->SetGlareParam(result);
        break;
    }
    case System::EFFECT_GLOBAL_PARAM_BLUR: {
        BlurParam result = m_targetBlur;
        if (m_progress < 0.9999f) {
            if (result.m_enable || m_initialBlur.m_enable) {
                result.m_enable = true;
            } else {
                result.m_enable = false;
            }
            if (result.m_alpha != m_initialBlur.m_alpha) {
                result.m_alpha = static_cast<int>(result.m_alpha * m_progress +
                                                  m_initialBlur.m_alpha * (1.0f - m_progress));
            }
            result.m_scale =
                result.m_scale * m_progress + m_initialBlur.m_scale * (1.0f - m_progress);
            result.field_0x8[0] =
                result.field_0x8[0] * m_progress + m_initialBlur.field_0x8[0] * (1.0f - m_progress);
            result.field_0x8[1] =
                result.field_0x8[1] * m_progress + m_initialBlur.field_0x8[1] * (1.0f - m_progress);
        }
        manager->SetBlurParam(result);
        break;
    }
    case System::EFFECT_GLOBAL_PARAM_SCREEN_COLOR: {
        ScreenColorParam result = m_targetScreenColor;
        if (m_progress < 0.9999f) {
            if (result.m_enable || m_initialScreenColor.m_enable) {
                result.m_enable = true;
            } else {
                result.m_enable = false;
            }
            if (result.m_vertexColor.red != m_initialScreenColor.m_vertexColor.red) {
                result.m_vertexColor.red =
                    static_cast<int>(result.m_vertexColor.red * m_progress +
                                     m_initialScreenColor.m_vertexColor.red * (1.0f - m_progress));
            }
            if (result.m_vertexColor.green != m_initialScreenColor.m_vertexColor.green) {
                result.m_vertexColor.green = static_cast<int>(
                    result.m_vertexColor.green * m_progress +
                    m_initialScreenColor.m_vertexColor.green * (1.0f - m_progress));
            }
            if (result.m_vertexColor.blue != m_initialScreenColor.m_vertexColor.blue) {
                result.m_vertexColor.blue =
                    static_cast<int>(result.m_vertexColor.blue * m_progress +
                                     m_initialScreenColor.m_vertexColor.blue * (1.0f - m_progress));
            }
            if (result.m_vertexColor.alpha != m_initialScreenColor.m_vertexColor.alpha) {
                result.m_vertexColor.alpha = static_cast<int>(
                    result.m_vertexColor.alpha * m_progress +
                    m_initialScreenColor.m_vertexColor.alpha * (1.0f - m_progress));
            }
            if (result.m_bgColor.red != m_initialScreenColor.m_bgColor.red) {
                result.m_bgColor.red =
                    static_cast<int>(result.m_bgColor.red * m_progress +
                                     m_initialScreenColor.m_bgColor.red * (1.0f - m_progress));
            }
            if (result.m_bgColor.green != m_initialScreenColor.m_bgColor.green) {
                result.m_bgColor.green =
                    static_cast<int>(result.m_bgColor.green * m_progress +
                                     m_initialScreenColor.m_bgColor.green * (1.0f - m_progress));
            }
            if (result.m_bgColor.blue != m_initialScreenColor.m_bgColor.blue) {
                result.m_bgColor.blue =
                    static_cast<int>(result.m_bgColor.blue * m_progress +
                                     m_initialScreenColor.m_bgColor.blue * (1.0f - m_progress));
            }
            if (result.m_bgColor.alpha != m_initialScreenColor.m_bgColor.alpha) {
                result.m_bgColor.alpha =
                    static_cast<int>(result.m_bgColor.alpha * m_progress +
                                     m_initialScreenColor.m_bgColor.alpha * (1.0f - m_progress));
            }
        }
        manager->SetScreenColorParam(result);
        break;
    }
    case System::EFFECT_GLOBAL_PARAM_FULL_SCREEN_SHIMMER: {
        FullScreenShimmerParam result = m_targetShimmer;
        if (m_progress < 0.9999f) {
            if (result.m_enable || m_initialShimmer.m_enable) {
                result.m_enable = true;
            } else {
                result.m_enable = false;
            }
            result.m_width.m_amplitude = result.m_width.m_amplitude * m_progress +
                                         m_initialShimmer.m_width.m_amplitude * (1.0f - m_progress);
            result.m_width.m_cycle = result.m_width.m_cycle * m_progress +
                                     m_initialShimmer.m_width.m_cycle * (1.0f - m_progress);
            result.m_width.m_waveLength =
                result.m_width.m_waveLength * m_progress +
                m_initialShimmer.m_width.m_waveLength * (1.0f - m_progress);
            result.m_width.m_rangeMin = result.m_width.m_rangeMin * m_progress +
                                        m_initialShimmer.m_width.m_rangeMin * (1.0f - m_progress);
            result.m_width.m_rangeMax = result.m_width.m_rangeMax * m_progress +
                                        m_initialShimmer.m_width.m_rangeMax * (1.0f - m_progress);
            result.m_height.m_amplitude =
                result.m_height.m_amplitude * m_progress +
                m_initialShimmer.m_height.m_amplitude * (1.0f - m_progress);
            result.m_height.m_cycle = result.m_height.m_cycle * m_progress +
                                      m_initialShimmer.m_height.m_cycle * (1.0f - m_progress);
            result.m_height.m_waveLength =
                result.m_height.m_waveLength * m_progress +
                m_initialShimmer.m_height.m_waveLength * (1.0f - m_progress);
            result.m_height.m_rangeMin = result.m_height.m_rangeMin * m_progress +
                                         m_initialShimmer.m_height.m_rangeMin * (1.0f - m_progress);
            result.m_height.m_rangeMax = result.m_height.m_rangeMax * m_progress +
                                         m_initialShimmer.m_height.m_rangeMax * (1.0f - m_progress);
        }
        manager->SetFullScreenShimmerParam(result);
        break;
    }
    }
}

} // namespace RW3
} // namespace Effect
