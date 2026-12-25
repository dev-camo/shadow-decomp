/* Effect::PJS::EffectObjectPJS constructor and destructor (file name inferred from the class
 * name). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/EffectObjectPJS.h"
#include "Game/EffectLaunchInfoUSA.h"
#include "Game/ResourceOneFile.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkEffectFileData.h"
#include "Game/UnkRegistry_8010A458.h"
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

EffectObjectPJS::EffectObjectPJS(System::UnkEffectElementData4 *definition,
                                 System::EffectLaunchInfo *info, System::EffectManager *manager)
    : EffectObjectUSA(definition, info, manager), m_key() {
    m_size -= sizeof(EffectObjectUSA);
    m_size += sizeof(EffectObjectPJS);
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }

    WorldParm parm = GetClumpWorldParm(m_clump);
    if (parm != WORLD_PARM_NONE) {
        WorldIndex index = GetWorldIndex(parm);
        m_world = LandManager::Instance()->GetWorld(index);
        if (m_world != 0) {
            SetClumpWorld(m_world, m_clump);
            m_inWorld = 1;
        }
    }

    SonicteamUSA::System::Effect::EffectLaunchInfoUSA *infoUSA =
        dynamic_cast<SonicteamUSA::System::Effect::EffectLaunchInfoUSA *>(info);
    /* Original preconditions: once infoUSA and infoUSA->field_0x8 are non-null, definition->field_0x3C
     * is dereferenced without a null check; when field_0x40 is set, field_0x0 must be a NUL-terminated
     * resource name of at most 43 bytes so copying it and appending ".uva" fits in the 0x30-byte
     * stack buffer. */
    if (infoUSA != 0 && infoUSA->field_0x8 != 0 && definition->field_0x3C->field_0x40 != 0) {
        char buf[0x30]; /* size inferred from the 0x28..0x5C stack frame */
        std::strcpy(buf, definition->field_0x3C->field_0x0);
        std::strcat(buf, ".uva");
        fn_803B1F68(buf);
        field_0x128 = infoUSA->field_0x8->GetData(buf);
        if (field_0x128 != 0 && m_clump != 0) {
            /* MSL lacks PRIxPTR. The registry key must include the full clump address. */
#ifdef __MWERKS__
            std::sprintf(buf, "%x", reinterpret_cast<unsigned int>(m_clump));
#else
            std::sprintf(buf, "%" PRIxPTR, reinterpret_cast<std::uintptr_t>(m_clump));
#endif
            m_key = std::string(buf);
            UnkRegistry_8010A458::Instance()->fn_801EB660(std::string(m_key), m_clump);
        }
    }
}

EffectObjectPJS::~EffectObjectPJS() {
    if (m_clump != 0 && m_inWorld != 0) {
        RpWorld *world = RpClumpGetWorld(m_clump);
        if (world != 0) {
            RpWorldRemoveClump(world, m_clump);
        }
    }
    if (field_0x128 != 0) {
        UnkRegistry_8010A458::Instance()->fn_801EB550(std::string(m_key));
    }
}

} // namespace PJS
} // namespace Effect
