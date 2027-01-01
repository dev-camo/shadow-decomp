/* The game's functions for allocating memory: three call the memory functions that RenderWare uses
 * (MemoryFunctions.cpp), and two set the heap's alignment (HeapAlignment.c). USA (GUPE8P) .text
 * 0x80049AF4..0x80049BC0. The file name is inferred from the contents and the link order: most
 * files of this folder are linked in alphabetical order, and this one stands between
 * MatrixUtility.cpp and MessageDisp.cpp. Definitions are in reverse address order because the C++
 * compiler emits them in reverse definition order. */
#include "Game/System/Memory.h"
#include "Game/System/HeapAlignment.h"
#include "rw/rwcore.h"

void *AllocateMemory(size_t size, MemoryHeap heap) {
    return RwMalloc(size, heap + 0x32);
}

void *AllocateClearedMemory(size_t count, size_t size, MemoryHeap heap) {
    return RwCalloc(count, size, heap + 0x28);
}

void FreeMemory(void *memory) {
    RwFree(memory);
}

void SetMemoryAlignment(s32 alignment) {
    SetHeapAlignment(alignment);
}

void ResetMemoryAlignment() {
    ResetHeapAlignment();
}
