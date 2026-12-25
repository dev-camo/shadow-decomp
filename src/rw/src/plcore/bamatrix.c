/* RenderWare matrices: multiplying, orthonormalizing, inverting, rotating, scaling, translating and
 * transforming matrices, their errors and type flags, and the matrix module and its free list. */
#include "rw/rwcore.h"
#include "rw/rwmath.h"
#include <math.h>
#include "layout_check.h"

/* The engine globals of the matrix module */
typedef struct rwMatrixGlobals {
    /* 0x00 */ RwFreeList *matrixFreeList;
    /* 0x04 */ RwUInt32 matrixOptimizations; /* the flags that let operations skip work */
    /* 0x08 */ void (*multiply)(RwMatrix *dst, const RwMatrix *matrixA, const RwMatrix *matrixB);
    /* 0x0C */ RwMatrixTolerance tolerance; /* the default one */
} rwMatrixGlobals;
CHECK_SIZEOF(rwMatrixGlobals, 0x18);

#define RWMATRIXGLOBAL(var)                                                                        \
    (RWPLUGINOFFSET(rwMatrixGlobals, RwEngineInstance, matrixModule.globalsOffset)->var)

static RwFreeList _rwMatrixFreeList;
static RwInt32 _rwMatrixFreeListBlockSize = 256;    /* matrices per free list block */
static RwInt32 _rwMatrixFreeListPreallocBlocks = 1; /* free list blocks to preallocate */
static RwModuleInfo matrixModule;

/* The product of two matrices, matA applied first */
static void MatrixMultiply(RwMatrix *dstMat, const RwMatrix *matA, const RwMatrix *matB) {
    dstMat->right.x =
        matA->right.x * matB->right.x + matA->right.y * matB->up.x + matA->right.z * matB->at.x;
    dstMat->right.y =
        matA->right.x * matB->right.y + matA->right.y * matB->up.y + matA->right.z * matB->at.y;
    dstMat->right.z =
        matA->right.x * matB->right.z + matA->right.y * matB->up.z + matA->right.z * matB->at.z;
    dstMat->up.x = matA->up.x * matB->right.x + matA->up.y * matB->up.x + matA->up.z * matB->at.x;
    dstMat->up.y = matA->up.x * matB->right.y + matA->up.y * matB->up.y + matA->up.z * matB->at.y;
    dstMat->up.z = matA->up.x * matB->right.z + matA->up.y * matB->up.z + matA->up.z * matB->at.z;
    dstMat->at.x = matA->at.x * matB->right.x + matA->at.y * matB->up.x + matA->at.z * matB->at.x;
    dstMat->at.y = matA->at.x * matB->right.y + matA->at.y * matB->up.y + matA->at.z * matB->at.y;
    dstMat->at.z = matA->at.x * matB->right.z + matA->at.y * matB->up.z + matA->at.z * matB->at.z;
    dstMat->pos.x = matA->pos.x * matB->right.x + matA->pos.y * matB->up.x +
                    matA->pos.z * matB->at.x + matB->pos.x;
    dstMat->pos.y = matA->pos.x * matB->right.y + matA->pos.y * matB->up.y +
                    matA->pos.z * matB->at.y + matB->pos.y;
    dstMat->pos.z = matA->pos.x * matB->right.z + matA->pos.y * matB->up.z +
                    matA->pos.z * matB->at.z + matB->pos.z;
}

/* Orthonormalizes a matrix: normalizes its axes, keeps the two closest to perpendicular (or the
 * ones that are not degenerate) and rebuilds the third from them */
