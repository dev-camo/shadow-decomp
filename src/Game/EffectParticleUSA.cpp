/* SonicteamUSA::System::Effect::EffectParticle3DUSA and EffectParticleUSA (class names from RTTI).
 * File name inferred from the class names. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/EffectParticleUSA.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectLaunchInfoUSA.h"
#include "Game/ResourceOneFile.h"
#include "Game/EffectFileData.h"
#include "Game/MaterialParam.h"
#include "Game/ClumpUtility.h"
#include "libc/uppercase.h"
#include "rw/rpworld.h"
#include <cstring>

namespace SonicteamUSA {
namespace System {
namespace Effect {

/* Sets m_renderGroup from the definition's blendMode like EffectRayUSA, then, with
 * EFFECT_DEF_USE_TEXTURE set and a texture name in the definition, looks the texture up in the
 * dictionary that the launch information's resource file holds under the definition's dictionary
 * name and ".txd", and sets it on the particle tank's first material. Requires a non-null
 * definition when ELEMENT_ACTIVE is set in m_flags after base construction, and a dictionary name
 * of at most 31 characters. */
EffectParticleUSA::EffectParticleUSA(::Effect::System::EffectElementDefinition *definition,
                                     ::Effect::System::EffectLaunchInfo *info,
                                     ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectParticleRW3(definition, info, manager) {
    m_size -= sizeof(::Effect::RW3::EffectParticleRW3);
    m_size += sizeof(EffectParticleUSA);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    const ::Effect::System::EffectParticleDefinition *data =
        static_cast<const ::Effect::System::EffectParticleDefinition *>(definition);
    switch (data->blendMode) {
    case ::Effect::System::EFFECT_BLEND_NORMAL:
        if ((m_definitionFlags & ::Effect::System::EFFECT_DEF_ALPHA_BLEND) != 0) {
            if ((m_definitionFlags & ::Effect::System::EFFECT_DEF_PUNCH_THROUGH) != 0) {
                m_renderGroup = ::Effect::System::RENDER_GROUP_PUNCH;
            } else {
                m_renderGroup = ::Effect::System::RENDER_GROUP_TRANS;
            }
        } else {
            m_renderGroup = ::Effect::System::RENDER_GROUP_OPAQ;
        }
        break;
    case ::Effect::System::EFFECT_BLEND_ADD:
        m_renderGroup = ::Effect::System::RENDER_GROUP_ADD;
        break;
    case ::Effect::System::EFFECT_BLEND_SUB:
        m_renderGroup = ::Effect::System::RENDER_GROUP_SUB;
        break;
    case ::Effect::System::EFFECT_BLEND_MULTIPLY:
        m_renderGroup = ::Effect::System::RENDER_GROUP_ADD;
        break;
    }
    if ((m_definitionFlags & ::Effect::System::EFFECT_DEF_USE_TEXTURE) != 0 && data->texture != 0) {
        EffectLaunchInfoUSA *infoUSA = dynamic_cast<EffectLaunchInfoUSA *>(info);
        if (infoUSA != 0 && infoUSA->m_resource != 0) {
            char fileName[0x24];
            std::strcpy(fileName, data->texture->dictionary);
            std::strcat(fileName, ".txd");
            fn_803B1F68(fileName);
            RwTexDictionary *dictionary =
                static_cast<RwTexDictionary *>(infoUSA->m_resource->GetData(fileName));
            if (dictionary != 0) {
                RwTexture *texture =
                    RwTexDictionaryFindNamedTexture(dictionary, data->texture->name);
                if (texture != 0) {
                    RpMaterialSetTexture(m_atomic->geometry->matList.materials[0], texture);
                }
            }
        }
    }
}

EffectParticleUSA::~EffectParticleUSA() {}

/* After the base update, if the element is still active and not paused and COMMAND_GLARE_CHANGED
 * is set in m_commandFlags, saves the current group and switches m_renderGroup to
 * RENDER_GROUP_GLARE when COMMAND_GLARE_ENABLED is set (skipping the save if already in
 * RENDER_GROUP_GLARE), or restores m_savedRenderGroup when leaving RENDER_GROUP_GLARE, then
 * clears COMMAND_GLARE_CHANGED. When inactive or paused, COMMAND_GLARE_CHANGED stays pending. */
void EffectParticleUSA::Update(float dt) {
    ::Effect::RW3::EffectParticleRW3::Update(dt);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) != 0 &&
        (m_flags & ::Effect::System::ELEMENT_PAUSED) == 0) {
        if ((m_commandFlags & ::Effect::System::COMMAND_GLARE_CHANGED) != 0) {
            if ((m_commandFlags & ::Effect::System::COMMAND_GLARE_ENABLED) != 0) {
                if (m_renderGroup != ::Effect::System::RENDER_GROUP_GLARE) {
                    m_savedRenderGroup = m_renderGroup;
                    m_renderGroup = ::Effect::System::RENDER_GROUP_GLARE;
                }
            } else if (m_renderGroup == ::Effect::System::RENDER_GROUP_GLARE) {
                m_renderGroup = m_savedRenderGroup;
            }
            m_commandFlags &= ~static_cast<unsigned int>(::Effect::System::COMMAND_GLARE_CHANGED);
        }
    }
}

