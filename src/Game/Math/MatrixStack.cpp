/* The functions of MatrixStack (file name inferred from the class, see Matrix34.cpp). Definitions
 * are in reverse address order, because deferred inlining emits the last one first. */
#include "Game/Math/MatrixStack.h"

MatrixStack::MatrixStack(int count) : capacity(count), top(0) {
    matrices = new Matrix34[capacity];
    matrices[0] = g_identityMatrix;
}

MatrixStack::~MatrixStack() {
    if (matrices) {
        delete[] matrices;
    }
}

void MatrixStack::Pop() {
    if (top > 0) {
        top--;
    }
}

void MatrixStack::Push() {
    const Matrix34 &previous = matrices[top];
    matrices[++top] = previous;
}
