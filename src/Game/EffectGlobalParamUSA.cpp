/* SonicteamUSA::System::Effect::EffectGlobalParamUSA (class name from RTTI). File name inferred from
 * the class name. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/EffectGlobalParamUSA.h"
#include "Game/EffectManagerUSA.h"
#include "Game/UnkEffectGlobalParamData.h"

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* For a type-4 parameter record, stores the record that the manager's fn_800288D8 returns as
 * m_initial4 and builds m_target4 from the parameter record. Requires field_0x108 to be non-null
 * when m_flags bit 0 is set after base construction and m_manager is an EffectManagerUSA. */
EffectGlobalParamUSA::EffectGlobalParamUSA(::Effect::System::UnkEffectElementData8 *definition,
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
        switch (field_0x108->type) {
        case 4: {
            m_initial4 = usaManager->fn_800288D8();
            const ::Effect::System::UnkEffectGlobalParamData4 *data =
                static_cast<const ::Effect::System::UnkEffectGlobalParamData4 *>(field_0x108);
            if ((m_definitionFlags & 0x10000) != 0) {
                m_target4.field_0x0 = 1;
            } else {
                m_target4.field_0x0 = 0;
            }
            if ((data->flags & 1) != 0) {
                m_target4.field_0x1 = 1;
            } else {
                m_target4.field_0x1 = 0;
            }
            m_target4.field_0x4 = data->field_0x8;
            m_target4.field_0x8.red = data->field_0xC.red;
            m_target4.field_0x8.blue = data->field_0xC.blue;
            m_target4.field_0x8.green = data->field_0xC.green;
            break;
        }
        }
    }
}

/* Passes m_target4 to fn_80028984 when m_manager is an EffectManagerUSA and the parameter record
 * is of type 4, whatever m_flags holds; field_0x108 must be non-null in the first case. */
EffectGlobalParamUSA::~EffectGlobalParamUSA() {
    EffectManagerUSA *manager = dynamic_cast<EffectManagerUSA *>(m_manager);
    if (manager != 0) {
        switch (field_0x108->type) {
        case 4:
            manager->fn_80028984(m_target4);
            break;
        }
    }
}

/* After the base update, when m_flags has ELEMENT_ACTIVE set and ELEMENT_FLAG_4 clear, m_manager is
 * an EffectManagerUSA and the parameter record is of type 4, passes a copy of m_target4 to
 * fn_80028984. While m_progress is below 0.9999 the copy is blended first: field_0x0 is set when
 * either record's is, and field_0x4 and each of the red, blue and green bytes that differs from
 * m_initial4's becomes target * m_progress + initial * (1 - m_progress). field_0x1 and alpha are
 * passed on unchanged. */
void EffectGlobalParamUSA::Update(float dt) {
    ::Effect::RW3::EffectGlobalParamRW3::Update(dt);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    if ((m_flags & ::Effect::System::ELEMENT_FLAG_4) != 0) {
        return;
    }
    EffectManagerUSA *manager = dynamic_cast<EffectManagerUSA *>(m_manager);
    if (manager == 0) {
        return;
    }
    switch (field_0x108->type) {
    case 4: {
        UnkRecord_8002893C result = m_target4;
        if (m_progress < 0.9999f) {
            if (result.field_0x0 || m_initial4.field_0x0) {
                result.field_0x0 = 1;
            } else {
                result.field_0x0 = 0;
            }
            if (result.field_0x4 != m_initial4.field_0x4) {
                /* The original converts the interpolated value to a signed 32-bit integer and keeps
                 * only its low 8 bits in this int field. The value must be finite with a truncated
                 * result that fits in s32 (native conversion without a range check). */
                result.field_0x4 = static_cast<unsigned char>(static_cast<s32>(
                    result.field_0x4 * m_progress + m_initial4.field_0x4 * (1.0f - m_progress)));
            }
            if (result.field_0x8.red != m_initial4.field_0x8.red) {
                result.field_0x8.red =
                    static_cast<int>(result.field_0x8.red * m_progress +
                                     m_initial4.field_0x8.red * (1.0f - m_progress));
            }
            if (result.field_0x8.blue != m_initial4.field_0x8.blue) {
                result.field_0x8.blue =
                    static_cast<int>(result.field_0x8.blue * m_progress +
                                     m_initial4.field_0x8.blue * (1.0f - m_progress));
            }
            if (result.field_0x8.green != m_initial4.field_0x8.green) {
                result.field_0x8.green =
                    static_cast<int>(result.field_0x8.green * m_progress +
                                     m_initial4.field_0x8.green * (1.0f - m_progress));
            }
        }
        manager->fn_80028984(result);
        break;
    }
    }
}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
