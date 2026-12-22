/* The functions of the matrix stack (the original file name is unknown), in reverse address order. */
#include "Game/MatrixStack.h"

MatrixStack::MatrixStack(int count) : capacity(count), top(0) {
    matrices = new Matrix34[capacity];
    matrices[0] = lbl_805E0720;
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
