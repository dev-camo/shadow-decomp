/* The functions of Angle2 and Angle3, one zero value of each and angles wrapped by whole turns
 * (file name inferred from the types). The startup routine constructs both zero values. */
#include "Game/Math/SharedConstants.h"
#include "Game/Math/Geometry.h"
#include <cmath>

const Angle2 g_zeroRotation2;
const Angle3 g_zeroRotation;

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

void Angle2::Clear() {
    x = y = 0.0f;
}

void Angle3::Clear() {
    x = y = z = 0.0f;
}
