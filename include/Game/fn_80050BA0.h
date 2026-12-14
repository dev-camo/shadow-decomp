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

#ifdef __cplusplus
}
#endif

#endif