static RwMatrix *MatrixOrthoNormalize(RwMatrix *dst, const RwMatrix *src) {
    RwV3d right = src->right;
    RwV3d up = src->up;
    RwV3d at = src->at;
    RwV3d pos = src->pos;
    RwV3d *vpU;
    RwV3d *vpV;
    RwV3d *vpW;
    RwV3d vInner;
    RwV3d vOuter;
    RwReal recip;

    RwV3dNormalizeRecip(vOuter.x, &right, &right);
    RwV3dNormalizeRecip(vOuter.y, &up, &up);
    RwV3dNormalizeRecip(vOuter.z, &at, &at);

    if (vOuter.x > 0.0f) {
        if (vOuter.y > 0.0f) {
            if (vOuter.z > 0.0f) {
                vInner.x = RwV3dDotProduct(&up, &at);
                vInner.x = RwRealAbs(vInner.x);
                vInner.y = RwV3dDotProduct(&at, &right);
                vInner.y = RwRealAbs(vInner.y);
                vInner.z = RwV3dDotProduct(&right, &up);
                vInner.z = RwRealAbs(vInner.z);
                if (vInner.x < vInner.y) {
                    if (vInner.x < vInner.z) {
                        vpU = &up;
                        vpV = &at;
                        vpW = &right;
                    } else {
                        vpU = &right;
                        vpV = &up;
                        vpW = &at;
                    }
                } else if (vInner.y < vInner.z) {
                    vpU = &at;
                    vpV = &right;
                    vpW = &up;
                } else {
                    vpU = &right;
                    vpV = &up;
                    vpW = &at;
                }
            } else {
                vpU = &right;
                vpV = &up;
                vpW = &at;
            }
        } else {
            vpU = &at;
            vpV = &right;
            vpW = &up;
        }
    } else {
        vpU = &up;
        vpV = &at;
        vpW = &right;
    }

    RwV3dCrossProduct(vpW, vpU, vpV);
    RwV3dNormalizeRecip(recip, vpW, vpW);
    RwV3dCrossProduct(vpV, vpW, vpU);
    RwV3dNormalizeRecip(recip, vpV, vpV);

    dst->right = right;
    dst->up = up;
    dst->at = at;
    dst->pos = pos;
    dst->flags = (dst->flags | rwMATRIXTYPEORTHONORMAL) & ~rwMATRIXINTERNALIDENTITY;
    return dst;
}

/* Inverts an orthonormal matrix: the transpose of its rotation, and the position rotated back and
 * negated */
static RwMatrix *MatrixInvertOrthoNormalized(RwMatrix *dst, const RwMatrix *src) {
    dst->right.x = src->right.x;
    dst->right.y = src->up.x;
    dst->right.z = src->at.x;
    dst->up.x = src->right.y;
    dst->up.y = src->up.y;
    dst->up.z = src->at.y;
    dst->at.x = src->right.z;
    dst->at.y = src->up.z;
    dst->at.z = src->at.z;
    dst->pos.x = -RwV3dDotProduct(&src->pos, &src->right);
    dst->pos.y = -RwV3dDotProduct(&src->pos, &src->up);
    dst->pos.z = -RwV3dDotProduct(&src->pos, &src->at);
    dst->flags = rwMATRIXTYPEORTHONORMAL;
    return dst;
}

/* Inverts any matrix: the adjugate over the determinant (the adjugate itself when the determinant
 * is +0.0, tested on its bits), and the position transformed by it and negated */
static RwMatrix *MatrixInvertGeneric(RwMatrix *dst, const RwMatrix *src) {
    RwSplitBits determinant;
    RwReal normalize;

    dst->right.x = src->up.y * src->at.z - src->up.z * src->at.y;
    dst->right.y = -(src->right.y * src->at.z - src->right.z * src->at.y);
    dst->right.z = src->right.y * src->up.z - src->right.z * src->up.y;
    determinant.nReal =
        dst->right.x * src->right.x + dst->right.y * src->up.x + dst->right.z * src->at.x;
    if (determinant.nInt != 0) {
        normalize = 1.0f / determinant.nReal;
    } else {
        normalize = 1.0f;
    }
    dst->right.x *= normalize;
    dst->right.y *= normalize;
    dst->right.z *= normalize;
    dst->up.x = normalize * -(src->up.x * src->at.z - src->up.z * src->at.x);
    dst->up.y = normalize * (src->right.x * src->at.z - src->right.z * src->at.x);
    dst->up.z = normalize * -(src->right.x * src->up.z - src->right.z * src->up.x);
    dst->at.x = normalize * (src->up.x * src->at.y - src->up.y * src->at.x);
    dst->at.y = normalize * -(src->right.x * src->at.y - src->right.y * src->at.x);
    dst->at.z = normalize * (src->right.x * src->up.y - src->right.y * src->up.x);
    dst->pos.x = -(src->pos.x * dst->right.x + src->pos.y * dst->up.x + src->pos.z * dst->at.x);
    dst->pos.y = -(src->pos.x * dst->right.y + src->pos.y * dst->up.y + src->pos.z * dst->at.y);
    dst->pos.z = -(src->pos.x * dst->right.z + src->pos.y * dst->up.z + src->pos.z * dst->at.z);
    dst->flags = 0;
    return dst;
}

