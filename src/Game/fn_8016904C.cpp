/* The functions of the gadget state table (UnkManager_800CB69C). The manager must not be null;
 * fn_801692A0 overwrites m_entries without deleting an older table (fn_80169258 does that).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include <cstdio>

#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkManager_800CB69C.h"

extern "C" void fn_801692A0(UnkManager_800CB69C *manager) {
    manager->m_entries = new UnkEntry_80169310[256];
    for (int i = 0; i < 256; ++i) {
        char buf[32];
        sprintf(buf, "%i : ", i);
    }
}

extern "C" void fn_80169258(UnkManager_800CB69C *manager) {
    if (manager->m_entries != 0) {
        delete[] manager->m_entries;
        manager->m_entries = 0;
    }
}

extern "C" void fn_801691F4(UnkManager_800CB69C *manager) {
    if (manager->m_entries != 0) {
        for (int i = 0; i < 256; ++i) {
            UnkEntry_80169310 &entry = manager->m_entries[i];
            entry.state = 0;
            entry.flags.Clear();
        }
    }
}

extern "C" void fn_80169174(UnkManager_800CB69C *manager) {
    if (manager->m_entries != 0) {
        for (int i = 0; i < 256; ++i) {
            if (!manager->m_entries[i].flags.Test(1)) {
                UnkEntry_80169310 &entry = manager->m_entries[i];
                entry.state = 0;
                entry.flags.Clear();
            }
        }
    }
}

extern "C" void fn_801690F8(UnkManager_800CB69C *manager) {
    if (manager->m_entries != 0) {
        for (int i = 0; i < 256; ++i) {
            if (manager->m_entries[i].flags.Test(0)) {
                manager->m_entries[i].flags.Set(1);
            }
        }
    }
}

extern "C" void fn_801690D0(UnkManager_800CB69C *manager, int id, u32 state) {
    if (manager->m_entries != 0 && id >= 0 && id < 256) {
        manager->m_entries[id].state = state;
    }
}

extern "C" void fn_8016907C(UnkManager_800CB69C *manager, int id, u32 state) {
    if (manager->m_entries != 0 && id >= 0 && id < 256) {
        manager->m_entries[id].state = state;
        manager->m_entries[id].flags.Set(0);
    }
}

extern "C" u32 fn_8016904C(UnkManager_800CB69C *manager, int id) {
    if (manager->m_entries != 0 && id >= 0 && id < 256) {
        return manager->m_entries[id].state;
    }
    return 0;
}
