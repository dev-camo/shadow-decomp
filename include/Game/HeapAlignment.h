#ifndef GAME_HEAPALIGNMENT_H
#define GAME_HEAPALIGNMENT_H

#include <dolphin/types.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Set g_heapAlignment (Game/HeapAlignment.c) to its default, 0x20, and to alignment. */
void ResetHeapAlignment(void);
void SetHeapAlignment(s32 alignment);

#ifdef __cplusplus
}
#endif

#endif /* GAME_HEAPALIGNMENT_H */
