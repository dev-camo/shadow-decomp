/* Gadget state-table (UnkManager_800CB69C) and RenderWare clump user-data helpers.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * Preconditions:
 * - UnkManager_800CB69C helpers (fn_8016904C..fn_801692A0): manager must be non-null; fn_801692A0
 *   overwrites manager->m_entries without freeing any prior table (call fn_80169258 first).
 * - fn_80169350: index must be in [0, 13] (s_worldTable is indexed unchecked; callers passing the
 *   world attribute returned by fn_80169364 must ensure the attribute value lies in [0, 13]).
 * - fn_80169364, fn_80169448: clump must be non-null for fn_80456C54, and any matching
 *   rpINTUSERDATA ("ATTR_WORLDPARM.ATTR_WORLDPARM" / "ATTR_OBJPARM.ATTR_OBJPARM") array must have
 *   at least one element with non-null data (element 0 is read unchecked). */
#include <cstdio>
#include <cstring>

#include "Game/UnkBitFlags_80014E04.h"
#include "Game/UnkManager_800CB69C.h"
#include "Game/fn_80169350.h"
#include "layout_check.h"
#include "rw/rpusrdat.h"
#include "rw/rpworld.h"

extern "C" {
void fn_80169448(RpClump *clump);
void fn_80169174(UnkManager_800CB69C *manager);
void fn_801691F4(UnkManager_800CB69C *manager);
}

struct UnkEntry_80169310 {
    UnkEntry_80169310() : state(0), flags(0) {}

    /* 0x0 */ u32 state;
    /* 0x4 */ UnkBitFlags_80014E04 flags;
};
CHECK_SIZEOF(UnkEntry_80169310, 0x8);

class UnkManager_800CB69C {
  public:
    /* 0x0 */ UnkEntry_80169310 *m_entries;
};
CHECK_SIZEOF(UnkManager_800CB69C, 0x4);

static const char s_entryFmt[] = "%i : ";
static const char *const s_attrObjParm = "ATTR_OBJPARM.ATTR_OBJPARM";
static const char *const s_attrWorldParm = "ATTR_WORLDPARM.ATTR_WORLDPARM";

static u32 s_worldTable[14] = {
    4, 4, 5, 6, 2, 1, 8, 9, 11, 13, 14, 12, 0, 0,
};

static RpAtomic *fn_80169474(RpAtomic *atomic, void *userData) {
    (void)userData;
    RpGeometry *geometry = atomic->geometry;
    if (geometry != 0) {
        RwInt32 count = fn_80452B90(geometry);
        for (RwInt32 i = 0; i < count; ++i) {
            RpUserDataArray *array = fn_80452BD8(geometry, i);
            if (array != 0 && fn_80452C80(array) == rpINTUSERDATA &&
                strcmp(fn_80452C78(array), s_attrObjParm) == 0) {
                if ((fn_80452C88(array, 0) & 1) != 0) {
                    geometry->flags &= ~0x20;
                }
                return atomic;
            }
        }
    }
    return atomic;
}

extern "C" void fn_80169448(RpClump *clump) {
    fn_80456C54(clump, fn_80169474, 0);
}

static RpAtomic *fn_8016939C(RpAtomic *atomic, void *userData) {
    RpGeometry *geometry = atomic->geometry;
    if (geometry != 0) {
        RwInt32 count = fn_80452B90(geometry);
        for (RwInt32 i = 0; i < count; ++i) {
            RpUserDataArray *array = fn_80452BD8(geometry, i);
            if (array != 0 && fn_80452C80(array) == rpINTUSERDATA &&
                strcmp(fn_80452C78(array), s_attrWorldParm) == 0) {
                *static_cast<int *>(userData) = fn_80452C88(array, 0);
                return 0;
            }
        }
    }
    return atomic;
}

extern "C" int fn_80169364(RpClump *clump) {
    int result = 0;
    fn_80456C54(clump, fn_8016939C, &result);
    return result;
}

extern "C" int fn_80169350(int index) {
    return s_worldTable[index];
}

extern "C" void fn_801692A0(UnkManager_800CB69C *manager) {
    manager->m_entries = new UnkEntry_80169310[256];
    for (int i = 0; i < 256; ++i) {
        char buf[32];
        sprintf(buf, s_entryFmt, i);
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
