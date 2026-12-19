#ifndef GAME_FN_80177CF8_H
#define GAME_FN_80177CF8_H

#include <dolphin/types.h>

extern "C" {
/* Returns the current StageManager's byte at 0x14, or 0 when there is no current StageManager
 * (behaviour from its body; what the byte means is unknown). The BKTankController::Controller
 * task waits until it is 1. */
u8 fn_80177CF8(void);
}

#endif
