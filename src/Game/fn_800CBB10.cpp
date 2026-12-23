/* The game state lbl_8057D6A0 and the functions that set it up. File name from the first of them;
 * the original name is unknown. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_802062FC.h"
#include "Game/fn_80305AD8.h"

UnkGlobal_8057D6A0 lbl_8057D6A0;

extern "C" {

void fn_800CBBFC(u8 *dst, int value, u32 count) {
    while (count != 0) {
        *dst = value;
        dst++;
        count--;
    }
}

void fn_800CBBD0(UnkRecord_80203A10 *record) {
    record->field_0x4 = 1;
    record->field_0x8 = 0;
    record->field_0x24 = 1.0f;
    record->field_0x10 = 1.0f;
    record->field_0x18 = 1.0f;
    record->field_0x28 = 3;
}

void fn_800CBBA8(UnkDisplayFlags_800CBBA8 *flags) {
    fn_800CBBFC(flags->field_0x0, 0, sizeof(flags->field_0x0));
}

void fn_800CBB10(UnkGlobal_8057D6A0 *global) {
    global->field_0x8 = 1;
    global->field_0x9 = 1;
    global->field_0xA = 1;
    fn_800CBA58(&global->field_0x38);
    fn_800CBBD0(&global->field_0xC);
    fn_8027DE0C(&global->field_0x60);
    fn_80305AD8(&global->field_0x7C);
    fn_80305B34(&global->field_0x78);
    global->field_0x7F = 1;
    global->field_0x80 = 1;
    global->field_0x81 = 0;
    global->field_0x82 = 0;
    fn_8033709C(&global->field_0x88);
    fn_800CBBA8(&global->field_0x148);
    fn_80206354(&global->field_0xCC);
    fn_80203890(&global->field_0xA8);
}

} // extern "C"
