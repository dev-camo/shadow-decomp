/* Interpolation of matrices, rotations, positions and angles (the original file name is unknown).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/fn_8040_vector_types.h"

float LerpAngle(float from, float to, float t) {
    float difference = NormalizeAngle(to - from);
    return from + difference * t;
}

Vector3 LerpVector(const Vector3 *from, const Vector3 *to, float t) {
    if (t <= 0.0f) {
        return *from;
    } else if (t >= 1.0f) {
        return *to;
    } else {
        return *from + (*to - *from) * t;
    }
}

UnkRotation3 SlerpRotation(const UnkRotation3 *from, const UnkRotation3 *to, RotateOrder order,
                           float t) {
    if (t <= 0.0f) {
        return *from;
    }
    if (t >= 1.0f) {
        return *to;
    }

    Quat fromRotation(RotationToQuat(from, order));
    Quat toRotation(RotationToQuat(to, order));

    return QuatToRotation(Quat::Slerp(fromRotation, toRotation, t), order);
}

Matrix34 SlerpMatrix(const Matrix34 *from, const Matrix34 *to, float t) {
    if (t <= 0.0f) {
        return *from;
    } else if (t >= 1.0f) {
        return *to;
    } else {
        Matrix34 interpolated;
        Quat fromRotation(Quat::FromMatrix(*from));
        Quat toRotation(Quat::FromMatrix(*to));

        interpolated = Matrix34::Rotation(Quat::Slerp(fromRotation, toRotation, t));

        float fromWeight = 1.0f - t;
        interpolated.At(0, 3) = fromWeight * from->At(0, 3) + t * to->At(0, 3);
        interpolated.At(1, 3) = fromWeight * from->At(1, 3) + t * to->At(1, 3);
        interpolated.At(2, 3) = fromWeight * from->At(2, 3) + t * to->At(2, 3);
        return interpolated;
    }
}
