#ifndef GAME_FN_80051A94_H
#define GAME_FN_80051A94_H

#include <dolphin/types.h>

struct RwCamera;

extern "C" {
/* Passes camera, 0 and 0 to RwCameraShowRaster through fn_800513B4 (behaviour from its body). */
void fn_800519F0(RwCamera *camera);
/* Returns OSTicksToMicroseconds(OSGetTime()), through fn_80051328 (behaviour from its body). */
s64 fn_80051A94(void);
}

#endif
