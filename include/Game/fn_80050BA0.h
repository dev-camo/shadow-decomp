#ifndef GAME_FN_80050BA0_H
#define GAME_FN_80050BA0_H

#include "rw/rwcore.h"

#ifdef __cplusplus
extern "C" {
#endif

int fn_80050BA0(RwMemoryFunctions *memFuncs);
void *fn_80050C44(void *mem, RwUInt32 newSize, RwUInt32 hint);
void *fn_80050D7C(RwUInt32 count, RwUInt32 size, RwUInt32 hint);
void *fn_80050DFC(RwUInt32 size, RwUInt32 hint);
void fn_80050E64(void *mem);
#ifndef VERSION_GUPE8P
/* Japan/PAL: waits until the guard byte is clear (reporting each pass through OSReport), then sets
 * it and enters critical region 1. */
void fn_80050C40(void);
/* Japan/PAL: reports if the guard byte is already clear, clears it, and leaves critical region 1. */
void fn_80050BF8(void);
#endif

#ifdef __cplusplus
}
#endif

#endif
