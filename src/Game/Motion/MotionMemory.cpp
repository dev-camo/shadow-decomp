/* The memory of the motion library (the original file name is unknown; the names are inferred). */
#include <cstdlib>

#include "Game/Motion/MotionMemory.h"

static MotionAllocateHook s_allocateHook;
static MotionAllocateClearedHook s_allocateClearedHook;
static MotionReleaseHook s_releaseHook;

/* The linker dropped this function, but its hook is still set. The North American Xbox release has
 * it at 0x369AF0. */
void *MotionMalloc(unsigned long size) {
    if (s_allocateHook) {
        return s_allocateHook(size);
    }
    return std::malloc(size);
}

void *MotionCalloc(unsigned long count, unsigned long size) {
    if (s_allocateClearedHook) {
        return s_allocateClearedHook(count, size);
    }
    return std::calloc(count, size);
}

void MotionFree(void *block) {
    if (s_releaseHook) {
        s_releaseHook(block);
    } else {
        std::free(block);
    }
}

void MotionSetAllocatorHooks(MotionAllocateHook allocate, MotionAllocateClearedHook allocateCleared,
                             MotionReleaseHook release) {
    s_allocateHook = allocate;
    s_allocateClearedHook = allocateCleared;
    s_releaseHook = release;
}
