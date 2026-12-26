/* SonicteamUSA::System::Effect::EffectParticle3DUSA and EffectParticleUSA (class names from RTTI).
 * File name inferred from the class names. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/EffectParticleUSA.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectLaunchInfoUSA.h"
#include "Game/ResourceOneFile.h"
#include "Game/UnkEffectFileData.h"
#include "Game/MaterialParam.h"
#include "Game/ClumpUtility.h"
#include "libc/uppercase.h"
#include "rw/rpworld.h"
#include <cstring>

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Sets m_renderGroup from the definition's field_0x50 like EffectRayUSA, then, with
 * m_definitionFlags bit 4 set and a texture name in the definition, looks the texture up in the
 * dictionary that the launch information's resource file holds under the definition's dictionary
 * name and ".txd", and sets it on the particle tank's first material. Requires a non-null
 * definition when m_flags bit 0 is set after base construction, and a dictionary name of at most
 * 31 characters. */
EffectParticleUSA::EffectParticleUSA(::Effect::System::UnkEffectElementData2 *definition,
                                     ::Effect::System::EffectLaunchInfo *info,
                                     ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectParticleRW3(definition, info, manager) {
    m_size -= sizeof(::Effect::RW3::EffectParticleRW3);
    m_size += sizeof(EffectParticleUSA);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    switch (definition->field_0x50) {
    case 0:
        if ((m_definitionFlags & 4) != 0) {
            if ((m_definitionFlags & 8) != 0) {
                m_renderGroup = 1;
            } else {
                m_renderGroup = 2;
            }
        } else {
            m_renderGroup = 0;
        }
        break;
    case 1:
        m_renderGroup = 3;
        break;
    case 3:
        m_renderGroup = 4;
        break;
    case 2:
        m_renderGroup = 3;
        break;
    }
    if ((m_definitionFlags & 0x10) != 0 && definition->field_0x58 != 0) {
        EffectLaunchInfoUSA *infoUSA = dynamic_cast<EffectLaunchInfoUSA *>(info);
        if (infoUSA != 0 && infoUSA->field_0x8 != 0) {
            char fileName[0x24];
            std::strcpy(fileName, definition->field_0x58->dictionary);
            std::strcat(fileName, ".txd");
            fn_803B1F68(fileName);
            RwTexDictionary *dictionary =
                static_cast<RwTexDictionary *>(infoUSA->field_0x8->GetData(fileName));
            if (dictionary != 0) {
                RwTexture *texture =
                    RwTexDictionaryFindNamedTexture(dictionary, definition->field_0x58->name);
                if (texture != 0) {
                    RpMaterialSetTexture(m_atomic->geometry->matList.materials[0], texture);
                }
            }
        }
    }
}

EffectParticleUSA::~EffectParticleUSA() {}

/* After the base update, a pending m_commandFlags bit 1 switches m_renderGroup to 5 (saving the
 * old value) when bit 2 is set, or restores the saved value when bit 2 is clear, then clears
 * bit 1. */
void EffectParticleUSA::Update(float dt) {
    ::Effect::RW3::EffectParticleRW3::Update(dt);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) != 0 &&
        (m_flags & ::Effect::System::ELEMENT_FLAG_4) == 0) {
        if ((m_commandFlags & 2) != 0) {
            if ((m_commandFlags & 4) != 0) {
                if (m_renderGroup != 5) {
                    m_savedRenderGroup = m_renderGroup;
                    m_renderGroup = 5;
                }
            } else if (m_renderGroup == 5) {
                m_renderGroup = m_savedRenderGroup;
            }
            m_commandFlags &= ~2U;
        }
    }
}

/* Sets m_renderGroup like EffectParticleUSA. With m_definitionFlags bit 4 set it takes m_texture
 * from the resource file's texture dictionary as EffectParticleUSA does, and with bit 15 set it
 * takes m_clump from the resource file under the definition's model name and ".dff". Then
 * allocates one material parameter record and one "applied" flag per particle; neither allocation
 * is checked before Update uses them, except that the flags are cleared only when allocated. */
