#ifndef GAME_TORWMATRIX_H
#define GAME_TORWMATRIX_H

#include "Game/Matrix34.h"
#include <rw/rwcore.h>

/* Stores the transform in a RenderWare matrix, clears its flag words and returns the matrix (inline
 * function; the name and the parameters' types are inferred). The GameCube releases have it
 * expanded at the eight places that do this. The PS2 release (SLUS-21261) calls it there: its copy,
 * 0x2E6090, stands behind the first caller and returns its first argument, which no caller uses.
 * It only copies, since the transforms of that release have the layout of RenderWare's. In
 * fn_801A35AC.cpp it also explains why fn_801A41D8, which uses it, stays a call in fn_801A367C
 * (USA (GUPE8P) 0x801A36EC): the compiler does that only to a function that has another call
 * expanded in it. */
inline RwMatrix *ToRwMatrix(RwMatrix *out, const Matrix34 &matrix) {
    out->right.x = matrix.values[0][0];
    out->right.y = matrix.values[1][0];
    out->right.z = matrix.values[2][0];
    out->up.x = matrix.values[0][1];
    out->up.y = matrix.values[1][1];
    out->up.z = matrix.values[2][1];
    out->at.x = matrix.values[0][2];
    out->at.y = matrix.values[1][2];
    out->at.z = matrix.values[2][2];
    out->pos.x = matrix.values[0][3];
    out->pos.y = matrix.values[1][3];
    out->pos.z = matrix.values[2][3];
    out->flags = out->pad1 = out->pad2 = out->pad3 = 0;
    return out;
}

#endif
