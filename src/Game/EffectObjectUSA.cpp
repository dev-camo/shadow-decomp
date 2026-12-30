/* SonicteamUSA::System::Effect::EffectObjectUSA (class name from RTTI). File name inferred
 * from the class name. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/EffectObjectUSA.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectLaunchInfoUSA.h"
#include "Game/ResourceOneFile.h"
#include "Game/EffectFileData.h"
#include "Game/ClumpUtility.h"
#include "libc/uppercase.h"
#include "rw/rpworld.h"
#include <cstring>

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* With launch information from the USA resource loader, sets m_renderGroup to RENDER_GROUP_OPAQ
 * and clones m_clump from the model that the resource file holds under the definition's name and
 * ".dff"; without a model the element is deactivated. Then, with a model, fills m_materialParam
 * from the element colour (channel bytes scaled to 0..1, lightNum = 4, uvAnimTime = 0.0f) and
 * applies it to m_clump. Unchecked: definition->model must be non-null when a resource file is
 * present, and its name plus ".dff" and the terminator must fit the 0x28-byte buffer
 * (strcpy/strcat have no bound). */
EffectObjectUSA::EffectObjectUSA(::Effect::System::EffectElementDefinition *definition,
                                 ::Effect::System::EffectLaunchInfo *info,
                                 ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectObjectRW3(definition, info, manager), m_materialParam() {
    m_size -= sizeof(::Effect::RW3::EffectObjectRW3);
    m_size += sizeof(EffectObjectUSA);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    const ::Effect::System::EffectObjectDefinition *data =
        static_cast<const ::Effect::System::EffectObjectDefinition *>(definition);
    EffectLaunchInfoUSA *infoUSA = dynamic_cast<EffectLaunchInfoUSA *>(info);
    if (infoUSA != 0) {
        if (infoUSA->m_resource != 0) {
            const char *modelName = data->model->name;
            char fileName[0x28];
            m_renderGroup = ::Effect::System::RENDER_GROUP_OPAQ;
            std::strcpy(fileName, modelName);
            std::strcat(fileName, ".dff");
            fn_803B1F68(fileName);
            m_clump = RpClumpClone(static_cast<RpClump *>(infoUSA->m_resource->GetData(fileName)));
        }
        if (m_clump == 0) {
            m_flags &= ~::Effect::System::ELEMENT_ACTIVE;
            return;
        }
    }
    if (m_clump != 0) {
        m_materialParam.lightNum = 4;
        RwRGBA color;
        color.red = (m_color[0] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        color.green = (m_color[1] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        color.blue = (m_color[2] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        color.alpha = (m_alpha >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        float scale = 1.0f / 255.0f;
        m_materialParam.SetColor(color.red * scale, color.green * scale, color.blue * scale);
        m_materialParam.SetAlpha(color.alpha * scale);
        m_materialParam.uvAnimTime = 0.0f;
        SetClumpMaterialParam(m_clump, &m_materialParam);
    }
}

/* After the base update, while the element is active and not paused and has a model, copies the
 * element colour into m_materialParam as the constructor does. Its uvAnimTime becomes m_elapsed /
 * 60.0f. */
void EffectObjectUSA::Update(float deltaTime) {
    ::Effect::RW3::EffectObjectRW3::Update(deltaTime);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) != 0 &&
        (m_flags & ::Effect::System::ELEMENT_PAUSED) == 0 && m_clump != 0) {
        RwRGBA color;
        color.red = (m_color[0] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        color.green = (m_color[1] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        color.blue = (m_color[2] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        color.alpha = (m_alpha >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
        float scale = 1.0f / 255.0f;
        m_materialParam.SetColor(color.red * scale, color.green * scale, color.blue * scale);
        m_materialParam.SetAlpha(color.alpha * scale);
        m_materialParam.uvAnimTime = m_elapsed / 60.0f;
    }
}

EffectObjectUSA::~EffectObjectUSA() {}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
