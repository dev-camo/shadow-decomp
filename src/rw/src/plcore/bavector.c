/* RenderWare vectors: lengths and normalization through square root lookup tables, and
 * transforming points and vectors by matrices. */
#include "rw/rwcore.h"
#include <math.h>
#include "layout_check.h"

/* Each table has an entry for each of the 4096 values the top 11 mantissa bits and the lowest
 * exponent bit can take; an entry is the mantissa and the low exponent bits of the result */
#define rwSQRTTABLEENTRIES 0x1000
#define rwSQRTTABLESIZE (rwSQRTTABLEENTRIES * sizeof(RwSplitBits))

/* The engine globals of the vector module */
typedef struct rwVectorGlobals {
    /* 0x0 */ RwSplitBits *SqrtTab;
    /* 0x4 */ RwSplitBits *InvSqrtTab;
} rwVectorGlobals;
CHECK_SIZEOF(rwVectorGlobals, 0x8);

#define RWVECTORGLOBAL(var)                                                                        \
    (RWPLUGINOFFSET(rwVectorGlobals, RwEngineInstance, vectorModule.globalsOffset)->var)

static RwModuleInfo vectorModule;

/* The square root as the original's inlined C library sqrtf computes it here: two Newton steps
 * from the reciprocal square root estimate, and NaN for a negative value (inferred) */
static inline float VectorSqrtf(float x) {
#ifdef __MWERKS__
    static const double _half = 0.5;
    static const double _three = 3.0;

    if (x > 0.0f) {
        double guess = __frsqrte((double)x);

        guess = _half * guess * (_three - guess * guess * x);
        guess = _half * guess * (_three - guess * guess * x);
        return (float)(x * guess);
    } else if (x < 0.0) {
        return NAN;
    }
    return x;
#else
    return sqrtf(x);
#endif
}

/* The table functions are not declared inline: the compiler expands them in _rwVectorOpen and
 * _rwVectorClose, but it also generates them here, before the functions that use 0.0f, and so the
 * file's constants start with the tables' 1.0f as in the original. The linker drops these
 * copies. */

/* Frees the square root table */
static void SqrtTableDestroy(void) {
    if (RWVECTORGLOBAL(SqrtTab) != NULL) {
        RwFree(RWVECTORGLOBAL(SqrtTab));
        RWVECTORGLOBAL(SqrtTab) = NULL;
    }
}

/* Builds the square root table: for each value of the exponent's lowest bit and the top mantissa
 * bits, the bits of the root, less the exponent that the lookup adds back. The roots of [2, 4) come
 * first, those of [1, 2) in the second half.
 *
 * The original reads the root's bits through one member of the union and writes them through the
 * other, which gives both values a stack slot of their own; which member it reads is not known. */
static RwBool SqrtTableCreate(void) {
    RwUInt32 i;
    RwSplitBits *SqrtTab2to4;
    RwSplitBits *SqrtTab1to2;
    RwSplitBits spIn;
    RwSplitBits spOut;

    SqrtTab2to4 = RwMalloc(rwSQRTTABLESIZE, rwMEMHINTDUR_GLOBAL | rwID_VECTORMODULE);
    if (SqrtTab2to4 == NULL) {
        RWERRORCORE((E_RW_NOMEM, rwSQRTTABLESIZE));
        return FALSE;
    }
    SqrtTab1to2 = SqrtTab2to4 + rwSQRTTABLEENTRIES / 2;

    spIn.nReal = 1.0f;
    for (i = 0; i < rwSQRTTABLEENTRIES / 2; i++) {
        spOut.nReal = VectorSqrtf(spIn.nReal);
        /* cppcheck-suppress overlappingWriteUnion ; the difference is computed before the store */
        spOut.nInt = spOut.nUInt - 0x1FC00000;
        SqrtTab1to2[i].nUInt = spOut.nUInt;
        spIn.nUInt += 0x1000;
    }
    for (i = 0; i < rwSQRTTABLEENTRIES / 2; i++) {
        spOut.nReal = VectorSqrtf(spIn.nReal);
        /* cppcheck-suppress overlappingWriteUnion ; as above */
        spOut.nInt = spOut.nUInt - 0x20000000;
        SqrtTab2to4[i].nUInt = spOut.nUInt;
        spIn.nUInt += 0x1000;
    }

    RWVECTORGLOBAL(SqrtTab) = SqrtTab2to4;
    return TRUE;
}

