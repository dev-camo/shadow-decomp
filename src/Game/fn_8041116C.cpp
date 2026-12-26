/* Transform helpers over the current matrix stack (the original file name is unknown; every name
 * here is inferred from the code). For optional matrix arguments, a null pointer selects the top
 * of the stack (MotionMatrixCopyUpper3x3's source and MotionMatrixMultiply's other are required
 * inputs): most helpers work on a copy of the top matrix and, when it is the destination, store
 * the copy back (MotionMatrixMultiply works on it in place).
 *
 * The definitions are in the order of the Xbox version, whose file has about 25 functions (0x3674A0
 * to 0x369AF0 in the North American release). Deferred inlining emits them in reverse; the linker
 * dropped those that nothing calls. */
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
#include "Game/fn_8041116C_matrix_stack.h"

extern "C" {

MatrixStack *g_motionMatrixStack;

void MotionSetMatrixStack(MatrixStack *stack) {
    g_motionMatrixStack = stack;
}

void MotionMatrixMultiply(Matrix34 *result, const Matrix34 *base, const Matrix34 *other) {
    if (result != 0) {
        g_motionMatrixStack->Push();
        if (base != 0) {
            *g_motionMatrixStack->GetTop() = *base;
        }
        g_motionMatrixStack->GetTop()->Multiply(*other);
        *result = *g_motionMatrixStack->GetTop();
        g_motionMatrixStack->Pop();
    } else {
        if (base != 0) {
            *g_motionMatrixStack->GetTop() = *base;
        }
        g_motionMatrixStack->GetTop()->Multiply(*other);
    }
}

void MotionMatrixTransformDirection(Vector3 *destination, const Matrix34 *matrix,
                                    const Vector3 *vector) {
    Vector3 output;
    Matrix34 top;

    if (matrix == 0) {
        top = *g_motionMatrixStack->GetTop();
        matrix = &top;
    }

    output.x = vector->x * matrix->values[0][0] + vector->y * matrix->values[0][1] +
               vector->z * matrix->values[0][2];
    output.y = vector->x * matrix->values[1][0] + vector->y * matrix->values[1][1] +
               vector->z * matrix->values[1][2];
    output.z = vector->x * matrix->values[2][0] + vector->y * matrix->values[2][1] +
               vector->z * matrix->values[2][2];

    *destination = output;
}

void MotionVectorAdd(Vector3 *destination, const Vector3 *left, const Vector3 *right) {
    destination->x = left->x + right->x;
    destination->y = left->y + right->y;
    destination->z = left->z + right->z;
}

void MotionMatrixGetTranslation(Vector3 *translation, const Matrix34 *matrix) {
    if (matrix != 0) {
        translation->x = matrix->values[0][3];
        translation->y = matrix->values[1][3];
        translation->z = matrix->values[2][3];
    } else {
        Matrix34 top;
        top = *g_motionMatrixStack->GetTop();
        translation->x = top.values[0][3];
        translation->y = top.values[1][3];
        translation->z = top.values[2][3];
    }
}

void MotionMatrixCopyUpper3x3(Matrix34 *destination, const Matrix34 *source) {
    Matrix34 top;

    if (destination != 0) {
        destination->values[0][0] = source->values[0][0];
        destination->values[1][0] = source->values[1][0];
        destination->values[2][0] = source->values[2][0];
        destination->values[0][1] = source->values[0][1];
        destination->values[1][1] = source->values[1][1];
        destination->values[2][1] = source->values[2][1];
        destination->values[0][2] = source->values[0][2];
        destination->values[1][2] = source->values[1][2];
        destination->values[2][2] = source->values[2][2];
    } else {
        top = *g_motionMatrixStack->GetTop();
        top.values[0][0] = source->values[0][0];
        top.values[1][0] = source->values[1][0];
        top.values[2][0] = source->values[2][0];
        top.values[0][1] = source->values[0][1];
        top.values[1][1] = source->values[1][1];
        top.values[2][1] = source->values[2][1];
        top.values[0][2] = source->values[0][2];
        top.values[1][2] = source->values[1][2];
        top.values[2][2] = source->values[2][2];
        *g_motionMatrixStack->GetTop() = top;
    }
}

void MotionMatrixGetScale(Vector3 *scale, const Matrix34 *matrix) {
    Matrix34 top;

    if (matrix == 0) {
        top = *g_motionMatrixStack->GetTop();
        matrix = &top;
    }

    scale->x = std::sqrt(matrix->values[0][0] * matrix->values[0][0] +
                         matrix->values[1][0] * matrix->values[1][0] +
                         matrix->values[2][0] * matrix->values[2][0]);
    scale->y = std::sqrt(matrix->values[0][1] * matrix->values[0][1] +
                         matrix->values[1][1] * matrix->values[1][1] +
                         matrix->values[2][1] * matrix->values[2][1]);
    scale->z = std::sqrt(matrix->values[0][2] * matrix->values[0][2] +
                         matrix->values[1][2] * matrix->values[1][2] +
                         matrix->values[2][2] * matrix->values[2][2]);
}

void MotionMatrixNormalizeAxes(Matrix34 *destination, const Matrix34 *source) {
    Matrix34 sourceTop;
    Matrix34 destinationTop;
    Matrix34 *result;
    float length;

    if (source == 0) {
        sourceTop = *g_motionMatrixStack->GetTop();
        source = &sourceTop;
    }
    if (destination == 0) {
        destinationTop = *g_motionMatrixStack->GetTop();
        result = &destinationTop;
    } else {
        result = destination;
    }
    if (result != source) {
        *result = *source;
    }

    length = std::sqrt(result->values[0][0] * result->values[0][0] +
                       result->values[1][0] * result->values[1][0] +
                       result->values[2][0] * result->values[2][0]);
    if (length > FLT_EPSILON) {
        float inverseLength = 1.0f / length;

        result->values[0][0] *= inverseLength;
        result->values[1][0] *= inverseLength;
        result->values[2][0] *= inverseLength;
    }

    length = std::sqrt(result->values[0][1] * result->values[0][1] +
                       result->values[1][1] * result->values[1][1] +
                       result->values[2][1] * result->values[2][1]);
    if (length > FLT_EPSILON) {
        float inverseLength = 1.0f / length;

        result->values[0][1] *= inverseLength;
        result->values[1][1] *= inverseLength;
        result->values[2][1] *= inverseLength;
    }

    length = std::sqrt(result->values[0][2] * result->values[0][2] +
                       result->values[1][2] * result->values[1][2] +
                       result->values[2][2] * result->values[2][2]);
    if (length > FLT_EPSILON) {
        float inverseLength = 1.0f / length;

        result->values[0][2] *= inverseLength;
        result->values[1][2] *= inverseLength;
        result->values[2][2] *= inverseLength;
    }

    if (destination == 0) {
        *g_motionMatrixStack->GetTop() = *result;
    }
}
}
