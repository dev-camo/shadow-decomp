#include "Game/DebugDisp.h"

UnkDebugColor_802E0E84::UnkDebugColor_802E0E84(u8 b1, u8 b2, u8 b3)
    : field_0x0(0xFF), field_0x1(b1), field_0x2(b2), field_0x3(b3) {}

UnkDebugColor_802E0E84::UnkDebugColor_802E0E84(u8 b0, u8 b1, u8 b2, u8 b3)
    : field_0x0(b0), field_0x1(b1), field_0x2(b2), field_0x3(b3) {}

void fn_8040D254(UnkDebugColor_802E0E84 *color, const UnkDebugColor_802E0E84 &amount) {
    const int alpha = color->field_0x0 - amount.field_0x0;
    color->field_0x0 = alpha <= 0 ? 0 : alpha;
    const int red = color->field_0x1 - amount.field_0x1;
    color->field_0x1 = red <= 0 ? 0 : red;
    const int green = color->field_0x2 - amount.field_0x2;
    color->field_0x2 = green <= 0 ? 0 : green;
    const int blue = color->field_0x3 - amount.field_0x3;
    color->field_0x3 = blue <= 0 ? 0 : blue;
}

/* All ten colours have full alpha. The descriptive names are inferred from their RGB bytes. */
UnkDebugColor_802E0E84 lbl_805F1360(0x00, 0x00, 0x00);
UnkDebugColor_802E0E84 g_debugColorBlue(0x00, 0x00, 0xFF);
UnkDebugColor_802E0E84 g_debugColorCyan(0x00, 0xFF, 0xFF);
UnkDebugColor_802E0E84 g_debugColorGray(0x80, 0x80, 0x80);
UnkDebugColor_802E0E84 lbl_805F1370(0x00, 0xFF, 0x00);
UnkDebugColor_802E0E84 g_debugColorLightGray(0xC8, 0xC8, 0xC8);
UnkDebugColor_802E0E84 lbl_805F1378(0xFF, 0x00, 0xFF);
UnkDebugColor_802E0E84 lbl_805F137C(0xFF, 0x00, 0x00);
UnkDebugColor_802E0E84 g_debugColorWhite(0xFF, 0xFF, 0xFF);
UnkDebugColor_802E0E84 g_debugColorYellow(0xFF, 0xFF, 0x00);
