#ifndef GAME_FN_8041116C_MATRIX_STACK_H
#define GAME_FN_8041116C_MATRIX_STACK_H

#include "Game/MatrixStack.h"
#include "Game/fn_8040_vector_types.h"

extern "C" {

/* The current matrix stack: the functions below take a null matrix to mean the matrix on top of
 * it. */
extern MatrixStack *lbl_805F13A8;

/* Stores the matrix in destination with each of its first three columns scaled to length 1 (a
 * column that is too short stays as it is; the translation column is copied unchanged). A null
 * destination or source stands for the top matrix. */
void fn_8041116C(Matrix34 *destination, const Matrix34 *source);
/* Stores the lengths of the matrix's first three columns in scale. */
void fn_80411328(Vector3 *scale, const Matrix34 *matrix);
/* Copies the rotation part of source into destination, or into the top matrix when destination
 * is null. */
void fn_804113E8(Matrix34 *destination, const Matrix34 *source);
/* Stores the translation of the matrix in translation. */
void fn_804114D0(Vector3 *translation, const Matrix34 *matrix);
void fn_80411548(Vector3 *destination, const Vector3 *left, const Vector3 *right);
void fn_8041157C(Vector3 *destination, const Matrix34 *matrix, const Vector3 *vector);
/* Multiplies a matrix by other, applying other first: the matrix is base, or the top matrix when
 * base is null. A non-null result receives the product and the stack is left as it was; with a
 * null result the product replaces the top matrix. */
void fn_80411634(Matrix34 *result, const Matrix34 *base, const Matrix34 *other);
/* Makes stack the current one. */
void fn_804116F8(MatrixStack *stack);
}

#endif
