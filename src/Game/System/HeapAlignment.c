/* The alignment of the heap's blocks (USA (GUPE8P) 0x80051AB4..0x80051AC8). Nothing reads it in the
 * GameCube releases, whose heap aligns every block to 0x20 bytes. The PS2 release (SLUS-21261) has
 * the same two functions (0x28EA40 and 0x28EA50) and hands the value to its heap with each
 * allocation (0x28ECA4). The names, also the file's, and the type are inferred. */
#include "Game/System/HeapAlignment.h"

s32 g_heapAlignment = 0x20;

void ResetHeapAlignment(void) {
    g_heapAlignment = 0x20;
}

void SetHeapAlignment(s32 alignment) {
    g_heapAlignment = alignment;
}
