/* The player that plays a light motion on the scene's lights and on the lighting entries: USA
 * (GUPE8P) 0x8004883C-0x80048E90, Japan (GUPJ8P) and PAL (GUPP8P) 0x80048864-0x80048EB8. File name
 * inferred from the class; the file stands between CLIGHT.cpp and main.cpp. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/LightMotionPlayer.h"
#include "Game/KeyFrameMotion.h"

void KeyFrameLight::SetFromEntry(const REGLIGHT_STRUCT *entry) {
    DirectionalLightRecord *directional = static_cast<DirectionalLightRecord *>(m_record);

    directional->color = entry->directional;
    directional->angle[0] = entry->angle[0] * 32768 / 180.0f;
    directional->angle[1] = entry->angle[1] * 32768 / 180.0f;
}

void KeyFrameLight::SetFromLight(const RP_LightInfo *info) {
    m_record->color = info->color;

    switch (m_type) {
    case TYPE_DIRECTIONAL: {
        DirectionalLightRecord *directional = static_cast<DirectionalLightRecord *>(m_record);
        directional->angle[0] = 32768.0f * info->angleX / 180.0f;
        directional->angle[1] = 32768.0f * info->angleY / 180.0f;
        break;
    }
    case TYPE_POINT:
        memcpy(&static_cast<PointLightRecord *>(m_record)->position, &info->position,
               sizeof(RwV3d));
        break;
    }
}

LightMotionPlayer::LightMotionPlayer(const KeyFrameMotion *motion, int kind, s8 index,
                                     const KeyFrameLight *light)
    : m_kind(kind), m_motion(motion), m_frame(0.0f), field_0x1C(NULL), m_index(index) {
    s32 types[3] = {KeyFrameLight::TYPE_DIRECTIONAL, KeyFrameLight::TYPE_DIRECTIONAL,
                    KeyFrameLight::TYPE_POINT};

    if (m_motion == NULL) {
        //! @bug The original returns without setting m_light, which the destructor then tests and
        //! deletes.
        /* Matching workaround: at USA (GUPE8P) 0x80048AA0 the original branches to its epilogue
         * before m_light is stored, and the destructor loads it at 0x800489F4. Clear it outside
         * matching builds. Revisit if an earlier writer of m_light is found. */
#ifndef SHADOW_MATCHING
        m_light = NULL;
#endif
        return;
    }
    m_light = new KeyFrameLight(types[m_kind]);
    field_0xC = field_0x10 = field_0x14 = 0.0f;

    if (m_kind == KIND_ENTRY) {
        if (m_index < 0 || m_index >= CLIGHT::FILE_ENTRY_COUNT) {
            return;
        }
        /* Light 1 is the scene's directional light. */
        if (CLIGHT::Instance()->GetLight(1) == NULL) {
            return;
        }
        m_light->SetFromEntry(CLIGHT::Instance()->GetRegTable(m_index));
    } else {
        s8 lightTypes[3] = {LIGHT_TYPE_DIRECTIONAL, LIGHT_TYPE_DIRECTIONAL, LIGHT_TYPE_POINT};

        if (m_index < 0) {
            RP_LightInfo info;
            memset(&info, 0, sizeof(info));
            info.type = lightTypes[m_kind];
            if ((m_index = CLIGHT::Instance()->CreateSpecialLight(&info)) < 0) {
                return;
            }
        } else {
            if (CLIGHT::Instance()->GetLight(m_index) == NULL) {
                return;
            }
            RP_LightInfo *info = CLIGHT::Instance()->GetLightInfo(m_index);
            if (lightTypes[m_kind] != info->type) {
                return;
            }
            m_light->SetFromLight(info);
        }
        if (light != NULL) {
            *m_light = *light;
        }
    }
}

LightMotionPlayer::~LightMotionPlayer() {
    if (field_0x1C != NULL) {
        ::operator delete(field_0x1C);
        field_0x1C = NULL;
    }
    if (m_light != NULL) {
        delete m_light;
        m_light = NULL;
    }
}

s32 LightMotionPlayer::Update(f32 step) {
    KeyFrameLightRecord *record;
    s32 ended;

    ApplyLightMotion(m_light, m_motion, m_frame);
    ended = AdvanceMotionFrame(m_motion, &m_frame, &step);
    record = m_light->m_record;

    switch (m_kind) {
    case KIND_ENTRY: {
        DirectionalLightRecord *directional = static_cast<DirectionalLightRecord *>(record);
        CLIGHT::Instance()->SetRegTableColor(m_index, &directional->color);
        CLIGHT::Instance()->SetRegTableAngle(m_index, 180.0f * directional->angle[0] / 32768.0f,
                                             180.0f * directional->angle[1] / 32768.0f);
        break;
    }
    case KIND_DIRECTIONAL: {
        DirectionalLightRecord *directional = static_cast<DirectionalLightRecord *>(record);
        CLIGHT::Instance()->SetColor(m_index, &directional->color);
        CLIGHT::Instance()->SetAngle(m_index, 180.0f * directional->angle[0] / 32768.0f,
                                     180.0f * directional->angle[1] / 32768.0f);
        break;
    }
    case KIND_POINT: {
        PointLightRecord *point = static_cast<PointLightRecord *>(record);
        CLIGHT::Instance()->SetColor(m_index, &point->color);
        CLIGHT::Instance()->SetPosition(m_index, &point->position);
        break;
    }
    }
    return ended;
}
