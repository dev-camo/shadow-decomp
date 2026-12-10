/* Two-component vector arithmetic (behaviour inferred; original names and filename unknown). */
#include "Game/fn_8040CBF8.h"

extern "C" {
Fn8040Vector2 fn_8040CBF8(const Fn8040Vector2 *left, const Fn8040Vector2 *right) {
    return Fn8040Vector2(left->x - right->x, left->y - right->y);
}

Fn8040Vector2 fn_8040CC1C(const Fn8040Vector2 *vector, float factor) {
    return Fn8040Vector2(vector->x * factor, vector->y * factor);
}

Fn8040Vector2 fn_8040CC38(const Fn8040Vector2 *left, const Fn8040Vector2 *right) {
    return Fn8040Vector2(left->x + right->x, left->y + right->y);
}
}
