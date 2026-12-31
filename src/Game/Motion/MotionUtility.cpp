/* Functions for the matrices of motions (file name inferred). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Motion/MotionUtility.h"
#include "Game/Math/SafeAcos.h"

#include <cmath>

#include "Game/Math/AngleConversion.h"
#include "Game/Math/SharedConstants.h"
#include "rw/rwcore.h"

static float GetTriangleAngle(float a, float b, float c, int flip);
static float AimMatrixAt(Matrix34 *out, const Vector3 *target, const Matrix34 *frame, bool flip);

void RwMatrixToMotionMatrix(Matrix34 *motionMatrix, const RwMatrix *rwMatrix) {
    motionMatrix->values[0][0] = rwMatrix->right.x;
    motionMatrix->values[1][0] = rwMatrix->right.y;
    motionMatrix->values[2][0] = rwMatrix->right.z;
    motionMatrix->values[0][1] = rwMatrix->up.x;
    motionMatrix->values[1][1] = rwMatrix->up.y;
    motionMatrix->values[2][1] = rwMatrix->up.z;
    motionMatrix->values[0][2] = rwMatrix->at.x;
    motionMatrix->values[1][2] = rwMatrix->at.y;
    motionMatrix->values[2][2] = rwMatrix->at.z;
    motionMatrix->values[0][3] = rwMatrix->pos.x;
    motionMatrix->values[1][3] = rwMatrix->pos.y;
    motionMatrix->values[2][3] = rwMatrix->pos.z;
}

void Matrix34ToMotionMatrix(Matrix34 *motionMatrix, const Matrix34 *matrix) {
    *motionMatrix = *matrix;
}

void MotionMatrixToRwMatrix(RwMatrix *rwMatrix, const Matrix34 *motionMatrix) {
    rwMatrix->right.x = motionMatrix->values[0][0];
    rwMatrix->right.y = motionMatrix->values[1][0];
    rwMatrix->right.z = motionMatrix->values[2][0];
    rwMatrix->up.x = motionMatrix->values[0][1];
    rwMatrix->up.y = motionMatrix->values[1][1];
    rwMatrix->up.z = motionMatrix->values[2][1];
    rwMatrix->at.x = motionMatrix->values[0][2];
    rwMatrix->at.y = motionMatrix->values[1][2];
    rwMatrix->at.z = motionMatrix->values[2][2];
    rwMatrix->pos.x = motionMatrix->values[0][3];
    rwMatrix->pos.y = motionMatrix->values[1][3];
    rwMatrix->pos.z = motionMatrix->values[2][3];
}

void MotionMatrixToMatrix34(Matrix34 *matrix, const Matrix34 *motionMatrix) {
    *matrix = *motionMatrix;
}

void MotionVectorToVector3(Vector3 *vector, const Vector3 *motionVector) {
    *vector = *motionVector;
}

/* Returns the angle between the sides a and b of a triangle whose third side is c, or, with flip,
 * that angle less pi: the turn from the direction of one side to that of the next (name inferred).
 * The product a * b must not be 0. */
static float GetTriangleAngle(float a, float b, float c, int flip) {
    float aSq = a * a;
    float bSq = b * b;
    float cSq = c * c;
    float cosAngle = (aSq + bSq - cSq) / (2.0f * (a * b));
    if (cosAngle > 1.0f) {
        cosAngle = 1.0f;
    } else if (cosAngle < -1.0f) {
        cosAngle = -1.0f;
    }
    float sinAngle = std::sqrt(1.0f - cosAngle * cosAngle);
    if (flip != 0) {
        sinAngle = -sinAngle;
        cosAngle = -cosAngle;
    }
    return std::atan2(sinAngle, cosAngle);
}

/* Sets *out to *frame, turned so that its z axis points to target or, with flip, away from it, and
 * returns the distance (name inferred). When the distance is smaller than 0.0001f, it returns 0.0f
 * and does not write *out. */
