/* Zero rotations, and angles wrapped by whole turns (the original file name is unknown). The
 * startup routine constructs both zero rotations. */
#include "Game/SharedConstants.h"
#include "Game/fn_8040_vector_types.h"
#include <cmath>

UnkRotation2 g_zeroRotation2;
UnkRotation3 g_zeroRotation;

static float GetFractionalPart(float value) {
    float integral;
    return modff(value, &integral);
}

float NormalizeAnglePositive(float angle) {
    float wrapped = 2.0f * g_pi * GetFractionalPart(angle / (2.0f * g_pi));
    if (wrapped < 0.0f) {
        wrapped += 2.0f * g_pi;
    }
    return wrapped;
}

float NormalizeAngle(float angle) {
    float wrapped = NormalizeAnglePositive(angle);
    if (wrapped > g_pi) {
        wrapped -= 2.0f * g_pi;
    }
    return wrapped;
}

void UnkRotation2::Clear() {
    x = y = 0.0f;
}

void UnkRotation3::Clear() {
    x = y = z = 0.0f;
}
