/* Replaceable memory functions (the original file name is unknown; the names are inferred from the
 * code): the game can install its own allocation and release functions, and the library code at
 * 0x80410630-0x8042166C allocates and frees through them. */
#include <stdlib.h>

#include "Game/fn_804110EC_allocator_hooks.h"

/* The uninitialised globals are laid out last-defined first, so they are listed from the highest
 * address down. */
ReleaseHook g_motionReleaseHook;
AllocateClearedHook g_motionAllocateClearedHook;
AllocateHook g_motionAllocateHook;

void MotionSetAllocatorHooks(AllocateHook allocate, AllocateClearedHook allocateCleared,
                             ReleaseHook release) {
    g_motionAllocateHook = allocate;
    g_motionAllocateClearedHook = allocateCleared;
    g_motionReleaseHook = release;
}

void MotionFree(void *block) {
    if (g_motionReleaseHook != 0) {
        g_motionReleaseHook(block);
    } else {
        free(block);
    }
}

void *MotionCalloc(unsigned long count, unsigned long size) {
    if (g_motionAllocateClearedHook != 0) {
        return g_motionAllocateClearedHook(count, size);
    }
    return calloc(count, size);
}
