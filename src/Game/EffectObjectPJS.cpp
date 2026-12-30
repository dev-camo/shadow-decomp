/* Effect::PJS::EffectObjectPJS constructor and destructor (file name inferred from the class
 * name). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/EffectObjectPJS.h"
#include "Game/EffectLaunchInfoUSA.h"
#include "Game/ResourceOneFile.h"
#include "Game/SetClumpWorld.h"
#include "Game/EffectFileData.h"
#include "Game/TextureUVAnimManager.h"
#include "Game/LandManager.h"
#include "Game/ClumpAttribute.h"
#include "libc/uppercase.h"
#include "rw/rpworld.h"
#ifndef __MWERKS__
#include <cinttypes>
#endif
#include <cstdio>
#include <cstring>

namespace Effect {
namespace PJS {

EffectObjectPJS::EffectObjectPJS(System::EffectElementDefinition *definition,
                                 System::EffectLaunchInfo *info, System::EffectManager *manager)
    : EffectObjectUSA(definition, info, manager), m_key() {
    m_size -= sizeof(EffectObjectUSA);
    m_size += sizeof(EffectObjectPJS);
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    const System::EffectObjectDefinition *data =
        static_cast<const System::EffectObjectDefinition *>(definition);

    WorldParm parm = GetClumpWorldParm(m_clump);
    if (parm != WORLD_PARM_NONE) {
        WorldIndex index = GetWorldIndex(parm);
        m_world = LandManager::Instance()->GetWorld(index);
        if (m_world != 0) {
            SetClumpWorld(m_world, m_clump);
            m_inWorld = true;
        }
    }

    SonicteamUSA::System::Effect::EffectLaunchInfoUSA *infoUSA =
        dynamic_cast<SonicteamUSA::System::Effect::EffectLaunchInfoUSA *>(info);
    /* Original preconditions: once infoUSA and infoUSA->m_resource are non-null, data->model is
     * dereferenced without a null check; when hasUvAnim is set, model->name must be NUL-terminated
     * so copying it and appending ".uva" fits in the 0x30-byte stack buffer. */
    if (infoUSA != 0 && infoUSA->m_resource != 0 && data->model->hasUvAnim != 0) {
        char buf[0x30]; /* size inferred from the 0x28..0x5C stack frame */
        std::strcpy(buf, data->model->name);
        std::strcat(buf, ".uva");
        fn_803B1F68(buf);
        m_uvAnimFile = infoUSA->m_resource->GetData(buf);
        if (m_uvAnimFile != 0 && m_clump != 0) {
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
    if (m_clump != 0 && m_inWorld) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_clump);
        }
    }
    if (m_uvAnimFile != 0) {
        TextureUVAnimManager::Instance()->Unregister(m_key);
    }
}

} // namespace PJS
} // namespace Effect
