/* Effect::PJS::EffectObjectPJS constructor and destructor (file name inferred from the class
 * name). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Effect/EffectObjectPJS.h"
#include "Game/Effect/EffectLaunchInfoUSA.h"
#include "Game/Resource/ResourceOneFile.h"
#include "Game/System/SetClumpWorld.h"
#include "Game/Effect/EffectFileData.h"
#include "Game/Common/TextureUVAnimManager.h"
#include "Game/System/LandManager.h"
#include "Game/Gadget/ClumpAttribute.h"
#include "rw/rpworld.h"
#ifndef __MWERKS__
#include <cinttypes>
#endif
#include <cstdio>
#include <cstring>
#include <extras.h>

namespace Effect {
namespace PJS {

EffectObjectPJS::EffectObjectPJS(System::EffectElementDefinition *definition,
                                 System::EffectLaunchInfo *info, System::EffectManager *manager)
    : EffectObjectUSA(definition, info, manager), m_key() {
    m_size -= sizeof(EffectObjectUSA);
    m_size += sizeof(EffectObjectPJS);
    if (!IsActive()) {
        return;
    }
    const System::EffectObjectDefinition *data =
        static_cast<const System::EffectObjectDefinition *>(definition);

    WorldParm parm = GetClumpWorldParm(m_clump);
    if (parm != WORLD_PARM_NONE) {
        WorldIndex index = GetWorldIndex(parm);
        m_world = LandManager::Instance()->GetWorld(index);
        if (m_world) {
            SetClumpWorld(m_world, m_clump);
            m_inWorld = true;
        }
    }

    SonicteamUSA::System::Effect::EffectLaunchInfoUSA *infoUSA =
        dynamic_cast<SonicteamUSA::System::Effect::EffectLaunchInfoUSA *>(info);
    /* Original preconditions: once infoUSA and infoUSA->m_resource are non-null, data->model is
     * dereferenced without a null check; when hasUvAnim is set, model->name must be NUL-terminated
     * so copying it and appending ".uva" fits in the 0x30-byte stack buffer. */
    if (infoUSA && infoUSA->m_resource && data->model->hasUvAnim != 0) {
        char buf[0x30]; /* size inferred from the 0x28..0x5C stack frame */
        std::strcpy(buf, data->model->name);
        std::strcat(buf, ".uva");
        strupr(buf);
        m_uvAnimFile = infoUSA->m_resource->GetData(buf);
        if (m_uvAnimFile && m_clump) {
            /* MSL lacks PRIxPTR. The registry key must include the full clump address. */
#ifdef __MWERKS__
            std::sprintf(buf, "%x", reinterpret_cast<unsigned int>(m_clump));
#else
            std::sprintf(buf, "%" PRIxPTR, reinterpret_cast<std::uintptr_t>(m_clump));
#endif
            m_key = std::string(buf);
            TextureUVAnimManager::Instance()->Register(m_key, m_clump);
        }
    }
}

EffectObjectPJS::~EffectObjectPJS() {
    if (m_clump && m_inWorld) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world) {
            RpWorldRemoveClump(world, m_clump);
        }
    }
    if (m_uvAnimFile) {
        TextureUVAnimManager::Instance()->Unregister(m_key);
    }
}

} // namespace PJS
} // namespace Effect
