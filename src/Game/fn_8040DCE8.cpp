#include "Game/fn_8040DB6C.h"

void fn_8040DCE8(Fn8040DD24State *state) {
    state->flags = state->field_0x4 = state->field_0x8 = state->field_0xC = 0;
    state->field_0x10.x = state->field_0x10.y = 0.0f;
    state->field_0x10.raw[0] = state->field_0x10.raw[1] = 0;
    state->field_0x1C.x = state->field_0x1C.y = 0.0f;
    state->field_0x1C.raw[0] = state->field_0x1C.raw[1] = 0;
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
