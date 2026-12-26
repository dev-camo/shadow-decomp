#ifndef GAME_FN_8041116C_MATRIX_STACK_H
#define GAME_FN_8041116C_MATRIX_STACK_H

#include "Game/MatrixStack.h"
#include "Game/fn_8040_vector_types.h"

extern "C" {

/* The current matrix stack (global and function names inferred from the code). For the optional
 * matrix arguments noted below, a null pointer selects the matrix on top of the stack. */
extern MatrixStack *g_motionMatrixStack;

/* Stores the matrix in destination with each of its first three columns scaled to length 1 (a
 * column that is too short stays as it is; the translation column is copied unchanged). A null
 * destination or source stands for the top matrix. */
void MotionMatrixNormalizeAxes(Matrix34 *destination, const Matrix34 *source);
/* Stores the lengths of matrix's first three columns in scale (null matrix selects the top
 * matrix). */
void MotionMatrixGetScale(Vector3 *scale, const Matrix34 *matrix);
/* Copies the upper 3x3 part of source (required, non-null) into destination, or into the top
 * matrix when destination is null. */
void MotionMatrixCopyUpper3x3(Matrix34 *destination, const Matrix34 *source);
/* Stores the translation of matrix in translation (null matrix selects the top matrix). */
void MotionMatrixGetTranslation(Vector3 *translation, const Matrix34 *matrix);
/* Stores left + right in destination. */
void MotionVectorAdd(Vector3 *destination, const Vector3 *left, const Vector3 *right);
/* Transforms vector by the upper 3x3 of matrix (or the top matrix when matrix is null). */
void MotionMatrixTransformDirection(Vector3 *destination, const Matrix34 *matrix,
                                    const Vector3 *vector);
/* Multiplies a matrix by other (required, non-null), applying other first: the matrix is base,
 * or the top matrix when base is null. A non-null result receives the product and the stack is
 * left as it was; with a null result the product replaces the top matrix. */
void MotionMatrixMultiply(Matrix34 *result, const Matrix34 *base, const Matrix34 *other);
/* Makes stack the current one. */
void MotionSetMatrixStack(MatrixStack *stack);
}

#endif
