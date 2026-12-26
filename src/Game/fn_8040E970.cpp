/* Zero rotations, and angles wrapped by whole turns (the original file name is unknown). The
 * startup routine constructs both zero rotations. */
#include "Game/SharedConstants.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>

UnkRotation2 lbl_805E07B0;
UnkRotation3 lbl_805E07B8;

static float GetFractionalPart(float value) {
    float integral;
    return modff(value, &integral);
}

float NormalizeAnglePositive(float angle) {
    float wrapped = 2.0f * lbl_805FAD38 * GetFractionalPart(angle / (2.0f * lbl_805FAD38));
    if (wrapped < 0.0f) {
        wrapped += 2.0f * lbl_805FAD38;
    }
    return wrapped;
}

float NormalizeAngle(float angle) {
    float wrapped = NormalizeAnglePositive(angle);
    if (wrapped > lbl_805FAD38) {
        wrapped -= 2.0f * lbl_805FAD38;
    }
    return wrapped;
}

void UnkRotation2::Clear() {
    x = y = 0.0f;
}

void UnkRotation3::Clear() {
    x = y = z = 0.0f;
}
