/* The functions that RenderWare, and through it the game, allocates memory with. They use a heap of
 * the console's library (OSAlloc) in the free part of the main memory (USA (GUPE8P)
 * 0x80050BA0..0x80050EBC, Japan (GUPJ8P) and PAL (GUPP8P) 0x80050BF8..0x80050FA8).
 *
 * The names of psGetMemoryFunctions and of the private_ functions are from an unstripped PS2 binary
 * of Sonic Heroes, where the latter have no hint parameter. The file name and the other names are
 * inferred.
 *
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 * In Japan and PAL the compiler expands BeginCriticalRegion and EndCriticalRegion into
 * private_malloc and private_free, which therefore stay calls in private_calloc and
 * private_realloc; in USA it expands private_malloc and private_free there. */
#ifndef VERSION_GUPE8P
#include <critical_regions.h>
#endif
#include <cstring>
#include <dolphin/os.h>
#include <dolphin/types.h>

#include "Game/MemoryFunctions.h"
#include "rw/rwcore.h"

static OSHeapHandle s_heap;
#ifndef VERSION_GUPE8P
static bool s_inCriticalRegion;
#endif

/* Creates s_heap and makes it the current heap (name inferred).
 * Matching workaround: an inferred inline function without an out-of-line copy. Written out in
 * psGetMemoryFunctions, its statements give 42 instructions instead of 41, because the result of
 * OSGetArenaHi is copied once more. That holds with one or two variables for the start of the
 * arena, declared in either order, with nested calls, and with u32 or char * variables. Revisit if
 * another release shows the function or a written-out form matches. */
static inline void InitHeap() {
    void *arenaLo = OSGetArenaLo();
    void *arenaHi = OSGetArenaHi();
    arenaLo = OSInitAlloc(arenaLo, arenaHi, 1);
    OSSetArenaLo(arenaLo);
    s_heap = OSCreateHeap(reinterpret_cast<void *>(OSRoundUp32B(arenaLo)),
                          reinterpret_cast<void *>(OSRoundDown32B(arenaHi)));
    OSSetCurrentHeap(s_heap);
    OSSetArenaLo(arenaHi);
}

static void private_free(void *mem) {
    if (mem != NULL) {
#ifndef VERSION_GUPE8P
        BeginCriticalRegion();
#endif
        bool enabled = OSDisableInterrupts();
        OSDisableScheduler();
        OSFreeToHeap(__OSCurrHeap, mem);
        OSEnableScheduler();
        OSRestoreInterrupts(enabled);
#ifndef VERSION_GUPE8P
        EndCriticalRegion();
#endif
    }
}

static void *private_malloc(size_t size, RwUInt32 hint) {
    (void)hint;
    if (size == 0) {
        return NULL;
    }
#ifndef VERSION_GUPE8P
    BeginCriticalRegion();
#endif
    bool enabled = OSDisableInterrupts();
    OSDisableScheduler();
    void *mem = OSAllocFromHeap(__OSCurrHeap, size);
    OSEnableScheduler();
    OSRestoreInterrupts(enabled);
#ifndef VERSION_GUPE8P
    EndCriticalRegion();
#endif
    return mem;
}

static void *private_calloc(size_t count, size_t size, RwUInt32 hint) {
    size_t total = count * size;
    void *mem = private_malloc(total, hint);
    if (mem != NULL) {
        memset(mem, 0, total);
    }
    return mem;
}

/* Always allocates a new block and copies the old one's contents to it. When there is no memory for
 * the new block, it returns NULL and keeps the old one. */
static void *private_realloc(void *mem, size_t newSize, RwUInt32 hint) {
    if (newSize == 0) {
        private_free(mem);
        return NULL;
    }
    /* The heap has a header of 0x20 bytes before each block. Its size field at 0x08 (0x18 bytes
     * before mem) includes the header. */
    u32 oldSize = (mem != NULL) ? (*(u32 *)((u8 *)mem - 0x18) - 0x20) : 0;
    void *newMem = private_malloc(newSize, hint);
    if (newMem != NULL && oldSize != 0) {
        if (oldSize >= newSize) {
            memcpy(newMem, mem, newSize);
        } else {
            memcpy(newMem, mem, oldSize);
        }
        private_free(mem);
    }
    return newMem;
}

extern "C" {

RwBool psGetMemoryFunctions(RwMemoryFunctions *functions) {
    InitHeap();

    functions->rwmalloc = private_malloc;
    functions->rwcalloc = private_calloc;
    functions->rwrealloc = private_realloc;
    functions->rwfree = private_free;
    return TRUE;
}

#ifndef VERSION_GUPE8P
void BeginCriticalRegion(void) {
    __begin_critical_region(malloc_pool_access);
    while (s_inCriticalRegion) {
        OSReport("Critical Region [begin critical] Wait\n");
    }
    s_inCriticalRegion = true;
}

void EndCriticalRegion(void) {
    if (!s_inCriticalRegion) {
        OSReport("Critical Region [end critical] Warning ... \n");
    }
    s_inCriticalRegion = false;
    __end_critical_region(malloc_pool_access);
}
#endif

} /* extern "C" */
