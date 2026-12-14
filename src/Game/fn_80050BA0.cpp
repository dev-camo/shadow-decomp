/* RenderWare Dolphin OSHeap memory allocator (USA (GUPE8P) 0x80050BA0..0x80050EBC; original file
 * name unknown). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). Japan (GUPJ8P) and Europe (GUPP8P) add an MSL critical-region guard
 * around OSAllocFromHeap/OSFreeToHeap; the two OSReport strings in .rodata are emitted in
 * reverse order relative to the original ("begin critical" before "end critical"). */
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
/* Reentrancy flag checked by BeginCritical/EndCritical (name inferred from OSReport texts). */
static bool s_inCriticalRegion;

/* Inferred inline helpers (names inferred). Evidence: the same guard sequence appears in both
 * fn_80050DFC and fn_80050E64, and Japan/Europe keep fn_80050DFC/fn_80050E64 out of line while
 * USA inlines them into fn_80050C44/fn_80050D7C (under -inline auto,level=1,deferred, a function
 * stays out of line only when it calls another inline function). */
static inline void BeginCritical() {
    __begin_critical_region(malloc_pool_access);
    while (s_inCriticalRegion) {
        OSReport("Critical Region [begin critical] Wait\n");
    }
    s_inCriticalRegion = true;
}

static inline void EndCritical() {
    if (!s_inCriticalRegion) {
        OSReport("Critical Region [end critical] Warning ... \n");
    }
    s_inCriticalRegion = false;
    __end_critical_region(malloc_pool_access);
}
#endif

extern "C" {

void fn_80050E64(void *mem) {
    if (mem != 0) {
#ifndef VERSION_GUPE8P
        BeginCritical();
#endif
        BOOL enabled = (OSDisableInterrupts() != 0);
        OSDisableScheduler();
        OSFreeToHeap(__OSCurrHeap, mem);
        OSEnableScheduler();
        OSRestoreInterrupts(enabled);
#ifndef VERSION_GUPE8P
        EndCritical();
#endif
    }
}

/* Residual (NonMatching): r30/r31 swap between size/mem and enabled (declaring enabled before
 * mem matches fn_80050DFC itself but swaps r30/r31 when inlined into fn_80050C44/fn_80050D7C). */
void *fn_80050DFC(RwUInt32 size, RwUInt32 hint) {
    (void)hint;
    void *mem;
    if (size == 0) {
        return 0;
    }
#ifndef VERSION_GUPE8P
    BeginCritical();
#endif
    BOOL enabled = (OSDisableInterrupts() != 0);
    OSDisableScheduler();
    mem = OSAllocFromHeap(__OSCurrHeap, size);
    OSEnableScheduler();
    OSRestoreInterrupts(enabled);
#ifndef VERSION_GUPE8P
    EndCritical();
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

/* Residual (NonMatching, 1 instruction): MWCC emits mr r0, r3; mr r3, r31; mr r30, r0 after
 * OSGetArenaHi instead of mr r30, r3; mr r3, r31. */
int fn_80050BA0(RwMemoryFunctions *memFuncs) {
    void *arenaLo;
    void *arenaHi;
    arenaLo = OSGetArenaLo();
    arenaHi = OSGetArenaHi();
    arenaLo = OSInitAlloc(arenaLo, arenaHi, 1);
    OSSetArenaLo(arenaLo);
    lbl_805EE1F0 = OSCreateHeap(reinterpret_cast<void *>(OSRoundUp32B(arenaLo)),
                                reinterpret_cast<void *>(OSRoundDown32B(arenaHi)));
    OSSetCurrentHeap(lbl_805EE1F0);
    OSSetArenaLo(arenaHi);

    memFuncs->rwmalloc = fn_80050DFC;
    memFuncs->rwcalloc = fn_80050D7C;
    memFuncs->rwrealloc = fn_80050C44;
    memFuncs->rwfree = fn_80050E64;
    return 1;
}
}
