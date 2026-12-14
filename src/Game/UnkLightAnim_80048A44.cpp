/* The light animations that play a light motion on the render manager's lights and lighting
 * entries (USA (GUPE8P) 0x8004883C..0x80048E90; original file name unknown, named after the
 * animation's placeholder class). Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/UnkLightAnim_80048A44.h"
#include "Game/CameraModeUser.h"

void UnkLightMotionValue_80048D3C::SetFromEntry(const UnkLightEntry_80047F34 *entry) {
    UnkLightMotionAngles_80048D3C *values = static_cast<UnkLightMotionAngles_80048D3C *>(m_values);

    values->m_color = entry->directional;
    values->m_angle[0] = entry->angle[0] * 32768 / 180.0f;
    values->m_angle[1] = entry->angle[1] * 32768 / 180.0f;
}

void UnkLightMotionValue_80048D3C::SetFromLight(const UnkLightParams_80047848 *params) {
    m_values->m_color = params->color;

    switch (m_type) {
    case TYPE_ANGLES: {
        UnkLightMotionAngles_80048D3C *values =
            static_cast<UnkLightMotionAngles_80048D3C *>(m_values);
        values->m_angle[0] = 32768.0f * params->angleX / 180.0f;
        values->m_angle[1] = 32768.0f * params->angleY / 180.0f;
        break;
    }
    case TYPE_POSITION:
        memcpy(&static_cast<UnkLightMotionPosition_80048D3C *>(m_values)->m_position,
               &params->position, sizeof(RwV3d));
        break;
    }
}

/* NonMatching: where the constructor indexes the manager with m_index, the original reads
 * m_index before it calls Instance() and keeps it in a saved register across the call: the load
 * at USA (GUPE8P) 0x80048C1C for m_entries, the load of the m_index < 0 test at 0x80048C44 for
 * m_lights, and the load at 0x80048CC0 for field_0x394. This source calls Instance() first and
 * then reads m_index. Inline accessors of the manager that take the index as an argument would
 * give the original's order, but the game has no out-of-line copy of any such accessor, so the
 * source indexes the members directly. */
UnkLightAnim_80048A44::UnkLightAnim_80048A44(const UnkCameraMotion_80012510 *motion, Kind kind,
                                             s8 index, const UnkLightMotionValue_80048D3C *values)
    : m_kind(kind), m_motion(motion), m_time(0.0f), field_0x1C(NULL), m_index(index) {
    s32 valueTypes[3] = {UnkLightMotionValue_80048D3C::TYPE_ANGLES,
                         UnkLightMotionValue_80048D3C::TYPE_ANGLES,
                         UnkLightMotionValue_80048D3C::TYPE_POSITION};

    if (m_motion == NULL) {
        //! @bug The original returns without setting m_value, which the destructor then tests and
        //! deletes.
        /* Matching workaround: at USA (GUPE8P) 0x80048AA0 the original branches to its epilogue
         * before m_value is stored, and the destructor loads it at 0x800489F4. Clear it outside
         * matching builds. Revisit if an earlier writer of m_value is found. */
#ifndef SHADOW_MATCHING
        m_value = NULL;
#endif
        return;
    }
    m_value = new UnkLightMotionValue_80048D3C(valueTypes[m_kind]);
    field_0xC = field_0x10 = field_0x14 = 0.0f;

    if (m_kind == KIND_ENTRY) {
        if (m_index < 0 || m_index >= UnkRenderManager_800289B0::FILE_ENTRY_COUNT) {
            return;
        }
        /* Light 1 is the scene's directional light. */
        if (UnkRenderManagerSingleton_800289B0::Instance()->m_lights[1] == NULL) {
            return;
        }
        m_value->SetFromEntry(&UnkRenderManagerSingleton_800289B0::Instance()->m_entries[m_index]);
    } else {
        s8 lightTypes[3] = {UNK_LIGHT_DIRECTIONAL, UNK_LIGHT_DIRECTIONAL, UNK_LIGHT_POINT};

        if (m_index < 0) {
            UnkLightParams_80047848 params;
            memset(&params, 0, sizeof(params));
            params.type = lightTypes[m_kind];
            if ((m_index = UnkRenderManagerSingleton_800289B0::Instance()->AddLight(&params)) < 0) {
                return;
            }
        } else {
            if (UnkRenderManagerSingleton_800289B0::Instance()->m_lights[m_index] == NULL) {
                return;
            }
            UnkLightParams_80047848 *params =
                &UnkRenderManagerSingleton_800289B0::Instance()->field_0x394[m_index];
            if (lightTypes[m_kind] != params->type) {
                return;
            }
            m_value->SetFromLight(params);
        }
        if (values != NULL) {
            *m_value = *values;
        }
    }
}

UnkLightAnim_80048A44::~UnkLightAnim_80048A44() {
    if (field_0x1C != NULL) {
        ::operator delete(field_0x1C);
        field_0x1C = NULL;
    }
    if (m_value != NULL) {
        delete m_value;
        m_value = NULL;
    }
}

s32 UnkLightAnim_80048A44::Update(f32 step) {
    UnkLightMotionValues_80048D3C *values;
    s32 ended;

    fn_80010EE0(m_value, m_motion, m_time);
    ended = fn_80011B7C(m_motion, &m_time, &step);
    values = m_value->m_values;

    switch (m_kind) {
    case KIND_ENTRY: {
        UnkLightMotionAngles_80048D3C *angles =
            static_cast<UnkLightMotionAngles_80048D3C *>(values);
        UnkRenderManagerSingleton_800289B0::Instance()->SetEntryDirectional(m_index,
                                                                            &angles->m_color);
        UnkRenderManagerSingleton_800289B0::Instance()->SetEntryAngles(
            m_index, 180.0f * angles->m_angle[0] / 32768.0f,
            180.0f * angles->m_angle[1] / 32768.0f);
        break;
    }
    case KIND_DIRECTIONAL: {
        UnkLightMotionAngles_80048D3C *angles =
            static_cast<UnkLightMotionAngles_80048D3C *>(values);
        UnkRenderManagerSingleton_800289B0::Instance()->SetLightColor(m_index, &angles->m_color);
        UnkRenderManagerSingleton_800289B0::Instance()->SetLightAngles(
            m_index, 180.0f * angles->m_angle[0] / 32768.0f,
            180.0f * angles->m_angle[1] / 32768.0f);
        break;
    }
    case KIND_POINT: {
        UnkLightMotionPosition_80048D3C *point =
            static_cast<UnkLightMotionPosition_80048D3C *>(values);
        UnkRenderManagerSingleton_800289B0::Instance()->SetLightColor(m_index, &point->m_color);
        UnkRenderManagerSingleton_800289B0::Instance()->SetLightPosition(m_index,
                                                                         &point->m_position);
        break;
    }
    }
    return ended;
}
