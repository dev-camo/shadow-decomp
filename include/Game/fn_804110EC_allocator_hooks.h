#ifndef GAME_FN_804110EC_ALLOCATOR_HOOKS_H
#define GAME_FN_804110EC_ALLOCATOR_HOOKS_H

/* Replaceable memory functions at 0x804110EC-0x8041116C. The loader of the bones at 0x80410630 and
 * the other library code up to 0x8042166C allocate and free through them. The original names are
 * unknown; the names and descriptions are inferred from the code. */

/* The first hook (inferred signature): the game installs wrappers that pass their argument to the
 * allocator AllocateMemory, which CharCommand's operator new calls with the size. Nothing in the
 * game reads the installed hook. */
typedef void *(*AllocateHook)(unsigned long size);
/* Used by MotionCalloc in place of calloc. */
typedef void *(*AllocateClearedHook)(unsigned long count, unsigned long size);
/* Used by MotionFree in place of free. */
typedef void (*ReleaseHook)(void *block);

#ifdef __cplusplus
extern "C" {
#endif

/* Installs the hooks; a null hook leaves the standard function in use. */
void MotionSetAllocatorHooks(AllocateHook allocate, AllocateClearedHook allocateCleared,
                             ReleaseHook release);
/* free through the installed hook. */
void MotionFree(void *block);
/* calloc through the installed hook. */
void *MotionCalloc(unsigned long count, unsigned long size);

#ifdef __cplusplus
}
#endif

#endif
