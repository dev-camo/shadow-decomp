/* Rotation helpers (file name inferred). The startup routine constructs both zero vectors. */
#include "Game/CSD/csdLoader.h"
#include "Game/SharedConstants.h"
#include "Game/fn_8040_vector_types.h"

Fn8040Vector2 lbl_805E07B0(0.0f, 0.0f);
UnkRotation3 lbl_805E07B8(0.0f, 0.0f, 0.0f);

extern "C" float fn_8040EA40(float value) {
    float integral;
    return Chao::CSD::SplitFloat(&integral, value);
}

float fn_8040E9D8(float angle) {
    float wrapped = 2.0f * lbl_805FAD38 * fn_8040EA40(angle / (2.0f * lbl_805FAD38));
    if (wrapped < 0.0f) {
        wrapped += 2.0f * lbl_805FAD38;
    }
    return wrapped;
}

float fn_8040E99C(float angle) {
    float wrapped = fn_8040E9D8(angle);
    if (wrapped > lbl_805FAD38) {
        wrapped -= 2.0f * lbl_805FAD38;
    }
    return wrapped;
}

void fn_8040E988(Fn8040Vector2 *vector) {
    vector->x = vector->y = 0.0f;
}

void fn_8040E970(UnkRotation3 *vector) {
    vector->x = vector->y = vector->z = 0.0f;
}
