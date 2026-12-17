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
