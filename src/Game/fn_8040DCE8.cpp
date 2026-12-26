#include "Game/fn_8040DB6C.h"

void Fn8040DD24State::Reset() {
    flags = field_0x4 = field_0x8 = field_0xC = 0;
    field_0x10.x = field_0x10.y = 0.0f;
    field_0x10.raw[0] = field_0x10.raw[1] = 0;
    field_0x1C.x = field_0x1C.y = 0.0f;
    field_0x1C.raw[0] = field_0x1C.raw[1] = 0;
}

Fn8040DD24State::Fn8040DD24State() {
    flags = 0;
    field_0x4 = 0;
    field_0x8 = 0;
    field_0xC = 0;
    field_0x10.x = 0.0f;
    field_0x10.y = 0.0f;
    field_0x10.raw[0] = 0;
    field_0x10.raw[1] = 0;
    field_0x1C.x = 0.0f;
    field_0x1C.y = 0.0f;
    field_0x1C.raw[0] = 0;
    field_0x1C.raw[1] = 0;
}
