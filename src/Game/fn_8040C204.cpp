#include "Game/fn_8041116C_matrix_stack.h"

/* Pushes a copy of the current matrix. The caller must provide a live stack with a valid
 * top and space for one more matrix. The original file name is unknown. */
void fn_8040C204(MatrixStack *stack) {
    const Fn8040Matrix34 &previous = stack->matrices[stack->top];
    stack->matrices[++stack->top] = previous;
}
