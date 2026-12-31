#ifndef GAME_MOTION_MOTIONMEMORY_H
#define GAME_MOTION_MOTIONMEMORY_H

#include <cstddef>

/* The memory of the motion library (MotionMemory.cpp). All names here are inferred. */

extern "C" {

typedef void *(*MotionAllocateHook)(size_t size);
typedef void *(*MotionAllocateClearedHook)(size_t count, size_t size);
typedef void (*MotionReleaseHook)(void *block);

/* Sets the functions that the library calls in place of malloc, calloc and free; 0 stands for these
 * three. */
void MotionSetAllocatorHooks(MotionAllocateHook allocate, MotionAllocateClearedHook allocateCleared,
                             MotionReleaseHook release);

void *MotionMalloc(size_t size);
void *MotionCalloc(size_t count, size_t size);
void MotionFree(void *block);
}

#endif
