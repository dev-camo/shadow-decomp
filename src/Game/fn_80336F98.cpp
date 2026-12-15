/* The operations on the clock record at 0x88 of lbl_8057D6A0. The file's name is a placeholder
 * (its first function's address). */
#include "Game/UnkGlobal_8057D6A0.h"

/* Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

void fn_8033709C(UnkRecord_80336FF8 *clock) {
    clock->field_0x0 = 0;
    clock->field_0x4 = 0;
    clock->field_0x8 = 0;
    clock->field_0xC = 0.0f;
    clock->field_0x10 = 0.0f;
    clock->field_0x14 = 0.0f;
    clock->field_0x18 = 0.0f;
    clock->field_0x1C = 0.0f;
}

void fn_80336FF8(UnkRecord_80336FF8 *clock, u8 paused) {
    clock->field_0x0++;
    if (!paused) {
        clock->field_0x4++;
        clock->field_0x8++;
    }

    /* The global's frame time; field_0xC holds while field_0x20 of field_0xA8 is set. */
    if (!lbl_8057D6A0.field_0xA8.field_0x20) {
        clock->field_0xC += lbl_8057D6A0.field_0xC.field_0x14;
    }
    clock->field_0x10 += lbl_8057D6A0.field_0xC.field_0x14;

    if (clock->field_0x14 > 0.0f) {
        clock->field_0x18 = clock->field_0x14 - clock->field_0xC;
        if (clock->field_0x18 < 0.0f) {
            clock->field_0x18 = 0.0f;
        }
    } else {
        clock->field_0x18 = -1.0f;
    }
}

void fn_80336FE4(UnkRecord_80336FF8 *clock) {
    clock->field_0x8 = 0;
    clock->field_0xC = 0.0f;
}

void fn_80336FD0(UnkRecord_80336FF8 *clock) {
    clock->field_0x14 = 0.0f;
    clock->field_0x18 = 0.0f;
    clock->field_0x1C = 0.0f;
}

void fn_80336FC0(UnkRecord_80336FF8 *clock, float duration) {
    clock->field_0x14 = duration;
    clock->field_0x18 = duration;
    clock->field_0x1C = duration;
}

void fn_80336FB4(UnkRecord_80336FF8 *clock) {
    clock->field_0x1C = clock->field_0x18;
}

void fn_80336F98(UnkRecord_80336FF8 *clock) {
    clock->field_0x14 = clock->field_0xC + clock->field_0x1C;
    clock->field_0x18 = clock->field_0x1C;
}
