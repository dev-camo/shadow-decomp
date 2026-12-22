/* Two-component vector arithmetic (behaviour inferred; original names and filename unknown). */
#include "Game/fn_8040CBF8.h"

extern "C" {
Vector2 fn_8040CBF8(const Vector2 *left, const Vector2 *right) {
    return Vector2(left->x - right->x, left->y - right->y);
}

Vector2 fn_8040CC1C(const Vector2 *vector, float factor) {
    return Vector2(vector->x * factor, vector->y * factor);
}

Vector2 fn_8040CC38(const Vector2 *left, const Vector2 *right) {
    return Vector2(left->x + right->x, left->y + right->y);
}
}
