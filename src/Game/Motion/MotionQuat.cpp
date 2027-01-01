/* The quaternions of the motion library (the original file name is unknown; the names are
 * inferred). */
#include <cmath>

#include "Game/Motion/MotionQuat.h"

void MotionQuatToMatrix(Matrix34 *matrix, const Quat *quaternion) {
    float x = quaternion->x;
    float y = quaternion->y;
    float z = quaternion->z;
    float w = quaternion->w;
    float base = 2.0f * w * w - 1.0f;

    matrix->m00 = 2.0f * x * x + base;
    matrix->m10 = (x * y + w * z) * 2.0f;
    matrix->m20 = (x * z - w * y) * 2.0f;
    matrix->m01 = (x * y - w * z) * 2.0f;
    matrix->m11 = 2.0f * y * y + base;
    matrix->m21 = (y * z + w * x) * 2.0f;
    matrix->m02 = (x * z + w * y) * 2.0f;
    matrix->m12 = (y * z - w * x) * 2.0f;
    matrix->m22 = 2.0f * z * z + base;
    matrix->m23 = 0.0f;
    matrix->m13 = 0.0f;
    matrix->m03 = 0.0f;
}

void MotionMatrixToQuat(Quat *quaternion, const Matrix34 *matrix) {
    float trace = matrix->m00 + matrix->m11 + matrix->m22 + 1.0f;
    float scale;

    if (trace < 1.0f) {
        /* The sum of the diagonal is negative: start from its largest element. */
        if (matrix->m00 > matrix->m11) {
            if (matrix->m00 > matrix->m22) {
                scale = std::sqrt(matrix->m00 - matrix->m11 - matrix->m22 + 1.0f) * 0.5f;
                quaternion->x = scale;
                scale = 1.0f / (4.0f * scale);
                quaternion->y = (matrix->m10 + matrix->m01) * scale;
                quaternion->z = (matrix->m20 + matrix->m02) * scale;
                quaternion->w = (matrix->m21 - matrix->m12) * scale;
            } else {
                scale = std::sqrt(matrix->m22 - matrix->m00 - matrix->m11 + 1.0f) * 0.5f;
                quaternion->z = scale;
                scale = 1.0f / (4.0f * scale);
                quaternion->x = (matrix->m02 + matrix->m20) * scale;
                quaternion->y = (matrix->m12 + matrix->m21) * scale;
                quaternion->w = (matrix->m10 - matrix->m01) * scale;
            }
        } else if (matrix->m11 > matrix->m22) {
            scale = std::sqrt(matrix->m11 - matrix->m22 - matrix->m00 + 1.0f) * 0.5f;
            quaternion->y = scale;
            scale = 1.0f / (4.0f * scale);
            quaternion->z = (matrix->m21 + matrix->m12) * scale;
            quaternion->x = (matrix->m01 + matrix->m10) * scale;
            quaternion->w = (matrix->m02 - matrix->m20) * scale;
        } else {
            scale = std::sqrt(matrix->m22 - matrix->m00 - matrix->m11 + 1.0f) * 0.5f;
            quaternion->z = scale;
            scale = 1.0f / (4.0f * scale);
            quaternion->x = (matrix->m02 + matrix->m20) * scale;
            quaternion->y = (matrix->m12 + matrix->m21) * scale;
            quaternion->w = (matrix->m10 - matrix->m01) * scale;
        }
    } else {
        trace = std::sqrt(trace);
        scale = 1.0f / (2.0f * trace);
        quaternion->x = (matrix->m21 - matrix->m12) * scale;
        quaternion->y = (matrix->m02 - matrix->m20) * scale;
        quaternion->z = (matrix->m10 - matrix->m01) * scale;
        quaternion->w = trace * 0.5f;
    }
}

int MotionQuatSlerp(Quat *result, const Quat *a, const Quat *b, float t) {
    float ax = a->x;
    float ay = a->y;
    float az = a->z;
    float aw = a->w;
    float bx = b->x;
    float by = b->y;
    float bz = b->z;
    float bw = b->w;
    float dot = ax * bx + ay * by + az * bz + aw * bw;
    float weightB;
    float weightA = 1.0f;

    if (dot < 0.0f) {
        dot = -dot;
        weightA = -weightA;
    }
    if (dot < 0.9999f) {
        float angle = std::acos(dot);
        float inverseSine = 1.0f / std::sin(angle);

        weightB = std::sin((1.0f - t) * angle) * inverseSine;
        weightA = std::sin(t * angle) * inverseSine * weightA;
    } else {
        weightB = 1.0f - t;
        weightA = weightA * t;
    }

    float x = bx * weightB + ax * weightA;
    float y = by * weightB + ay * weightA;
    float z = bz * weightB + az * weightA;
    float w = bw * weightB + aw * weightA;
    result->x = x;
    result->y = y;
    result->z = z;
    result->w = w;
    return 1;
}

/* The linker dropped this function and the next two. The North American Xbox release has them
 * (0x37CDD0, 0x37D060 and 0x37D5F0) among others for splines. Here their constants show them: 0 and
 * 2 stand in front of 1, which the functions above use first. */
int MotionQuatSlerpNoInvert(Quat *result, const Quat *a, const Quat *b, float t) {
    float ax = a->x;
    float ay = a->y;
    float az = a->z;
    float aw = a->w;
    float bx = b->x;
    float by = b->y;
    float bz = b->z;
    float bw = b->w;
    float dot = ax * bx + ay * by + az * bz + aw * bw;
    float weightB;
    float weightA;

    if (dot < 0.9999f) {
        float angle = std::acos(dot);
        float inverseSine = 1.0f / std::sin(angle);

        weightB = std::sin((1.0f - t) * angle) * inverseSine;
        weightA = std::sin(t * angle) * inverseSine;
    } else {
        weightB = 1.0f - t;
        weightA = t;
    }

    float x = bx * weightB + ax * weightA;
    float y = by * weightB + ay * weightA;
    float z = bz * weightB + az * weightA;
    float w = bw * weightB + aw * weightA;
    result->x = x;
    result->y = y;
    result->z = z;
    result->w = w;
    return 1;
}

int MotionQuatSquad(Quat *result, const Quat *a, const Quat *controlA, const Quat *b,
                    const Quat *controlB, float t) {
    Quat ends;
    Quat controls;

    if (!MotionQuatSlerpNoInvert(&ends, a, b, t)) {
        return 0;
    }
    if (!MotionQuatSlerpNoInvert(&controls, controlA, controlB, t)) {
        return 0;
    }
    return MotionQuatSlerpNoInvert(result, &controls, &ends, 2.0f * t * (1.0f - t));
}

void MotionQuatAlign(Quat *quaternion, const Quat *other) {
    float dot = quaternion->x * other->x + quaternion->y * other->y + quaternion->z * other->z +
                quaternion->w * other->w;

    if (dot < 0.0f) {
        quaternion->x = -quaternion->x;
        quaternion->y = -quaternion->y;
        quaternion->z = -quaternion->z;
        quaternion->w = -quaternion->w;
    }
}
