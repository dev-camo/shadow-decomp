#ifndef GAME_MATH_TORWMATRIX_H
#define GAME_MATH_TORWMATRIX_H

#include "Game/Math/Matrix34.h"
#include <rw/rwcore.h>

/* Stores the transform in a RenderWare matrix, whose axes and position are the transform's columns,
 * clears its flag words and returns the matrix (inline function; the name and the parameters'
 * types are inferred). The GameCube releases have it expanded at the eight places that do this. The
 * PS2 release (SLUS-21261) calls it there: its copy, 0x2E6090, stands behind the first caller and
 * returns its first argument, which no caller uses. It only copies, since the transforms of that
 * release have the layout of RenderWare's. This helper also explains why EnemyModel::SetPose
 * calls EnemyModelPart::SetMatrix (USA (GUPE8P) 0x801A36EC). SetMatrix itself contains a call
 * that can be expanded. */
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

/* The same conversion with the matrix as the result (inline function; the name and the reference
 * are inferred). The copy at USA (GUPE8P) 0x800591F0 stands directly behind its first caller; the
 * PS2 release has one at 0x2B0F90 for the same sixteen callers. They assign the result to an
 * existing matrix, where the compiler keeps the call. It expands the function where the result
 * initialises a variable: in MotionBinding::UpdateNode and in
 * Player::Shadow::Super::Impl::UpdateModels. There it would keep the call as well if this function
 * used the one above. */
inline RwMatrix ToRwMatrix(const Matrix34 &matrix) {
    RwMatrix result;
    result.right.x = matrix.values[0][0];
    result.right.y = matrix.values[1][0];
    result.right.z = matrix.values[2][0];
    result.up.x = matrix.values[0][1];
    result.up.y = matrix.values[1][1];
    result.up.z = matrix.values[2][1];
    result.at.x = matrix.values[0][2];
    result.at.y = matrix.values[1][2];
    result.at.z = matrix.values[2][2];
    result.pos.x = matrix.values[0][3];
    result.pos.y = matrix.values[1][3];
    result.pos.z = matrix.values[2][3];
    result.flags = result.pad1 = result.pad2 = result.pad3 = 0;
    return result;
}

/* The reverse: stores the RenderWare matrix in a Matrix34 whose columns are its right, up, at and
 * pos vectors.
 * Matching workaround: an inferred inline function (name inferred), of which no copy is known. The
 * PS2 release shows that the seven places share one definition: each of them also stores the fourth
 * row that the matrices of that release have (0, 0, 0, 1) behind the twelve elements, for example
 * GadgetParticle::GadgetParticleCtrl::Update at 0x3CE1B0. Revisit when a release with a copy turns
 * up. */
inline void ToMatrix34(Matrix34 *out, const RwMatrix *matrix) {
    out->values[0][0] = matrix->right.x;
    out->values[0][1] = matrix->up.x;
    out->values[0][2] = matrix->at.x;
    out->values[0][3] = matrix->pos.x;
    out->values[1][0] = matrix->right.y;
    out->values[1][1] = matrix->up.y;
    out->values[1][2] = matrix->at.y;
    out->values[1][3] = matrix->pos.y;
    out->values[2][0] = matrix->right.z;
    out->values[2][1] = matrix->up.z;
    out->values[2][2] = matrix->at.z;
    out->values[2][3] = matrix->pos.z;
}

/* The same conversion with the matrix as the result (inline function; the name is inferred). The
 * only copy in the GameCube releases (USA (GUPE8P) 0x800635A4) follows the first function in the
 * link that calls it, in WeaponModel.cpp. The PS2 release (SLUS-21261) has no copy: it expands the
 * function in other files, for example in GadgetCrash3D.cpp (0x2DF66C), and only the calls of
 * Matrix34's constructor (0x2DF8C0) are left. The result by value is supported by the copy in the
 * North American Xbox release (0x27340), which returns the hidden result pointer in eax while
 * callers pass the result slot and matrix pointer on the stack (cdecl); in USA (GUPE8P) every
 * caller passes a stack slot, except ToMatrix34(RwFrame *), which forwards its own result
 * pointer. */
inline Matrix34 ToMatrix34(const RwMatrix *matrix) {
    Matrix34 dst(matrix->right.x, matrix->up.x, matrix->at.x, matrix->pos.x, matrix->right.y,
                 matrix->up.y, matrix->at.y, matrix->pos.y, matrix->right.z, matrix->up.z,
                 matrix->at.z, matrix->pos.z);
    return dst;
}

/* Returns the frame's local-to-world matrix (RwFrameGetLTM) as a Matrix34. frame and its root must
 * be non-null (unchecked). The name is inferred alongside the function above, and so is the result
 * by value: the North American Xbox release places it right after that function, at 0x273F0, with
 * the same convention. */
Matrix34 ToMatrix34(RwFrame *frame);

#endif
