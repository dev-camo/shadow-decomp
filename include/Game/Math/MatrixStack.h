#ifndef GAME_MATH_MATRIXSTACK_H
#define GAME_MATH_MATRIXSTACK_H

#include "Game/Math/Matrix34.h"
#include "layout_check.h"

/* A stack of matrices for transforms that build on each other. The names of the class, of its
 * functions and of its fields are inferred from the code. The stack starts with an identity matrix;
 * neither Push nor GetTop checks the bounds. The game's stack has room for 100 matrices. */
struct MatrixStack {
    MatrixStack(int count);
    ~MatrixStack();

    /* Pushes a copy of the top matrix. */
    void Push();
    void Pop();
    Matrix34 *GetTop();

    /* 0x00 */ Matrix34 *matrices;
    /* 0x04 */ int capacity;
    /* 0x08 */ int top;
};
CHECK_SIZEOF(MatrixStack, 0xC);

/* Matching workaround: MotionMatrix.cpp defines this name as empty and so gets an ordinary function
 * (see there). Every other file expands the function inline. */
#ifndef MATRIX_STACK_GET_TOP_INLINE
#define MATRIX_STACK_GET_TOP_INLINE inline
#endif

MATRIX_STACK_GET_TOP_INLINE Matrix34 *MatrixStack::GetTop() {
    return &matrices[top];
}

#endif