EffectParticle3DUSA::EffectParticle3DUSA(::Effect::System::UnkEffectElementData5 *definition,
                                         ::Effect::System::EffectLaunchInfo *info,
                                         ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectParticle3DRW3(definition, info, manager), m_materialParams(0),
      field_0x184(0) {
    m_size -= sizeof(::Effect::RW3::EffectParticle3DRW3);
    m_size += sizeof(EffectParticle3DUSA);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    switch (definition->field_0x50) {
    case 0:
        if ((m_definitionFlags & 4) != 0) {
            if ((m_definitionFlags & 8) != 0) {
                m_renderGroup = 1;
            } else {
                m_renderGroup = 2;
            }
        } else {
            m_renderGroup = 0;
        }
        break;
    case 1:
        m_renderGroup = 3;
        break;
    case 3:
        m_renderGroup = 4;
        break;
    case 2:
        m_renderGroup = 3;
        break;
    }
    if ((m_definitionFlags & 0x10) != 0 && definition->field_0x58 != 0) {
        EffectLaunchInfoUSA *infoUSA = dynamic_cast<EffectLaunchInfoUSA *>(info);
        if (infoUSA != 0 && infoUSA->field_0x8 != 0) {
            char fileName[0x24];
            std::strcpy(fileName, definition->field_0x58->dictionary);
            std::strcat(fileName, ".txd");
            fn_803B1F68(fileName);
            RwTexDictionary *dictionary =
                static_cast<RwTexDictionary *>(infoUSA->field_0x8->GetData(fileName));
            if (dictionary != 0) {
                m_texture =
                    RwTexDictionaryFindNamedTexture(dictionary, definition->field_0x58->name);
            }
        }
    }
    if ((m_definitionFlags & 0x8000) != 0 && definition->field_0x5C != 0) {
        EffectLaunchInfoUSA *infoUSA = dynamic_cast<EffectLaunchInfoUSA *>(info);
        if (infoUSA != 0 && infoUSA->field_0x8 != 0) {
            char fileName[0x24];
            std::strcpy(fileName, definition->field_0x5C);
            std::strcat(fileName, ".dff");
            fn_803B1F68(fileName);
            m_clump = static_cast<RpClump *>(infoUSA->field_0x8->GetData(fileName));
        }
    }
    m_materialParams = new MaterialParam[m_maxCount];
    field_0x184 = new s8[m_maxCount];
    if (field_0x184 != 0) {
        for (int i = 0; i < m_maxCount; i++) {
            field_0x184[i] = 0;
        }
    }
}

EffectParticle3DUSA::~EffectParticle3DUSA() {
    if (m_materialParams != 0) {
        delete[] m_materialParams;
    }
    if (field_0x184 != 0) {
        delete[] field_0x184;
    }
}

/* After the base update: with a model (m_clump), copies each live particle's colour into its
 * material parameter record (channel bytes scaled to 0..1, lightNum = 4) and, the first time for
 * that particle, applies the record to the particle's clump with SetClumpMaterialParam. Without a
 * model, handles m_commandFlags bits 1 and 2 like EffectParticleUSA::Update (saved value in
 * m_savedRenderGroup). Walks at most m_maxCount particles of the exec-unit list. */
void EffectParticle3DUSA::Update(float deltaTime) {
    ::Effect::RW3::EffectParticle3DRW3::Update(deltaTime);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) != 0 &&
        (m_flags & ::Effect::System::ELEMENT_FLAG_4) == 0) {
        if (m_clump != 0) {
            ::Effect::System::EffectParticleExecUnit *unit = m_head;
            for (int i = 0; i < m_maxCount; i++) {
                if (unit == 0) {
                    break;
                }
                if (m_particles[i].clump != 0 && m_materialParams != 0 && field_0x184 != 0) {
                    RwRGBA color;
                    color.red =
                        (unit->m_color[0] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
                    color.green =
                        (unit->m_color[1] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
                    color.blue =
                        (unit->m_color[2] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
                    color.alpha =
                        (unit->m_color[3] >> ::Effect::System::MATERIAL_FRACTION_BITS) & 0xFF;
                    float scale = 1.0f / 255.0f;
                    m_materialParams[i].SetColor(color.red * scale, color.green * scale,
                                                 color.blue * scale);
                    m_materialParams[i].SetAlpha(color.alpha * scale);
                    m_materialParams[i].lightNum = 4;
                    if (field_0x184[i] == 0) {
                        SetClumpMaterialParam(m_particles[i].clump, &m_materialParams[i]);
                        field_0x184[i] = 1;
                    }
                }
                unit = unit->m_next;
            }
        } else if ((m_commandFlags & 2) != 0) {
            if ((m_commandFlags & 4) != 0) {
                if (m_renderGroup != 5) {
                    m_savedRenderGroup = m_renderGroup;
                    m_renderGroup = 5;
                }
            } else if (m_renderGroup == 5) {
                m_renderGroup = m_savedRenderGroup;
            }
            m_commandFlags &= ~2U;
        }
    }
}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
