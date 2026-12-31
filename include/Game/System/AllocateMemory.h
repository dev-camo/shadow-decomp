#ifndef GAME_SYSTEM_ALLOCATEMEMORY_H
#define GAME_SYSTEM_ALLOCATEMEMORY_H

#include <cstddef>
#include <dolphin/types.h>

/* The heap that a block comes from. The PS2 release (SLUS-21261) has three and prints their names
 * when it creates them (0x290110): "Global", "Event" and "Etc". It passes the heap as one byte
 * (0x46CA00), so it is an enumeration. The GameCube releases have one heap and ignore the value.
 * The names here follow the printed ones (inferred). */
enum MemoryHeap { HEAP_GLOBAL, HEAP_EVENT, HEAP_ETC };

/* The names of these functions and of their file are inferred. */

/* Return a block of size bytes, or of count elements of size bytes that are set to zero, or null
 * when there is no memory for it. */
void *AllocateMemory(size_t size, MemoryHeap heap);
void *AllocateClearedMemory(size_t count, size_t size, MemoryHeap heap);
/* Frees a block that one of the two has returned. */
void FreeMemory(void *memory);

/* Set the alignment for the blocks that are allocated from now on, and set it back to 32 bytes. The
 * GameCube releases store it (HeapAlignment.c), but nothing reads it. */
void SetMemoryAlignment(s32 alignment);
void ResetMemoryAlignment();

#endif