/* Frees the reciprocal square root table */
static void InvSqrtTableDestroy(void) {
    if (RWVECTORGLOBAL(InvSqrtTab) != NULL) {
        RwFree(RWVECTORGLOBAL(InvSqrtTab));
        RWVECTORGLOBAL(InvSqrtTab) = NULL;
    }
}

/* Builds the reciprocal square root table likewise */
static RwBool InvSqrtTableCreate(void) {
    RwUInt32 i;
    RwSplitBits *InvSqrtTab1to2;
    RwSplitBits *InvSqrtTab2to4;
    RwSplitBits spIn;
    RwSplitBits spOut;

    InvSqrtTab2to4 = RwMalloc(rwSQRTTABLESIZE, rwMEMHINTDUR_GLOBAL | rwID_VECTORMODULE);
    if (InvSqrtTab2to4 == NULL) {
        RWERRORCORE((E_RW_NOMEM, rwSQRTTABLESIZE));
        return FALSE;
    }
    InvSqrtTab1to2 = InvSqrtTab2to4 + rwSQRTTABLEENTRIES / 2;

    spIn.nReal = 1.0f;
    for (i = 0; i < rwSQRTTABLEENTRIES / 2; i++) {
        spOut.nReal = 1.0f / VectorSqrtf(spIn.nReal);
        /* cppcheck-suppress overlappingWriteUnion ; as above */
        spOut.nInt = spOut.nUInt - 0x20000000;
        InvSqrtTab1to2[i].nUInt = spOut.nUInt;
        spIn.nUInt += 0x1000;
    }
    for (i = 0; i < rwSQRTTABLEENTRIES / 2; i++) {
        spOut.nReal = 1.0f / VectorSqrtf(spIn.nReal);
        /* cppcheck-suppress overlappingWriteUnion ; as above */
        spOut.nInt = spOut.nUInt - 0x1FC00000;
        InvSqrtTab2to4[i].nUInt = spOut.nUInt;
        spIn.nUInt += 0x1000;
    }

    RWVECTORGLOBAL(InvSqrtTab) = InvSqrtTab2to4;
    return TRUE;
}

/* Normalizes a vector, returning its length; a zero length reports an error */
RwReal RwV3dNormalize(RwV3d *out, const RwV3d *in) {
    RwReal length;
    RwReal length2 = RwV3dDotProduct(in, in);
    RwReal recip;

    length = _rwSqrt(length2);
    recip = _rwInvSqrt(length2);
    RwV3dScale(out, in, recip);
    if (length <= 0.0f) {
        RWERRORCORE((E_RW_ZEROLENGTH));
    }
    return length;
}

RwReal RwV3dLength(const RwV3d *in) {
    RwReal length = _rwSqrt(RwV3dDotProduct(in, in));

    return length;
}

/* The square root, looked up from the exponent and the top mantissa bits */
RwReal _rwSqrt(RwReal num) {
    RwSplitBits result;

    result.nReal = num;
    if (result.nUInt != 0) {
        const RwSplitBits *const SqrtTab = RWVECTORGLOBAL(SqrtTab);

        result.nUInt += 0x800;
        result.nUInt =
            ((result.nUInt >> 1) & 0x3FC00000) + SqrtTab[(result.nUInt >> 12) & 0xFFF].nUInt;
    }
    return result.nReal;
}

