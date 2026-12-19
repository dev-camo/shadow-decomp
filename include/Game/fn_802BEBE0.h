#ifndef GAME_FN_802BEBE0_H
#define GAME_FN_802BEBE0_H

#include <dolphin/types.h>

extern "C" {
/* Stores value (or -1 while the byte at 0xB1 or 0xB2 of lbl_8057D6A0 is set) at 0x30 of the
 * object that the pointer at USA 0x805F0548 holds, when there is one, and updates that object's
 * flags (behaviour from its body; what the value and the object are is unknown). */
void fn_802BEBE0(int value);
}

#endif