/* Sets m_renderGroup like EffectParticleUSA. With EFFECT_DEF_USE_TEXTURE set it takes m_texture
 * from the resource file's texture dictionary as EffectParticleUSA does, and with
 * EFFECT_DEF_USE_MODEL set it takes m_clump from the resource file under the definition's model
 * name and ".dff". Then allocates one material parameter record and one "applied" flag per
 * particle; neither allocation is checked before Update uses them, except that the flags are
 * cleared only when allocated. */
EffectParticle3DUSA::EffectParticle3DUSA(::Effect::System::EffectElementDefinition *definition,
                                         ::Effect::System::EffectLaunchInfo *info,
                                         ::Effect::System::EffectManager *manager)
    : ::Effect::RW3::EffectParticle3DRW3(definition, info, manager), m_materialParams(0),
      m_materialParamSet(0) {
    m_size -= sizeof(::Effect::RW3::EffectParticle3DRW3);
    m_size += sizeof(EffectParticle3DUSA);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    const ::Effect::System::EffectParticle3DDefinition *data =
        static_cast<const ::Effect::System::EffectParticle3DDefinition *>(definition);
    switch (data->blendMode) {
    case ::Effect::System::EFFECT_BLEND_NORMAL:
        if ((m_definitionFlags & ::Effect::System::EFFECT_DEF_ALPHA_BLEND) != 0) {
            if ((m_definitionFlags & ::Effect::System::EFFECT_DEF_PUNCH_THROUGH) != 0) {
                m_renderGroup = ::Effect::System::RENDER_GROUP_PUNCH;
            } else {
                m_renderGroup = ::Effect::System::RENDER_GROUP_TRANS;
            }
        } else {
            m_renderGroup = ::Effect::System::RENDER_GROUP_OPAQ;
        }
        break;
    case ::Effect::System::EFFECT_BLEND_ADD:
        m_renderGroup = ::Effect::System::RENDER_GROUP_ADD;
        break;
    case ::Effect::System::EFFECT_BLEND_SUB:
        m_renderGroup = ::Effect::System::RENDER_GROUP_SUB;
        break;
    case ::Effect::System::EFFECT_BLEND_MULTIPLY:
        m_renderGroup = ::Effect::System::RENDER_GROUP_ADD;
        break;
    }
    if ((m_definitionFlags & ::Effect::System::EFFECT_DEF_USE_TEXTURE) != 0 && data->texture != 0) {
        EffectLaunchInfoUSA *infoUSA = dynamic_cast<EffectLaunchInfoUSA *>(info);
        if (infoUSA != 0 && infoUSA->m_resource != 0) {
            char fileName[0x24];
            std::strcpy(fileName, data->texture->dictionary);
            std::strcat(fileName, ".txd");
            fn_803B1F68(fileName);
            RwTexDictionary *dictionary =
                static_cast<RwTexDictionary *>(infoUSA->m_resource->GetData(fileName));
            if (dictionary != 0) {
                m_texture = RwTexDictionaryFindNamedTexture(dictionary, data->texture->name);
            }
        }
    }
    if ((m_definitionFlags & ::Effect::System::EFFECT_DEF_USE_MODEL) != 0 && data->modelName != 0) {
        EffectLaunchInfoUSA *infoUSA = dynamic_cast<EffectLaunchInfoUSA *>(info);
        if (infoUSA != 0 && infoUSA->m_resource != 0) {
            char fileName[0x24];
            std::strcpy(fileName, data->modelName);
            std::strcat(fileName, ".dff");
            fn_803B1F68(fileName);
            m_clump = static_cast<RpClump *>(infoUSA->m_resource->GetData(fileName));
        }
    }
    m_materialParams = new MaterialParam[m_maxCount];
    m_materialParamSet = new s8[m_maxCount];
    if (m_materialParamSet != 0) {
        for (int i = 0; i < m_maxCount; i++) {
            m_materialParamSet[i] = 0;
        }
    }
}

