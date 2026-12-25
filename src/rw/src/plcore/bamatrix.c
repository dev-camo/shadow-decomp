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

/* The default tolerance */
const RwMatrixTolerance lbl_8051C2C0 = {0.01f, 0.01f, 0.01f};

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

/* Normalizes a vector with the reciprocal of its length; returns the reciprocal */
#define NORMALIZEV3D(v, recip)                                                                     \
    do {                                                                                           \
        (recip) = _rwInvSqrt((v).x * (v).x + (v).y * (v).y + (v).z * (v).z);                       \
        (v).x *= (recip);                                                                          \
        (v).y *= (recip);                                                                          \
        (v).z *= (recip);                                                                          \
    } while (0)

/* Orthonormalizes a matrix: normalizes its axes, keeps the two closest to perpendicular (or the
 * ones that are not degenerate) and rebuilds the third from them */
static RwMatrix *MatrixOrthoNormalize(RwMatrix *dst, const RwMatrix *src) {
    RwV3d right = src->right;
    RwV3d up = src->up;
    RwV3d at = src->at;
    RwV3d pos = src->pos;
    RwReal recipRight;
    RwReal recipUp;
    RwReal recipAt;
    RwReal recip;
    RwV3d *vpU;
    RwV3d *vpV;
    RwV3d *vpW;

    NORMALIZEV3D(right, recipRight);
    NORMALIZEV3D(up, recipUp);
    NORMALIZEV3D(at, recipAt);

    if (recipRight > 0.0f) {
        if (recipUp > 0.0f) {
            if (recipAt > 0.0f) {
                RwV3d dot;

                dot.x = up.x * at.x + up.y * at.y + up.z * at.z;
                dot.x = RwRealAbs(dot.x);
                dot.y = at.x * right.x + at.y * right.y + at.z * right.z;
                dot.y = RwRealAbs(dot.y);
                dot.z = right.x * up.x + right.y * up.y + right.z * up.z;
                dot.z = RwRealAbs(dot.z);
                if (dot.x < dot.y) {
                    if (dot.x < dot.z) {
                        vpU = &up;
                        vpV = &at;
                        vpW = &right;
                    } else {
                        vpU = &right;
                        vpV = &up;
                        vpW = &at;
                    }
                } else if (dot.y < dot.z) {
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

    vpW->x = vpU->y * vpV->z - vpU->z * vpV->y;
    vpW->y = vpU->z * vpV->x - vpU->x * vpV->z;
    vpW->z = vpU->x * vpV->y - vpU->y * vpV->x;
    NORMALIZEV3D(*vpW, recip);
    vpV->x = vpW->y * vpU->z - vpW->z * vpU->y;
    vpV->y = vpW->z * vpU->x - vpW->x * vpU->z;
    vpV->z = vpW->x * vpU->y - vpW->y * vpU->x;
    NORMALIZEV3D(*vpV, recip);

    dst->right = right;
    dst->up = up;
    dst->at = at;
    dst->pos = pos;
    dst->flags = (dst->flags | rwMATRIXTYPEORTHONORMAL) & ~rwMATRIXINTERNALIDENTITY;
    return dst;
}

/* The determinant: the right axis dotted with the cross product of the up and at axes */
RwReal _rwMatrixDeterminant(const RwMatrix *matrix) {
    RwV3d cross;

    cross.x = matrix->up.y * matrix->at.z - matrix->up.z * matrix->at.y;
    cross.y = matrix->up.z * matrix->at.x - matrix->up.x * matrix->at.z;
    cross.z = matrix->up.x * matrix->at.y - matrix->up.y * matrix->at.x;

    return cross.x * matrix->right.x + cross.y * matrix->right.y + cross.z * matrix->right.z;
}

/* The sum of the squared dot products of the matrix's axes */
RwReal _rwMatrixOrthogonalError(const RwMatrix *matrix) {
    const RwV3d *mx = &matrix->right;
    const RwV3d *my = &matrix->up;
    const RwV3d *mz = &matrix->at;
    RwV3d dot;

    dot.x = my->x * mz->x + my->y * mz->y + my->z * mz->z;
    dot.y = mz->x * mx->x + mz->y * mx->y + mz->z * mx->z;
    dot.z = mx->x * my->x + mx->y * my->y + mx->z * my->z;

    return dot.x * dot.x + dot.y * dot.y + dot.z * dot.z;
}

/* The sum of the squared errors of the matrix's axis lengths squared from one */
RwReal _rwMatrixNormalError(const RwMatrix *matrix) {
    const RwV3d *x = &matrix->right;
    const RwV3d *y = &matrix->up;
    const RwV3d *z = &matrix->at;
    RwV3d dot;

    dot.x = x->x * x->x + x->y * x->y + x->z * x->z - 1.0f;
    dot.y = y->x * y->x + y->y * y->y + y->z * y->z - 1.0f;
    dot.z = z->x * z->x + z->y * z->y + z->z * z->z - 1.0f;

    return dot.x * dot.x + dot.y * dot.y + dot.z * dot.z;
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
        RwMatrixTolerance tolerance = lbl_8051C2C0;

        RWMATRIXGLOBAL(matrixOptimizations) = rwMATRIXINTERNALIDENTITY;
        RWMATRIXGLOBAL(multiply) = MatrixMultiply;
        RwEngineSetMatrixTolerances(&tolerance);
        matrixModule.numInstances++;
    }
    return instance;
}

RwBool RwEngineSetMatrixTolerances(const RwMatrixTolerance *tolerance) {
    RWMATRIXGLOBAL(tolerance) = *tolerance;
    return TRUE;
}

/* The deviation of a matrix from the identity: the squared deviations of each axis and
 * of the position, summed */
static inline RwReal _rwMatrixIdentityError(const RwMatrix *matrix) {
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

    error_w = mw->x * mw->x + mw->y * mw->y + mw->z * mw->z;

    return error_x + error_y + error_z + error_w;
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

/* The product of two matrices with paired-single arithmetic, matrixA applied first; the original
 * is hand-written assembly */
/* clang-format off */
asm RwMatrix *RwMatrixMultiply(register RwMatrix *dst, register const RwMatrix *src1,
                          register const RwMatrix *src2) {
    nofralloc
    stwu r1, -0x30(r1)
    stfd f31, 0x20(r1)
    psq_st f31, 0x28(r1), 0, 0
    stfd f30, 0x10(r1)
    psq_st f30, 0x18(r1), 0, 0
    psq_l f8, 0x0(r5), 0, 0
    psq_l f0, 0x0(r4), 0, 0
    psq_l f2, 0x10(r4), 0, 0
    ps_muls0 f12, f8, f0
    psq_l f9, 0x10(r5), 0, 0
    ps_muls0 f13, f8, f2
    psq_l f4, 0x20(r4), 0, 0
    psq_l f6, 0x30(r4), 0, 0
    ps_muls0 f30, f8, f4
    psq_l f11, 0x30(r5), 0, 0
    ps_madds1 f12, f9, f0, f12
    psq_l f10, 0x20(r5), 0, 0
    ps_madds1 f13, f9, f2, f13
    ps_madds0 f31, f8, f6, f11
    psq_l f1, 0x8(r4), 1, 0
    ps_madds1 f30, f9, f4, f30
    psq_l f3, 0x18(r4), 1, 0
    ps_madds0 f12, f10, f1, f12
    psq_l f5, 0x28(r4), 1, 0
    ps_madds1 f31, f9, f6, f31
    psq_l f7, 0x38(r4), 1, 0
    ps_madds0 f13, f10, f3, f13
    psq_l f8, 0x8(r5), 1, 0
    psq_st f12, 0x0(r3), 0, 0
    ps_madds0 f30, f10, f5, f30
    ps_madds0 f31, f10, f7, f31
    psq_l f11, 0x38(r5), 1, 0
    psq_st f13, 0x10(r3), 0, 0
    ps_muls0 f12, f8, f0
    psq_l f9, 0x18(r5), 1, 0
    psq_st f30, 0x20(r3), 0, 0
    ps_muls0 f13, f8, f2
    psq_l f10, 0x28(r5), 1, 0
    ps_madds1 f12, f9, f0, f12
    lwz r0, 0xc(r4)
    lwz r4, 0xc(r5)
    ps_madds0 f11, f8, f6, f11
    ps_muls0 f30, f8, f4
    psq_st f31, 0x30(r3), 0, 0
    ps_madds1 f13, f9, f2, f13
    and r4, r0, r4
    ps_madds1 f11, f9, f6, f11
    stw r4, 0xc(r3)
    ps_madds0 f12, f10, f1, f12
    ps_madds1 f8, f9, f4, f30
    ps_madds0 f13, f10, f3, f13
    psq_st f12, 0x8(r3), 1, 0
    ps_madds0 f11, f10, f7, f11
    ps_madds0 f8, f10, f5, f8
    psq_st f13, 0x18(r3), 1, 0
    psq_st f8, 0x28(r3), 1, 0
    psq_st f11, 0x38(r3), 1, 0
    psq_l f31, 0x28(r1), 0, 0
    lfd f31, 0x20(r1)
    psq_l f30, 0x18(r1), 0, 0
    lfd f30, 0x10(r1)
    addi r1, r1, 0x30
    blr
} /* clang-format on */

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
    vLeading.x *= oneMinusCosine;
    vLeading.y *= oneMinusCosine;
    vLeading.z *= oneMinusCosine;

    vScaled.x = unitAxis->y * unitAxis->z;
    vScaled.y = unitAxis->z * unitAxis->x;
    vScaled.z = unitAxis->x * unitAxis->y;
    vScaled.x *= oneMinusCosine;
    vScaled.y *= oneMinusCosine;
    vScaled.z *= oneMinusCosine;

    vCrossed.x = unitAxis->x * sine;
    vCrossed.y = unitAxis->y * sine;
    vCrossed.z = unitAxis->z * sine;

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
    RwReal radians = 0.017453292f * angle;
    RwReal recip = _rwInvSqrt(axis->x * axis->x + axis->y * axis->y + axis->z * axis->z);
    RwV3d unitAxis;

    unitAxis.x = axis->x * recip;
    unitAxis.y = axis->y * recip;
    unitAxis.z = axis->z * recip;
    RwMatrixRotateOneMinusCosineSine(matrix, &unitAxis, 1.0f - (RwReal)cos(radians),
                                     (RwReal)sin(radians), combineOp);
    return matrix;
}

/* Inverts an orthonormal matrix: the transpose of its rotation, and the position rotated back and
 * negated */
static inline RwMatrix *MatrixInvertOrthoNormalized(RwMatrix *dst, const RwMatrix *src) {
    dst->right.x = src->right.x;
    dst->right.y = src->up.x;
    dst->right.z = src->at.x;
    dst->up.x = src->right.y;
    dst->up.y = src->up.y;
    dst->up.z = src->at.y;
    dst->at.x = src->right.z;
    dst->at.y = src->up.z;
    dst->at.z = src->at.z;
    dst->pos.x =
        -(src->pos.x * src->right.x + src->pos.y * src->right.y + src->pos.z * src->right.z);
    dst->pos.y = -(src->pos.x * src->up.x + src->pos.y * src->up.y + src->pos.z * src->up.z);
    dst->pos.z = -(src->pos.x * src->at.x + src->pos.y * src->at.y + src->pos.z * src->at.z);
    dst->flags = rwMATRIXTYPEORTHONORMAL;
    return dst;
}

/* Inverts any matrix: the adjugate over the determinant (the adjugate itself when the determinant
 * is +0.0, tested on its bits), and the position transformed by it and negated */
static inline RwMatrix *MatrixInvertGeneric(RwMatrix *dst, const RwMatrix *src) {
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
        matrix->up.x *= scale->y;
        matrix->up.y *= scale->y;
        matrix->up.z *= scale->y;
        matrix->at.x *= scale->z;
        matrix->at.y *= scale->z;
        matrix->at.z *= scale->z;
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
        matrix->pos.x += translation->x;
        matrix->pos.y += translation->y;
        matrix->pos.z += translation->z;
        break;
    default:
        RWERRORCORE((E_RW_BADPARAM, "Invalid combination type"));
        /* as in the original, the flags are still updated, through the NULL result */
        matrix = NULL;
        break;
    }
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
