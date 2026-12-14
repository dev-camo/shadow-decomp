/* Two-function unit holding a single 4-byte .sdata integer initialized to 0x20 (USA (GUPE8P)
 * 0x80051AB4..0x80051AC8; original file name unknown). The s32 types are inferred from the 32-bit
 * stores; nothing in the DOL reads lbl_805E39C8, and the only callers are the wrappers fn_80049AF4
 * and fn_80049B14 in Game/fn_80049AF4.cpp. */
#include "Game/fn_80051AB4.h"

s32 lbl_805E39C8 = 0x20;

void fn_80051AB4(void) {
    lbl_805E39C8 = 0x20;
}

void fn_80051AC0(s32 value) {
    lbl_805E39C8 = value;
}
