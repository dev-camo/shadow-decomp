/* The matrices of the motion library (the original file name is unknown; the names are inferred).
 * For a matrix that may be null, null stands for the top of the current stack: most functions work
 * on a copy of it and, when it is the destination, store the copy back (MotionMatrixMultiply works
 * on it in place).
 *
 * The functions stand in the order of the Xbox version, whose file has 30 of them (0x3674A0 to
 * 0x369AF0 in the North American release). The linker drops those that nothing calls. */
#include <cmath>
#include <float.h>

/* Matching workaround: this object emits MatrixStack::GetTop after all its other functions, like an
 * ordinary function defined at the top of the file, and the calls from other files use this copy.
 * An inline function comes out right after its first user, here MotionMatrixNormalizeAxes. Yet
 * the functions of this and other files expand it, so its body is in the header. Revisit if
 * another cause for the position is found. */
#ifdef SHADOW_MATCHING
#define MATRIX_STACK_GET_TOP_INLINE
#endif
#include "Game/Motion/MotionMatrix.h"

extern "C" {

MatrixStack *g_motionMatrixStack;

void MotionSetMatrixStack(MatrixStack *stack) {
    g_motionMatrixStack = stack;
}

void MotionMatrixMultiply(Matrix34 *result, const Matrix34 *base, const Matrix34 *other) {
    if (result) {
        g_motionMatrixStack->Push();
        if (base) {
            *g_motionMatrixStack->GetTop() = *base;
        }
        g_motionMatrixStack->GetTop()->Multiply(*other);
        *result = *g_motionMatrixStack->GetTop();
        g_motionMatrixStack->Pop();
    } else {
        if (base) {
            *g_motionMatrixStack->GetTop() = *base;
        }
        g_motionMatrixStack->GetTop()->Multiply(*other);
    }
}

void MotionMatrixTransformDirection(Vector3 *destination, const Matrix34 *matrix,
                                    const Vector3 *vector) {
    Vector3 output;
    Matrix34 top;

    if (!matrix) {
        top = *g_motionMatrixStack->GetTop();
        matrix = &top;
    }

    output.x = vector->x * matrix->m00 + vector->y * matrix->m01 + vector->z * matrix->m02;
    output.y = vector->x * matrix->m10 + vector->y * matrix->m11 + vector->z * matrix->m12;
    output.z = vector->x * matrix->m20 + vector->y * matrix->m21 + vector->z * matrix->m22;

    *destination = output;
}

void MotionVectorAdd(Vector3 *destination, const Vector3 *left, const Vector3 *right) {
    destination->x = left->x + right->x;
    destination->y = left->y + right->y;
    destination->z = left->z + right->z;
}

void MotionMatrixGetTranslation(Vector3 *translation, const Matrix34 *matrix) {
    if (matrix) {
        translation->x = matrix->m03;
        translation->y = matrix->m13;
        translation->z = matrix->m23;
    } else {
        Matrix34 top;
        top = *g_motionMatrixStack->GetTop();
        translation->x = top.m03;
        translation->y = top.m13;
        translation->z = top.m23;
    }
}

void MotionMatrixCopyUpper3x3(Matrix34 *destination, const Matrix34 *source) {
    Matrix34 top;

    if (destination) {
        destination->m00 = source->m00;
        destination->m10 = source->m10;
        destination->m20 = source->m20;
        destination->m01 = source->m01;
        destination->m11 = source->m11;
        destination->m21 = source->m21;
        destination->m02 = source->m02;
        destination->m12 = source->m12;
        destination->m22 = source->m22;
    } else {
        top = *g_motionMatrixStack->GetTop();
        top.m00 = source->m00;
        top.m10 = source->m10;
        top.m20 = source->m20;
        top.m01 = source->m01;
        top.m11 = source->m11;
        top.m21 = source->m21;
        top.m02 = source->m02;
        top.m12 = source->m12;
        top.m22 = source->m22;
        *g_motionMatrixStack->GetTop() = top;
    }
}

void MotionMatrixGetScale(Vector3 *scale, const Matrix34 *matrix) {
    Matrix34 top;

    if (!matrix) {
        top = *g_motionMatrixStack->GetTop();
        matrix = &top;
    }

    scale->x = std::sqrt(matrix->m00 * matrix->m00 + matrix->m10 * matrix->m10 +
                         matrix->m20 * matrix->m20);
    scale->y = std::sqrt(matrix->m01 * matrix->m01 + matrix->m11 * matrix->m11 +
                         matrix->m21 * matrix->m21);
    scale->z = std::sqrt(matrix->m02 * matrix->m02 + matrix->m12 * matrix->m12 +
                         matrix->m22 * matrix->m22);
}

void MotionMatrixNormalizeAxes(Matrix34 *destination, const Matrix34 *source) {
    Matrix34 sourceTop;
    Matrix34 destinationTop;
    Matrix34 *result;
    float length;

    if (!source) {
        sourceTop = *g_motionMatrixStack->GetTop();
        source = &sourceTop;
    }
    if (!destination) {
        destinationTop = *g_motionMatrixStack->GetTop();
        result = &destinationTop;
    } else {
        result = destination;
    }
    if (result != source) {
        *result = *source;
    }

    length = std::sqrt(result->m00 * result->m00 + result->m10 * result->m10 +
                       result->m20 * result->m20);
    if (length > FLT_EPSILON) {
        float inverseLength = 1.0f / length;

        result->m00 *= inverseLength;
        result->m10 *= inverseLength;
        result->m20 *= inverseLength;
    }

    length = std::sqrt(result->m01 * result->m01 + result->m11 * result->m11 +
                       result->m21 * result->m21);
    if (length > FLT_EPSILON) {
        float inverseLength = 1.0f / length;

        result->m01 *= inverseLength;
        result->m11 *= inverseLength;
        result->m21 *= inverseLength;
    }

    length = std::sqrt(result->m02 * result->m02 + result->m12 * result->m12 +
                       result->m22 * result->m22);
    if (length > FLT_EPSILON) {
        float inverseLength = 1.0f / length;

        result->m02 *= inverseLength;
        result->m12 *= inverseLength;
        result->m22 *= inverseLength;
    }

    if (!destination) {
        *g_motionMatrixStack->GetTop() = *result;
    }
}
}