static float AimMatrixAt(Matrix34 *out, const Vector3 *target, const Matrix34 *frame, bool flip) {
    Vector3 origin;
    origin.x = frame->values[0][3];
    origin.y = frame->values[1][3];
    origin.z = frame->values[2][3];

    Vector3 diff;
    diff = *target - origin;

    diff = frame->Transposed().TransformDirection(diff);
    if (flip) {
        diff = -diff;
    }

    float ySq = diff.y * diff.y;
    float xSq = diff.x * diff.x;
    float zSq = diff.z * diff.z;
    float dist = std::sqrt(zSq + (xSq + ySq));
    if (dist < 0.0001f) {
        return 0.0f;
    }

    *out = *frame;
    out->RotateX(std::atan2(-diff.y, diff.z));
    float yz = std::sqrt(ySq + zSq);
    out->RotateY(std::atan2(diff.x, yz));
    return dist;
}

float SolveThreeJointIK(Matrix34 *first, Matrix34 *second, Matrix34 *third, float length0,
                        float length1, float length2, const Vector3 *target, const Matrix34 *frame,
                        bool bendPositive) {
    float dist = AimMatrixAt(first, target, frame, false);
    if (dist < 0.0001f) {
        return 0.0f;
    }
    if (dist > length2 + (length0 + length1)) {
        *second = *first;
        second->Translate(0.0f, 0.0f, length0);
        *third = *second;
        third->Translate(0.0f, 0.0f, length1);
        return dist;
    }

    float a = 4.0f * length0 * length2;
    float b = length1 * (length0 + length2);
    float c = (length2 - length0) * (length2 - length0);
    c += length1 * length1 - dist * dist;
    float disc = b * b - a * c;
    if (disc < 0.0f) {
        return 0.0f;
    }

    float cosTheta = (std::sqrt(disc) - b) / a;
    float theta = SafeAcos(cosTheta);
    float alpha = std::atan(((length2 - length0) * std::sin(theta)) /
                            (cosTheta * (length0 + length2) + length1));
    first->RotateX(bendPositive ? (alpha + theta) : -(alpha + theta));

    *second = *first;
    second->Translate(0.0f, 0.0f, length0);
    second->RotateX(bendPositive ? -theta : theta);

    *third = *second;
    third->Translate(0.0f, 0.0f, length1);
    third->RotateX(bendPositive ? -theta : theta);
    return dist;
}

float SolveTwoJointIK(Matrix34 *first, Matrix34 *second, float length0, float length1,
                      const Vector3 &target, const Matrix34 *frame) {
    float dist = AimMatrixAt(first, &target, frame, false);
    if (dist < 0.0001f) {
        return 0.0f;
    }
    first->RotateX(GetTriangleAngle(length0, dist, length1, 0));
    *second = *first;
    second->Translate(0.0f, 0.0f, length0);
    second->RotateX(GetTriangleAngle(length0, length1, dist, 1));
    return dist;
}

float SolveThreeJointIKNegative(Matrix34 *first, Matrix34 *second, Matrix34 *third, float length0,
                                float length1, float length2, const Vector3 *target,
                                const Matrix34 *frame) {
    return SolveThreeJointIK(first, second, third, length0, length1, length2, target, frame, false);
}

float SolveThreeJointIKReversed(Matrix34 *first, Matrix34 *second, Matrix34 *third, float length0,
                                float length1, float length2, const Vector3 *target,
                                const Matrix34 *frame) {
    float dist = AimMatrixAt(first, target, frame, true);
    if (dist < 0.0001f) {
        return 0.0f;
    }
    if (dist > length2 + (length0 + length1)) {
        *second = *first;
        second->Translate(0.0f, 0.0f, -length0);
        *third = *second;
        third->Translate(0.0f, 0.0f, -length1);
        return dist;
    }

    float a = 4.0f * length0 * length2;
    float b = length1 * (length0 + length2);
    float c = (length2 - length0) * (length2 - length0);
    c += length1 * length1 - dist * dist;
    float disc = b * b - a * c;
    if (disc < 0.0f) {
        return 0.0f;
    }

    float cosTheta = (std::sqrt(disc) - b) / a;
    float theta = SafeAcos(cosTheta);
    float alpha = std::atan(((length2 - length0) * std::sin(theta)) /
                            (cosTheta * (length0 + length2) + length1));
    first->RotateX(alpha + theta);

    *second = *first;
    second->Translate(0.0f, 0.0f, -length0);
    second->RotateX(-theta);

    *third = *second;
    third->Translate(0.0f, 0.0f, -length1);
    third->RotateX(-theta);
    return dist;
}