/* The reciprocal square root, looked up likewise */
RwReal _rwInvSqrt(RwReal num) {
    RwSplitBits result;

    result.nReal = num;
    if (result.nUInt != 0) {
        const RwSplitBits *const InvSqrtTab = RWVECTORGLOBAL(InvSqrtTab);

        result.nUInt += 0x800;
        result.nUInt =
            ((~result.nUInt >> 1) & 0x3FC00000) + InvSqrtTab[(result.nUInt >> 12) & 0xFFF].nUInt;
    }
    return result.nReal;
}

RwReal RwV2dLength(const RwV2d *v) {
    return _rwSqrt(v->x * v->x + v->y * v->y);
}

/* Transforms a point by a matrix */
RwV3d *RwV3dTransformPoint(RwV3d *pointOut, const RwV3d *pointIn, const RwMatrix *matrix) {
#ifdef __MWERKS__
    register RwV3d *__pntsOut = pointOut;
    register const RwV3d *__pntsIn = pointIn;
    register const RwMatrix *__matrix = matrix;

    // clang-format off
    asm {
        psq_l f8, 0x0(__pntsIn), 0, 0
        psq_l f0, 0x0(__matrix), 0, 0
        psq_l f6, 0x30(__matrix), 0, 0
        psq_l f1, 0x8(__matrix), 1, 0
        psq_l f7, 0x38(__matrix), 1, 0
        ps_madds0 f10, f0, f8, f6
        psq_l f2, 0x10(__matrix), 0, 0
        ps_madds0 f11, f1, f8, f7
        psq_l f3, 0x18(__matrix), 1, 0
        ps_madds1 f10, f2, f8, f10
        psq_l f9, 0x8(__pntsIn), 1, 0
        psq_l f4, 0x20(__matrix), 0, 0
        ps_madds1 f11, f3, f8, f11
        ps_madds0 f10, f4, f9, f10
        psq_l f5, 0x28(__matrix), 1, 0
        ps_madds0 f11, f5, f9, f11
        psq_st f10, 0x0(__pntsOut), 0, 0
        psq_st f11, 0x8(__pntsOut), 1, 0
    }
    // clang-format on
#else
    /* Follow the paired-single multiply-add order. Finish all three components before writing
     * the result because the camera transforms its corners in place. */
    RwV3d result;

    result.x = fmaf(matrix->right.x, pointIn->x, matrix->pos.x);
    result.y = fmaf(matrix->right.y, pointIn->x, matrix->pos.y);
    result.z = fmaf(matrix->right.z, pointIn->x, matrix->pos.z);
    result.x = fmaf(matrix->up.x, pointIn->y, result.x);
    result.y = fmaf(matrix->up.y, pointIn->y, result.y);
    result.z = fmaf(matrix->up.z, pointIn->y, result.z);
    result.x = fmaf(matrix->at.x, pointIn->z, result.x);
    result.y = fmaf(matrix->at.y, pointIn->z, result.y);
    result.z = fmaf(matrix->at.z, pointIn->z, result.z);
    *pointOut = result;
#endif
    return pointOut;
}

/* Transforms points by a matrix. The assembly loop requires a positive count and loads one point
 * beyond the last; the portable loop reads only the requested points. */