/* The determinant: the right axis dotted with the cross product of the up and at axes */
RwReal _rwMatrixDeterminant(const RwMatrix *matrix) {
    RwReal result;
    const RwV3d *mx = &matrix->right;
    const RwV3d *my = &matrix->up;
    const RwV3d *mz = &matrix->at;
    RwV3d cross;

    RwV3dCrossProduct(&cross, my, mz);
    result = RwV3dDotProduct(&cross, mx);

    return result;
}

/* The sum of the squared dot products of the matrix's axes */
RwReal _rwMatrixOrthogonalError(const RwMatrix *matrix) {
    RwReal result;
    const RwV3d *mx = &matrix->right;
    const RwV3d *my = &matrix->up;
    const RwV3d *mz = &matrix->at;
    RwV3d dot;

    dot.x = RwV3dDotProduct(my, mz);
    dot.y = RwV3dDotProduct(mz, mx);
    dot.z = RwV3dDotProduct(mx, my);

    result = RwV3dDotProduct(&dot, &dot);

    return result;
}

/* The sum of the squared errors of the matrix's axis lengths squared from one */
RwReal _rwMatrixNormalError(const RwMatrix *matrix) {
    RwReal result;
    const RwV3d *x = &matrix->right;
    const RwV3d *y = &matrix->up;
    const RwV3d *z = &matrix->at;
    RwV3d dot;

    dot.x = RwV3dDotProduct(x, x) - 1.0f;
    dot.y = RwV3dDotProduct(y, y) - 1.0f;
    dot.z = RwV3dDotProduct(z, z) - 1.0f;

    result = RwV3dDotProduct(&dot, &dot);

    return result;
}

/* The deviation of a matrix from the identity: the squared deviations of each axis and
 * of the position, summed */
RwReal _rwMatrixIdentityError(const RwMatrix *matrix) {
    RwReal result;
    const RwV3d *mx = &matrix->right;
    const RwV3d *my = &matrix->up;
    const RwV3d *mz = &matrix->at;
    const RwV3d *mw = &matrix->pos;
    RwReal error_x;
    RwReal error_y;
    RwReal error_z;
    RwReal error_w;

    error_x = mx->x - 1.0f;
    error_x = error_x * error_x + mx->y * mx->y + mx->z * mx->z;

    error_y = my->y - 1.0f;
    error_y = my->x * my->x + error_y * error_y + my->z * my->z;

    error_z = mz->z - 1.0f;
    error_z = mz->x * mz->x + mz->y * mz->y + error_z * error_z;

    error_w = RwV3dDotProduct(mw, mw);

    result = error_x + error_y + error_z + error_w;

    return result;
}

void *_rwMatrixClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (RWMATRIXGLOBAL(matrixFreeList) != NULL) {
        RwFreeListDestroy(RWMATRIXGLOBAL(matrixFreeList));
        RWMATRIXGLOBAL(matrixFreeList) = NULL;
    }
    matrixModule.numInstances--;
    return instance;
}

void *_rwMatrixOpen(void *instance, RwInt32 offset, RwInt32 size) {
    matrixModule.globalsOffset = offset;
    RWMATRIXGLOBAL(matrixFreeList) = RwFreeListCreateAndPreallocateSpace(
        sizeof(RwMatrix), _rwMatrixFreeListBlockSize, 4, _rwMatrixFreeListPreallocBlocks,
        &_rwMatrixFreeList, rwMEMHINTDUR_GLOBAL | rwID_MATRIX);
    if (RWMATRIXGLOBAL(matrixFreeList) == NULL) {
        instance = NULL;
    } else {
        RwMatrixTolerance tolerance = {0.01f, 0.01f, 0.01f};

        RWMATRIXGLOBAL(matrixOptimizations) = rwMATRIXINTERNALIDENTITY;
        RWMATRIXGLOBAL(multiply) = MatrixMultiply;
        RwEngineSetMatrixTolerances(&tolerance);
        matrixModule.numInstances++;
    }
    return instance;
}

RwBool RwEngineSetMatrixTolerances(const RwMatrixTolerance *const tolerance) {
    RwMatrixTolerance *const dest = &RWMATRIXGLOBAL(tolerance);

    *dest = *tolerance;
    return TRUE;
}

