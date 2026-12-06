/* Effect::PJS::EffectObjectPJS constructor and destructor (file name inferred from the class
 * name). Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/EffectObjectPJS.h"
#include "Game/EffectLaunchInfoUSA.h"
#include "Game/ResourceOneFile.h"
#include "Game/SetClumpWorld.h"
#include "Game/UnkEffectFileData.h"
#include "Game/UnkRegistry_8010A458.h"
#include "Game/fn_8003A840.h"
#include "Game/fn_80169350.h"
#include "rw/rpworld.h"
#include <cstdio>
#include <cstring>

extern "C" {
/* MSL extras uppercase helper (USA (GUPE8P) 0x803B1F68; no header declares it yet). */
char *fn_803B1F68(char *str);
}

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

    int slot = fn_80169364(m_clump);
    if (slot != 0) {
        int index = fn_80169350(slot);
        m_world = fn_800593D0(fn_8003A840(), index);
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
        field_0x128 = infoUSA->field_0x8->UnkSlot5(buf);
        if (field_0x128 != 0 && m_clump != 0) {
            std::sprintf(buf, "%x", reinterpret_cast<unsigned int>(m_clump));
            m_key = UnkString_8004F888(buf);
            fn_8010A458()->fn_801EB660(UnkString_8004F888(m_key), m_clump);
        }
    }
}

EffectObjectPJS::~EffectObjectPJS() {
    if (m_clump != 0 && m_inWorld != 0) {
        RpWorld *world = fn_8046256C(m_clump);
        if (world != 0) {
            fn_804623EC(world, m_clump);
        }
    }
    if (field_0x128 != 0) {
        fn_8010A458()->fn_801EB550(UnkString_8004F888(m_key));
    }
}

} // namespace PJS
} // namespace Effect
