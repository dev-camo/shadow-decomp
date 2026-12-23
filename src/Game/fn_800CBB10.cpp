/* The game state lbl_8057D6A0 and the function that sets it up. File name from that function; the
 * original name is unknown. */
#include "Game/UnkGlobal_8057D6A0.h"
#include "Game/fn_802062FC.h"
#include "Game/fn_80305AD8.h"

UnkGlobal_8057D6A0 lbl_8057D6A0;

extern "C" void fn_800CBB10(UnkGlobal_8057D6A0 *global) {
    global->field_0x8 = 1;
    global->field_0x9 = 1;
    global->field_0xA = 1;
    fn_800CBA58(&global->field_0x38);
    global->field_0xC.Init();
    fn_8027DE0C(&global->field_0x60);
    fn_80305AD8(&global->field_0x7C);
    fn_80305B34(&global->field_0x78);
    global->field_0x7F = 1;
    global->field_0x80 = 1;
    global->field_0x81 = 0;
    global->field_0x82 = 0;
    fn_8033709C(&global->field_0x88);
    global->field_0x148.Init();
    fn_80206354(&global->field_0xCC);
    fn_80203890(&global->field_0xA8);
}
