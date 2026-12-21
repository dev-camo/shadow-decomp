/* RenderWare Dolphin OSHeap memory allocator (USA (GUPE8P) 0x80050BA0..0x80050EBC, Japan
 * (GUPJ8P) and Europe (GUPP8P) 0x80050BF8..0x80050FA8; original file name unknown). Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * Compiled with -inline auto,level=1,deferred, like Game/fn_80048E90.cpp. In Japan and Europe,
 * fn_80050C40 (enter critical region) and fn_80050BF8 (leave critical region) are defined after
 * fn_80050BA0, so deferred compilation emits fn_80050BF8 and its .rodata warning string before
 * fn_80050C40 and its wait string, expands both into fn_80050DFC/fn_80050E64, and keeps
 * fn_80050DFC/fn_80050E64 out of line at level 1 while USA expands them into
 * fn_80050C44/fn_80050D7C. */
#ifndef VERSION_GUPE8P
#include <critical_regions.h>
#endif
#include <cstring>
#include <dolphin/os.h>
#include <dolphin/types.h>

#include "Game/fn_80050BA0.h"
#include "rw/rwcore.h"

static OSHeapHandle lbl_805EE1F0;
#ifndef VERSION_GUPE8P
/* Reentrancy flag checked by fn_80050C40/fn_80050BF8 (name inferred from OSReport texts). */
static bool s_inCriticalRegion;
#endif

/* Initializes the Dolphin OSHeap from the current arena (name inferred; no out-of-line copy).
 * Matching workaround: keeping the arena/heap setup in an inline helper makes arenaHi a compiler
 * temporary inside fn_80050BA0 so MWCC coalesces OSGetArenaHi()'s return straight into r30 across
 * mr r3, r31 (41 words vs 42 words with arenaHi as a direct local of fn_80050BA0). Revisit if a
 * direct non-helper form matches all 41 instructions or if an original helper name is found. */
static inline void InitHeap() {
    void *arenaLo = OSGetArenaLo();
    void *arenaHi = OSGetArenaHi();
    arenaLo = OSInitAlloc(arenaLo, arenaHi, 1);
    OSSetArenaLo(arenaLo);
    lbl_805EE1F0 = OSCreateHeap(reinterpret_cast<void *>(OSRoundUp32B(arenaLo)),
                                reinterpret_cast<void *>(OSRoundDown32B(arenaHi)));
    OSSetCurrentHeap(lbl_805EE1F0);
    OSSetArenaLo(arenaHi);
}

extern "C" {

void fn_80050E64(void *mem) {
    if (mem != 0) {
#ifndef VERSION_GUPE8P
        fn_80050C40();
#endif
        bool enabled = OSDisableInterrupts();
        OSDisableScheduler();
        OSFreeToHeap(__OSCurrHeap, mem);
        OSEnableScheduler();
        OSRestoreInterrupts(enabled);
#ifndef VERSION_GUPE8P
        fn_80050BF8();
#endif
    }
}

void *fn_80050DFC(RwUInt32 size, RwUInt32 hint) {
    (void)hint;
    if (size == 0) {
        return 0;
    }
#ifndef VERSION_GUPE8P
    fn_80050C40();
#endif
    bool enabled = OSDisableInterrupts();
    OSDisableScheduler();
    void *mem = OSAllocFromHeap(__OSCurrHeap, size);
    OSEnableScheduler();
    OSRestoreInterrupts(enabled);
#ifndef VERSION_GUPE8P
    fn_80050BF8();
#endif
    return mem;
}

void *fn_80050D7C(RwUInt32 count, RwUInt32 size, RwUInt32 hint) {
    RwUInt32 total = count * size;
    void *mem = fn_80050DFC(total, hint);
    if (mem != 0) {
        memset(mem, 0, total);
    }
    return mem;
}

void *fn_80050C44(void *mem, RwUInt32 newSize, RwUInt32 hint) {
    if (newSize == 0) {
        fn_80050E64(mem);
        return 0;
    }
    /* OSHeap places a 0x20-byte Cell header before each allocation; its size field sits at
     * offset 0x08 (0x18 bytes before mem) and includes the 0x20-byte header itself. */
    u32 oldSize = (mem != 0) ? (*(u32 *)((u8 *)mem - 0x18) - 0x20) : 0;
    void *newMem = fn_80050DFC(newSize, hint);
    if (newMem != 0 && oldSize != 0) {
        if (oldSize >= newSize) {
            memcpy(newMem, mem, newSize);
        } else {
            memcpy(newMem, mem, oldSize);
        }
        fn_80050E64(mem);
    }
    return newMem;
}

int fn_80050BA0(RwMemoryFunctions *memFuncs) {
    InitHeap();

    memFuncs->rwmalloc = fn_80050DFC;
    memFuncs->rwcalloc = fn_80050D7C;
    memFuncs->rwrealloc = fn_80050C44;
    memFuncs->rwfree = fn_80050E64;
    return 1;
}

#ifndef VERSION_GUPE8P
void fn_80050C40(void) {
    __begin_critical_region(malloc_pool_access);
    while (s_inCriticalRegion) {
        OSReport("Critical Region [begin critical] Wait\n");
    }
    s_inCriticalRegion = true;
}

void fn_80050BF8(void) {
    if (!s_inCriticalRegion) {
        OSReport("Critical Region [end critical] Warning ... \n");
    }
    s_inCriticalRegion = false;
    __end_critical_region(malloc_pool_access);
}
#endif
}
