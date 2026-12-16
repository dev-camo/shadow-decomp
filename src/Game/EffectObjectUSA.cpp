/* SonicteamUSA::System::Effect::EffectObjectUSA (class name from RTTI) and the constructor of the
 * material parameter record it holds. File name inferred from the class name. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/EffectObjectUSA.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectLaunchInfoUSA.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkEffectFileData.h"
#include "Game/fn_80038198.h"
#include "libc/uppercase.h"
#include "rw/rpworld.h"
#include <cstring>

Unk801A35ACParameters::Unk801A35ACParameters() : field_0x0(g_defaultColor) {
    field_0x10[2] = 1.0f;
    field_0x10[3] = 1.0f;
    field_0x10[4] = 1.0f;
    ResetAlphaFactors();
    field_0x24 = 0;
    field_0x28 = -1.0f;
}

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* With launch information from the USA resource loader, sets field_0x30 to 0 and clones m_clump
 * from the model that the resource file holds under the definition's name and ".dff"; without a
 * model the element is deactivated. Then, with a model, fills field_0x134 from the element colour
 * (channel bytes scaled to 0..1, field_0x24 = 4, field_0x28 = 0.0f) and applies it to m_clump.
 * Unchecked: definition->field_0x3C must be non-null when a resource file is present, and its name
 * plus ".dff" and the terminator must fit the 0x28-byte buffer (strcpy/strcat have no bound). */
EffectObjectUSA::EffectObjectUSA(::Effect::System::UnkEffectElementData4 *definition,
                                 ::Effect::System::EffectLaunchInfo *info,
                                 ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectObjectRW3(definition, info, manager), field_0x134() {
    m_size -= sizeof(::Effect::RW3::EffectObjectRW3);
    m_size += sizeof(EffectObjectUSA);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    EffectLaunchInfoUSA *infoUSA = dynamic_cast<EffectLaunchInfoUSA *>(info);
    if (infoUSA != 0) {
        if (infoUSA->field_0x8 != 0) {
            const char *modelName = definition->field_0x3C->field_0x0;
            char fileName[0x28];
            field_0x30 = 0;
            std::strcpy(fileName, modelName);
            std::strcat(fileName, ".dff");
            fn_803B1F68(fileName);
            m_clump = fn_80457090(static_cast<RpClump *>(infoUSA->field_0x8->UnkSlot5(fileName)));
        }
        if (m_clump == 0) {
            m_flags &= ~::Effect::System::ELEMENT_ACTIVE;
            return;
        }
    }
    if (m_clump != 0) {
        field_0x134.field_0x24 = 4;
        RwRGBA color;
        color.red = (m_color[0] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        color.green = (m_color[1] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        color.blue = (m_color[2] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        color.alpha = (m_alpha >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        float scale = 1.0f / 255.0f;
        field_0x134.SetColor(color.red * scale, color.green * scale, color.blue * scale);
        field_0x134.field_0x0.alpha = color.alpha * scale;
        field_0x134.field_0x28 = 0.0f;
        fn_80038198(m_clump, &field_0x134);
    }
}

/* After the base update, while the element is active and not paused (m_flags bit 2) and has a
 * model, copies the element colour into field_0x134 as the constructor does and sets field_0x28
 * to m_elapsed / 60.0f. */
void EffectObjectUSA::Update(float deltaTime) {
    ::Effect::RW3::EffectObjectRW3::Update(deltaTime);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) != 0 &&
        (m_flags & ::Effect::System::ELEMENT_FLAG_4) == 0 && m_clump != 0) {
        RwRGBA color;
        color.red = (m_color[0] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        color.green = (m_color[1] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        color.blue = (m_color[2] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        color.alpha = (m_alpha >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        float scale = 1.0f / 255.0f;
        field_0x134.SetColor(color.red * scale, color.green * scale, color.blue * scale);
        field_0x134.field_0x0.alpha = color.alpha * scale;
        field_0x134.field_0x28 = m_elapsed / 60.0f;
    }
}

EffectObjectUSA::~EffectObjectUSA() {}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
