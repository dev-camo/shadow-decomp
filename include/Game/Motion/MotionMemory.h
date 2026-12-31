#ifndef GAME_MOTION_MOTIONMEMORY_H
#define GAME_MOTION_MOTIONMEMORY_H

/* The memory of the motion library (MotionMemory.cpp). All names here are inferred. */

extern "C" {

typedef void *(*MotionAllocateHook)(unsigned long size);
typedef void *(*MotionAllocateClearedHook)(unsigned long count, unsigned long size);
typedef void (*MotionReleaseHook)(void *block);

/* Sets the functions that the library calls in place of malloc, calloc and free; 0 stands for these
 * three. */
void MotionSetAllocatorHooks(MotionAllocateHook allocate, MotionAllocateClearedHook allocateCleared,
                             MotionReleaseHook release);

void *MotionMalloc(unsigned long size);
void *MotionCalloc(unsigned long count, unsigned long size);
void MotionFree(void *block);
}

#endif