RwV3d *RwV3dTransformPoints(RwV3d *pointsOut, const RwV3d *pointsIn, RwInt32 numPoints,
                            const RwMatrix *matrix) {
#ifdef __MWERKS__
    register RwV3d *__pntsOut = pointsOut;
    register const RwV3d *__pntsIn = pointsIn;
    register RwInt32 __count = numPoints;
    register const RwMatrix *__matrix = matrix;

    // clang-format off
    asm {
        mtctr __count
        psq_l f0, 0x0(__matrix), 0, 0
        psq_l f1, 0x8(__matrix), 1, 0
        subi __pntsOut, __pntsOut, 0x4
        psq_l f6, 0x30(__matrix), 0, 0
        psq_l f7, 0x38(__matrix), 1, 0
        psq_l f8, 0x0(__pntsIn), 0, 0
        psq_lu f9, 0x8(__pntsIn), 1, 0
        psq_l f2, 0x10(__matrix), 0, 0
        psq_l f3, 0x18(__matrix), 1, 0
        psq_l f4, 0x20(__matrix), 0, 0
        psq_l f5, 0x28(__matrix), 1, 0
    loop:
        ps_madds0 f10, f0, f8, f6
        ps_madds0 f11, f1, f8, f7
        ps_madds1 f10, f2, f8, f10
        ps_madds1 f11, f3, f8, f11
        psq_lu f8, 0x4(__pntsIn), 0, 0
        ps_madds0 f10, f4, f9, f10
        ps_madds0 f11, f5, f9, f11
        psq_lu f9, 0x8(__pntsIn), 1, 0
        psq_stu f10, 0x4(__pntsOut), 0, 0
        psq_stu f11, 0x8(__pntsOut), 1, 0
        bdnz loop
    }
    // clang-format on
#else
    RwInt32 i;

    for (i = 0; i < numPoints; i++) {
        RwV3dTransformPoint(&pointsOut[i], &pointsIn[i], matrix);
    }
#endif
    return pointsOut;
}

/* Transforms a vector by a matrix, without the matrix's translation */
RwV3d *RwV3dTransformVector(RwV3d *vectorOut, const RwV3d *vectorIn, const RwMatrix *matrix) {
#ifdef __MWERKS__
    register RwV3d *__vecsOut = vectorOut;
    register const RwV3d *__vecsIn = vectorIn;
    register const RwMatrix *__matrix = matrix;

    // clang-format off
    asm {
        psq_l f6, 0x0(__vecsIn), 0, 0
        psq_l f0, 0x0(__matrix), 0, 0
        psq_l f1, 0x8(__matrix), 1, 0
        ps_muls0 f10, f0, f6
        psq_l f2, 0x10(__matrix), 0, 0
        ps_muls0 f11, f1, f6
        psq_l f3, 0x18(__matrix), 1, 0
        psq_l f7, 0x8(__vecsIn), 1, 0
        ps_madds1 f10, f2, f6, f10
        psq_l f4, 0x20(__matrix), 0, 0
        ps_madds1 f11, f3, f6, f11
        psq_l f5, 0x28(__matrix), 1, 0
        ps_madds0 f10, f4, f7, f10
        ps_madds0 f11, f5, f7, f11
        psq_st f10, 0x0(__vecsOut), 0, 0
        psq_st f11, 0x8(__vecsOut), 1, 0
    }
    // clang-format on
#else
    RwV3d result;

    result.x = matrix->right.x * vectorIn->x;
    result.y = matrix->right.y * vectorIn->x;
    result.z = matrix->right.z * vectorIn->x;
    result.x = fmaf(matrix->up.x, vectorIn->y, result.x);
    result.y = fmaf(matrix->up.y, vectorIn->y, result.y);
    result.z = fmaf(matrix->up.z, vectorIn->y, result.z);
    result.x = fmaf(matrix->at.x, vectorIn->z, result.x);
    result.y = fmaf(matrix->at.y, vectorIn->z, result.y);
    result.z = fmaf(matrix->at.z, vectorIn->z, result.z);
    *vectorOut = result;
#endif
    return vectorOut;
}

void *_rwVectorClose(void *instance, RwInt32 offset, RwInt32 size) {
    InvSqrtTableDestroy();
    SqrtTableDestroy();
    vectorModule.numInstances--;
    return instance;
}

void *_rwVectorOpen(void *instance, RwInt32 offset, RwInt32 size) {
    vectorModule.globalsOffset = offset;
    if (!SqrtTableCreate()) {
        return NULL;
    }
    if (!InvSqrtTableCreate()) {
        return NULL;
    }
    vectorModule.numInstances++;
    return instance;
}