/* Sets a matrix's normal, orthogonal and identity flags from its errors */
RwMatrix *RwMatrixOptimize(RwMatrix *matrix, const RwMatrixTolerance *tolerance) {
    RwUInt32 flags;
    RwBool MatrixIsNormal;
    RwBool MatrixIsOrthogonal;
    RwBool MatrixIsIdentity;

    if (tolerance == NULL) {
        tolerance = &RWMATRIXGLOBAL(tolerance);
    }

    MatrixIsNormal = tolerance->Normal >= _rwMatrixNormalError(matrix);
    MatrixIsOrthogonal = tolerance->Orthogonal >= _rwMatrixOrthogonalError(matrix);
    MatrixIsIdentity = MatrixIsNormal && MatrixIsOrthogonal &&
                       tolerance->Identity >= _rwMatrixIdentityError(matrix);

    flags = matrix->flags;
    if (MatrixIsNormal) {
        flags |= rwMATRIXTYPENORMAL;
    } else {
        flags &= ~rwMATRIXTYPENORMAL;
    }
    if (MatrixIsOrthogonal) {
        flags |= rwMATRIXTYPEORTHOGONAL;
    } else {
        flags &= ~rwMATRIXTYPEORTHOGONAL;
    }
    if (MatrixIsIdentity) {
        flags |= rwMATRIXINTERNALIDENTITY;
    } else {
        flags &= ~rwMATRIXINTERNALIDENTITY;
    }
    matrix->flags = flags;
    return matrix;
}

RwMatrix *RwMatrixUpdate(RwMatrix *matrix) {
    matrix->flags &= ~(rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL);
    return matrix;
}

/* The product of two matrices, src1 applied first */
RwMatrix *RwMatrixMultiply(RwMatrix *dst, const RwMatrix *src1, const RwMatrix *src2) {
#ifdef __MWERKS__
    register RwMatrix *_dst = dst;
    register const RwMatrix *_matA = src1; /* holds the flags after its last use */
    register const RwMatrix *_matB = src2;

    // clang-format off
    asm {
        psq_l f8, 0x0(_matB), 0, 0
        psq_l f0, 0x0(_matA), 0, 0
        psq_l f2, 0x10(_matA), 0, 0
        ps_muls0 f12, f8, f0
        psq_l f9, 0x10(_matB), 0, 0
        ps_muls0 f13, f8, f2
        psq_l f4, 0x20(_matA), 0, 0
        psq_l f6, 0x30(_matA), 0, 0
        ps_muls0 f30, f8, f4
        psq_l f11, 0x30(_matB), 0, 0
        ps_madds1 f12, f9, f0, f12
        psq_l f10, 0x20(_matB), 0, 0
        ps_madds1 f13, f9, f2, f13
        ps_madds0 f31, f8, f6, f11
        psq_l f1, 0x8(_matA), 1, 0
        ps_madds1 f30, f9, f4, f30
        psq_l f3, 0x18(_matA), 1, 0
        ps_madds0 f12, f10, f1, f12
        psq_l f5, 0x28(_matA), 1, 0
        ps_madds1 f31, f9, f6, f31
        psq_l f7, 0x38(_matA), 1, 0
        ps_madds0 f13, f10, f3, f13
        psq_l f8, 0x8(_matB), 1, 0
        psq_st f12, 0x0(_dst), 0, 0
        ps_madds0 f30, f10, f5, f30
        ps_madds0 f31, f10, f7, f31
        psq_l f11, 0x38(_matB), 1, 0
        psq_st f13, 0x10(_dst), 0, 0
        ps_muls0 f12, f8, f0
        psq_l f9, 0x18(_matB), 1, 0
        psq_st f30, 0x20(_dst), 0, 0
        ps_muls0 f13, f8, f2
        psq_l f10, 0x28(_matB), 1, 0
        ps_madds1 f12, f9, f0, f12
        lwz r0, 0xc(_matA)
        lwz _matA, 0xc(_matB)
        ps_madds0 f11, f8, f6, f11
        ps_muls0 f30, f8, f4
        psq_st f31, 0x30(_dst), 0, 0
        ps_madds1 f13, f9, f2, f13
        and _matA, r0, _matA
        ps_madds1 f11, f9, f6, f11
        stw _matA, 0xc(_dst)
        ps_madds0 f12, f10, f1, f12
        ps_madds1 f8, f9, f4, f30
        ps_madds0 f13, f10, f3, f13
        psq_st f12, 0x8(_dst), 1, 0
        ps_madds0 f11, f10, f7, f11
        ps_madds0 f8, f10, f5, f8
        psq_st f13, 0x18(_dst), 1, 0
        psq_st f8, 0x28(_dst), 1, 0
        psq_st f11, 0x38(_dst), 1, 0
    }
    // clang-format on
#else
    MatrixMultiply(dst, src1, src2);
    dst->flags = src1->flags & src2->flags;
#endif
    return dst;
}

