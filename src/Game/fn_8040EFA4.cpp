/* Interpolation helpers for matrices, rotation vectors, positions and angles (the unit's original
 * file name is unknown). Function names stay fn_ placeholders; descriptions of behaviour are
 * inferred from the code. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/fn_8040_vector_types.h"

extern "C" {

/* Interpolates from one angle towards another by t, along the shorter way round: the difference
 * is wrapped into the range -pi to pi by fn_8040E99C (behaviour inferred). */
float fn_8040F314(float from, float to, float t) {
    float difference = fn_8040E99C(to - from);
    return from + difference * t;
}

/* Interpolates a position from one vector to another by t (0 to 1). */
Vector3 fn_8040F268(const Vector3 *from, const Vector3 *to, float t) {
    if (t <= 0.0f) {
        return *from;
    } else if (t >= 1.0f) {
        return *to;
    } else {
        return *from + (*to - *from) * t;
    }
}

/* Interpolates a rotation vector from one to another by t (0 to 1), through quaternions of the
 * given order. */
UnkRotation3 fn_8040F16C(const UnkRotation3 *from, const UnkRotation3 *to, RotateOrder order,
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

/* Interpolates a rotation matrix from one to another by t (0 to 1): the rotations through
 * quaternions, the translations linearly. */
Matrix34 fn_8040EFA4(const Matrix34 *from, const Matrix34 *to, float t) {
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
}