EffectParticle3DUSA::~EffectParticle3DUSA() {
    if (m_materialParams != 0) {
        delete[] m_materialParams;
    }
    if (m_materialParamSet != 0) {
        delete[] m_materialParamSet;
    }
}

/* After the base update: with a model (m_clump), copies each live particle's colour into its
 * material parameter record (channel bytes scaled to 0..1, lightNum = 4) and, the first time for
 * that particle, applies the record to the particle's clump with SetClumpMaterialParam. Without a
 * model, handles COMMAND_GLARE_CHANGED and COMMAND_GLARE_ENABLED in m_commandFlags like
 * EffectParticleUSA::Update (saved value in m_savedRenderGroup). Walks at most m_maxCount
 * particles of the exec-unit list. */
void EffectParticle3DUSA::Update(float deltaTime) {
    ::Effect::RW3::EffectParticle3DRW3::Update(deltaTime);
    if ((m_flags & ::Effect::System::ELEMENT_ACTIVE) != 0 &&
        (m_flags & ::Effect::System::ELEMENT_PAUSED) == 0) {
        if (m_clump != 0) {
            ::Effect::System::EffectParticleExecUnit *unit = m_head;
            for (int i = 0; i < m_maxCount; i++) {
                if (unit == 0) {
                    break;
                }
                if (m_particles[i].clump != 0 && m_materialParams != 0 && m_materialParamSet != 0) {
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
                    if (m_materialParamSet[i] == 0) {
                        SetClumpMaterialParam(m_particles[i].clump, &m_materialParams[i]);
                        m_materialParamSet[i] = 1;
                    }
                }
                unit = unit->m_next;
            }
        } else if ((m_commandFlags & ::Effect::System::COMMAND_GLARE_CHANGED) != 0) {
            if ((m_commandFlags & ::Effect::System::COMMAND_GLARE_ENABLED) != 0) {
                if (m_renderGroup != ::Effect::System::RENDER_GROUP_GLARE) {
                    m_savedRenderGroup = m_renderGroup;
                    m_renderGroup = ::Effect::System::RENDER_GROUP_GLARE;
                }
            } else if (m_renderGroup == ::Effect::System::RENDER_GROUP_GLARE) {
                m_renderGroup = m_savedRenderGroup;
            }
            m_commandFlags &= ~static_cast<unsigned int>(::Effect::System::COMMAND_GLARE_CHANGED);
        }
    }
}

} // namespace Effect
} // namespace System
} // namespace SonicteamUSA
