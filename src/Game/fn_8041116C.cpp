/* Transform helpers over the current matrix stack (the original file name is unknown; every name
 * here is inferred from the code). A null matrix stands for the matrix on top of the stack: most
 * helpers work on a copy of it and, when it is the destination, store the copy back
 * (fn_80411634 works on it in place).
 *
 * The definitions are in the order of the Xbox version, whose file has about 25 functions (0x3674A0
 * to 0x369AF0 in the North American release). Deferred inlining emits them in reverse; the linker
 * dropped those that nothing calls. */
#include <cmath>
#include <float.h>

/* Matching workaround: this object emits MatrixStack::GetTop after all its other functions, like an
 * ordinary function defined at the top of the file, and the calls from other files use this copy.
 * An inline function comes out right after its first user, here fn_8041116C. Yet the functions of
 * this and other files expand it, so its body is in the header. Revisit if another cause for the
 * position is found. */
#ifdef SHADOW_MATCHING
#define MATRIX_STACK_GET_TOP_INLINE
#endif
#include "Game/fn_8041116C_matrix_stack.h"

extern "C" {

MatrixStack *lbl_805F13A8;

void fn_804116F8(MatrixStack *stack) {
    lbl_805F13A8 = stack;
}

void fn_80411634(Matrix34 *result, const Matrix34 *base, const Matrix34 *other) {
    if (result != 0) {
        lbl_805F13A8->Push();
        if (base != 0) {
            *lbl_805F13A8->GetTop() = *base;
        }
        lbl_805F13A8->GetTop()->Multiply(*other);
        *result = *lbl_805F13A8->GetTop();
        lbl_805F13A8->Pop();
    } else {
        if (base != 0) {
            *lbl_805F13A8->GetTop() = *base;
        }
        lbl_805F13A8->GetTop()->Multiply(*other);
    }
}

void fn_8041157C(Vector3 *destination, const Matrix34 *matrix, const Vector3 *vector) {
    Vector3 output;
    Matrix34 top;

    if (matrix == 0) {
        top = *lbl_805F13A8->GetTop();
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

void fn_80411548(Vector3 *destination, const Vector3 *left, const Vector3 *right) {
    destination->x = left->x + right->x;
    destination->y = left->y + right->y;
    destination->z = left->z + right->z;
}

void fn_804114D0(Vector3 *translation, const Matrix34 *matrix) {
    if (matrix != 0) {
        translation->x = matrix->values[0][3];
        translation->y = matrix->values[1][3];
        translation->z = matrix->values[2][3];
    } else {
        Matrix34 top;
        top = *lbl_805F13A8->GetTop();
        translation->x = top.values[0][3];
        translation->y = top.values[1][3];
        translation->z = top.values[2][3];
    }
}

void fn_804113E8(Matrix34 *destination, const Matrix34 *source) {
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
        top = *lbl_805F13A8->GetTop();
        top.values[0][0] = source->values[0][0];
        top.values[1][0] = source->values[1][0];
        top.values[2][0] = source->values[2][0];
        top.values[0][1] = source->values[0][1];
        top.values[1][1] = source->values[1][1];
        top.values[2][1] = source->values[2][1];
        top.values[0][2] = source->values[0][2];
        top.values[1][2] = source->values[1][2];
        top.values[2][2] = source->values[2][2];
        *lbl_805F13A8->GetTop() = top;
    }
}

void fn_80411328(Vector3 *scale, const Matrix34 *matrix) {
    Matrix34 top;

    if (matrix == 0) {
        top = *lbl_805F13A8->GetTop();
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

void fn_8041116C(Matrix34 *destination, const Matrix34 *source) {
    Matrix34 sourceTop;
    Matrix34 destinationTop;
    Matrix34 *result;
    float length;

    if (source == 0) {
        sourceTop = *lbl_805F13A8->GetTop();
        source = &sourceTop;
    }
    if (destination == 0) {
        destinationTop = *lbl_805F13A8->GetTop();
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
        *lbl_805F13A8->GetTop() = *result;
    }
}
}