RwMatrix *RwMatrixOrthoNormalize(RwMatrix *dst, const RwMatrix *src) {
    return MatrixOrthoNormalize(dst, src);
}

/* Rotates a matrix about a unit axis, given one minus the cosine and the sine of the angle */
RwMatrix *RwMatrixRotateOneMinusCosineSine(RwMatrix *matrix, const RwV3d *unitAxis,
                                           RwReal oneMinusCosine, RwReal sine,
                                           RwOpCombineType combineOp) {
    RwMatrix mRotate;
    RwMatrix mLocal;
    RwV3d vLeading;
    RwV3d vScaled;
    RwV3d vCrossed;

    vLeading.x = 1.0f - unitAxis->x * unitAxis->x;
    vLeading.y = 1.0f - unitAxis->y * unitAxis->y;
    vLeading.z = 1.0f - unitAxis->z * unitAxis->z;
    RwV3dScale(&vLeading, &vLeading, oneMinusCosine);

    vScaled.x = unitAxis->y * unitAxis->z;
    vScaled.y = unitAxis->z * unitAxis->x;
    vScaled.z = unitAxis->x * unitAxis->y;
    RwV3dScale(&vScaled, &vScaled, oneMinusCosine);

    RwV3dScale(&vCrossed, unitAxis, sine);

    mRotate.right.x = 1.0f - vLeading.x;
    mRotate.right.y = vScaled.z + vCrossed.z;
    mRotate.right.z = vScaled.y - vCrossed.y;
    mRotate.up.x = vScaled.z - vCrossed.z;
    mRotate.up.y = 1.0f - vLeading.y;
    mRotate.up.z = vScaled.x + vCrossed.x;
    mRotate.at.x = vScaled.y + vCrossed.y;
    mRotate.at.y = vScaled.x - vCrossed.x;
    mRotate.at.z = 1.0f - vLeading.z;
    mRotate.pos.x = 0.0f;
    mRotate.pos.y = 0.0f;
    mRotate.pos.z = 0.0f;
    mRotate.flags = rwMATRIXTYPEORTHONORMAL;

    switch (combineOp) {
    case rwCOMBINEREPLACE:
        *matrix = mRotate;
        break;
    case rwCOMBINEPRECONCAT:
        RwMatrixMultiply(&mLocal, &mRotate, matrix);
        *matrix = mLocal;
        break;
    case rwCOMBINEPOSTCONCAT:
        RwMatrixMultiply(&mLocal, matrix, &mRotate);
        *matrix = mLocal;
        break;
    default:
        RWERRORCORE((E_RW_BADPARAM, "Invalid combination type"));
        matrix = NULL;
        break;
    }
    return matrix;
}

/* Rotates a matrix about an axis by an angle in degrees */
RwMatrix *RwMatrixRotate(RwMatrix *matrix, const RwV3d *axis, RwReal angle,
                         RwOpCombineType combineOp) {
    RwV3d unitAxis;
    RwReal sinVal;
    RwReal oneMinusCosVal;
    RwReal radians = 0.017453292f * angle;
    RwReal recip;

    RwV3dNormalizeRecip(recip, &unitAxis, axis);
    sinVal = (RwReal)sin(radians);
    oneMinusCosVal = 1.0f - (RwReal)cos(radians);
    RwMatrixRotateOneMinusCosineSine(matrix, &unitAxis, oneMinusCosVal, sinVal, combineOp);
    return matrix;
}

/* Inverts a matrix: a copy of the identity, the transpose of an orthonormal matrix, or the
 * adjugate over the determinant otherwise */
RwMatrix *RwMatrixInvert(RwMatrix *dst, const RwMatrix *src) {
    if (src->flags & (RWMATRIXGLOBAL(matrixOptimizations) & rwMATRIXINTERNALIDENTITY)) {
        *dst = *src;
    } else if ((src->flags & rwMATRIXTYPEORTHONORMAL) == rwMATRIXTYPEORTHONORMAL) {
        MatrixInvertOrthoNormalized(dst, src);
    } else {
        MatrixInvertGeneric(dst, src);
    }
    return dst;
}

