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

    matrix->values[0][0] = 2.0f * x * x + base;
    matrix->values[1][0] = (x * y + w * z) * 2.0f;
    matrix->values[2][0] = (x * z - w * y) * 2.0f;
    matrix->values[0][1] = (x * y - w * z) * 2.0f;
    matrix->values[1][1] = 2.0f * y * y + base;
    matrix->values[2][1] = (y * z + w * x) * 2.0f;
    matrix->values[0][2] = (x * z + w * y) * 2.0f;
    matrix->values[1][2] = (y * z - w * x) * 2.0f;
    matrix->values[2][2] = 2.0f * z * z + base;
    matrix->values[2][3] = 0.0f;
    matrix->values[1][3] = 0.0f;
    matrix->values[0][3] = 0.0f;
}

void MotionMatrixToQuat(Quat *quaternion, const Matrix34 *matrix) {
    const float (*m)[4] = matrix->values;
    float trace = m[0][0] + m[1][1] + m[2][2] + 1.0f;
    float scale;

    if (trace < 1.0f) {
        /* The sum of the diagonal is negative: start from its largest element. */
        if (m[0][0] > m[1][1]) {
            if (m[0][0] > m[2][2]) {
                scale = std::sqrt(m[0][0] - m[1][1] - m[2][2] + 1.0f) * 0.5f;
                quaternion->x = scale;
                scale = 1.0f / (4.0f * scale);
                quaternion->y = (m[1][0] + m[0][1]) * scale;
                quaternion->z = (m[2][0] + m[0][2]) * scale;
                quaternion->w = (m[2][1] - m[1][2]) * scale;
            } else {
                scale = std::sqrt(m[2][2] - m[0][0] - m[1][1] + 1.0f) * 0.5f;
                quaternion->z = scale;
                scale = 1.0f / (4.0f * scale);
                quaternion->x = (m[0][2] + m[2][0]) * scale;
                quaternion->y = (m[1][2] + m[2][1]) * scale;
                quaternion->w = (m[1][0] - m[0][1]) * scale;
            }
        } else if (m[1][1] > m[2][2]) {
            scale = std::sqrt(m[1][1] - m[2][2] - m[0][0] + 1.0f) * 0.5f;
            quaternion->y = scale;
            scale = 1.0f / (4.0f * scale);
            quaternion->z = (m[2][1] + m[1][2]) * scale;
            quaternion->x = (m[0][1] + m[1][0]) * scale;
            quaternion->w = (m[0][2] - m[2][0]) * scale;
        } else {
            scale = std::sqrt(m[2][2] - m[0][0] - m[1][1] + 1.0f) * 0.5f;
            quaternion->z = scale;
            scale = 1.0f / (4.0f * scale);
            quaternion->x = (m[0][2] + m[2][0]) * scale;
            quaternion->y = (m[1][2] + m[2][1]) * scale;
            quaternion->w = (m[1][0] - m[0][1]) * scale;
        }
    } else {
        trace = std::sqrt(trace);
        scale = 1.0f / (2.0f * trace);
        quaternion->x = (m[2][1] - m[1][2]) * scale;
        quaternion->y = (m[0][2] - m[2][0]) * scale;
        quaternion->z = (m[1][0] - m[0][1]) * scale;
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
