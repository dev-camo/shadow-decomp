/* Two-function unit holding a single 4-byte .sdata integer initialized to 0x20 (USA (GUPE8P)
 * 0x80051AB4..0x80051AC8; original file name unknown). */
#include <dolphin/types.h>

s32 lbl_805E39C8 = 0x20;

void fn_80051AB4(void) {
    lbl_805E39C8 = 0x20;
}

void fn_80051AC0(s32 value) {
    lbl_805E39C8 = value;
}