RwMatrix *RwMatrixScale(RwMatrix *matrix, const RwV3d *scale, RwOpCombineType combineOp) {
    switch (combineOp) {
    case rwCOMBINEREPLACE:
        RwMatrixSetIdentity(matrix);
        matrix->right.x = scale->x;
        matrix->up.y = scale->y;
        matrix->at.z = scale->z;
        break;
    case rwCOMBINEPRECONCAT:
        matrix->right.x *= scale->x;
        matrix->right.y *= scale->x;
        matrix->right.z *= scale->x;
        RwV3dScale(&matrix->up, &matrix->up, scale->y);
        RwV3dScale(&matrix->at, &matrix->at, scale->z);
        break;
    case rwCOMBINEPOSTCONCAT:
        matrix->right.x *= scale->x;
        matrix->right.y *= scale->y;
        matrix->right.z *= scale->z;
        matrix->up.x *= scale->x;
        matrix->up.y *= scale->y;
        matrix->up.z *= scale->z;
        matrix->at.x *= scale->x;
        matrix->at.y *= scale->y;
        matrix->at.z *= scale->z;
        matrix->pos.x *= scale->x;
        matrix->pos.y *= scale->y;
        matrix->pos.z *= scale->z;
        break;
    default:
        RWERRORCORE((E_RW_BADPARAM, "Invalid combination type"));
        /* as in the original, the flags are still updated, through the NULL result */
        matrix = NULL;
        break;
    }
    /* cppcheck-suppress nullPointer ; matrix is NULL after a wrong combineOp, see above */
    matrix->flags &= ~(rwMATRIXINTERNALIDENTITY | rwMATRIXTYPEORTHONORMAL);
    return matrix;
}

RwMatrix *RwMatrixTranslate(RwMatrix *matrix, const RwV3d *translation, RwOpCombineType combineOp) {
    switch (combineOp) {
    case rwCOMBINEREPLACE:
        RwMatrixSetIdentity(matrix);
        matrix->pos.x = translation->x;
        matrix->pos.y = translation->y;
        matrix->pos.z = translation->z;
        break;
    case rwCOMBINEPRECONCAT:
        matrix->pos.x += translation->x * matrix->right.x + translation->y * matrix->up.x +
                         translation->z * matrix->at.x;
        matrix->pos.y += translation->x * matrix->right.y + translation->y * matrix->up.y +
                         translation->z * matrix->at.y;
        matrix->pos.z += translation->x * matrix->right.z + translation->y * matrix->up.z +
                         translation->z * matrix->at.z;
        break;
    case rwCOMBINEPOSTCONCAT:
        RwV3dAdd(&matrix->pos, &matrix->pos, translation);
        break;
    default:
        RWERRORCORE((E_RW_BADPARAM, "Invalid combination type"));
        /* as in the original, the flags are still updated, through the NULL result */
        matrix = NULL;
        break;
    }
    /* cppcheck-suppress nullPointer ; matrix is NULL after a wrong combineOp, see above */
    matrix->flags &= ~rwMATRIXINTERNALIDENTITY;
    return matrix;
}

RwMatrix *RwMatrixTransform(RwMatrix *matrix, const RwMatrix *transform,
                            RwOpCombineType combineOp) {
    switch (combineOp) {
    case rwCOMBINEREPLACE:
        *matrix = *transform;
        break;
    case rwCOMBINEPRECONCAT: {
        RwMatrix mTmp;

        RwMatrixMultiply(&mTmp, transform, matrix);
        *matrix = mTmp;
        break;
    }
    case rwCOMBINEPOSTCONCAT: {
        RwMatrix mTmp;

        RwMatrixMultiply(&mTmp, matrix, transform);
        *matrix = mTmp;
        break;
    }
    default:
        RWERRORCORE((E_RW_BADPARAM, "Invalid combination type"));
        matrix = NULL;
        break;
    }
    return matrix;
}

RwBool RwMatrixDestroy(RwMatrix *matrix) {
    RwFreeListFree(RWMATRIXGLOBAL(matrixFreeList), matrix);
    return TRUE;
}

RwMatrix *RwMatrixCreate(void) {
    RwMatrix *matrix =
        RwFreeListAlloc(RWMATRIXGLOBAL(matrixFreeList), rwMEMHINTDUR_EVENT | rwID_MATRIX);

    if (matrix != NULL) {
        matrix->flags = rwMATRIXTYPEORTHONORMAL;
        RwMatrixSetIdentity(matrix);
    }
    return matrix;
}
