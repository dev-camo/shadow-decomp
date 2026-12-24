/* RenderWare GameCube morph targets: writing an atomic's interpolated positions and normals into
 * its instanced data with quantized paired-single loads and stores. The names are those of a
 * debug build of another GameCube game with this version of the library. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <dolphin/os.h>

static asm void _rwDlV3dInterp(register void *dst, register const RwV3d *start,
                               register const RwV3d *end, register const RwReal *t,
                               register RwInt32 numVertices, register RwUInt32 srcSize,
                               register RwUInt32 dstSize, register RwInt32 padding);

/* Sets the GQR6 store setting for positions in a vertex format (their quantization type, and their
 * fraction bits in bits 8-13), or for floats without a format, and stores the component size in
 * *outSize.
 * The compiler expanded this function and the next one in _rxGCInstanceMorphUpdate. The debug build
 * has both as functions of their own, with these names, parameters and variables. */
static void _rwDlV3dInterpPosGQRSetup(RpGameCubeVtxFmt *fmt, RwUInt32 *outSize) {
    /* GX component type to paired-single quantization type, and the component sizes */
    static RwUInt8 vtxFmtTypeConvTable[5] = {4, 6, 5, 7, 0};
    static RwUInt8 vtxFmtSizeConvTable[5] = {1, 1, 2, 2, 4};
    register RwUInt32 gqr = 0; /* an asm operand needs a register */

    if (fmt != NULL) {
        gqr = vtxFmtTypeConvTable[fmt->pos] | (fmt->posFrac << 8);
        *outSize = vtxFmtSizeConvTable[fmt->pos];
    } else {
        *outSize = 4;
    }
    asm { mtspr GQR6, gqr }
}

/* Sets the GQR6 store setting for normals in a vertex format (the quantization type of its normals,
 * and their scale in bits 8-13), or for floats without a format. Stores the component size in
 * *outSize and the size of what follows each normal in *outSkip. */
static void _rwDlV3dInterpNormGQRSetup(RpGameCubeVtxFmt *fmt, RwUInt32 *outSize, RwInt32 *outSkip) {
    register RwUInt32 gqr = 0;

    if (fmt != NULL) {
        RwUInt8 vtxFmtTypeConvTable[5] = {4, 6, 5, 7, 0};
        RwUInt8 vtxFmtSizeConvTable[5] = {1, 1, 2, 2, 4};
        RwUInt8 vtxFmtNormConvTable[5] = {0, 6, 0, 14, 0};

        gqr = (vtxFmtNormConvTable[fmt->norm] << 8) | vtxFmtTypeConvTable[fmt->norm];
        *outSize = vtxFmtSizeConvTable[fmt->norm];
        /* binormals and tangents follow each normal */
        *outSkip = fmt->nbt ? *outSize * 6 : 0;
    } else {
        *outSize = 4;
        *outSkip = 0;
    }
    asm { mtspr GQR6, gqr }
}

/* Writes an atomic's positions, and its normals, interpolated between its interpolator's start
 * and end morph targets into its instanced data, in the vertex format's component types */
void _rxGCInstanceMorphUpdate(RpGeometry *geometry, RxGameCubeVertexBuffer *vbHeader,
                              RpInterpolator *interp) {
    RwUInt32 size;
    RwInt32 skip;
    RwInt32 startMT;
    RwInt32 endMT;
    RwReal scale;
    void *dstPos;
    const RpMorphTarget *morphTarget1;
    const RpMorphTarget *morphTarget2;

    dstPos = vbHeader->attr[0].array;
    startMT = interp->startMorphTarget;
    endMT = interp->endMorphTarget;
    morphTarget1 = &geometry->morphTarget[startMT];
    morphTarget2 = &geometry->morphTarget[endMT];
    scale = interp->recipTime * interp->position;
    _rwDlV3dInterpPosGQRSetup(GAMECUBEVERTEXFORMAT(geometry), &size);
    _rwDlV3dInterp(dstPos, morphTarget1->verts, morphTarget2->verts, &scale, geometry->numVertices,
                   4, size, 0);
    DCFlushRange(vbHeader->attr[0].array, geometry->numVertices * (size * 3));

    if (geometry->flags & rpGEOMETRYNORMALS) {
        void *dstNormals;

        dstNormals = vbHeader->attr[1].array;
        _rwDlV3dInterpNormGQRSetup(GAMECUBEVERTEXFORMAT(geometry), &size, &skip);
        _rwDlV3dInterp(dstNormals, morphTarget1->normals, morphTarget2->normals, &scale,
                       geometry->numVertices, 4, size, skip);
        DCFlushRange(vbHeader->attr[1].array, geometry->numVertices * (skip + size * 3));
    }
    GXInvalidateVtxCache();
}

/* Writes numVertices three-component vectors interpolated between start and end by *t to dst,
 * reading floats and writing in the GQR6 quantization. srcSize is the size of a source component,
 * dstSize that of a destination component, and padding is skipped after each written vector. Two
 * vectors are interpolated per loop iteration, after a single one for an odd count.
 *
 * Hand-written paired-single code, as in the original: the quantizing psq stores have no C form,
 * so this is an asm function rather than a transcription of C. */
static asm void _rwDlV3dInterp(register void *dst, register const RwV3d *start,
                               register const RwV3d *end, register const RwReal *t,
                               register RwInt32 numVertices, register RwUInt32 srcSize,
                               register RwUInt32 dstSize, register RwInt32 padding) {
#ifdef __MWERKS__ // clang-format off
    nofralloc
    andi. r11, numVertices, 0x1
    srawi numVertices, numVertices, 1
    lfs f0, 0(t)
    rotlwi r11, srcSize, 1
    rotlwi r12, dstSize, 1
    subf dst, r12, dst
    subf start, r11, start
    subf end, r11, end
    beq pairs
    psq_lux f1, start, r11, 1, 6
    psq_lux f2, start, srcSize, 0, 6
    psq_lux f3, end, r11, 1, 6
    psq_lux f4, end, srcSize, 0, 6
    ps_sub f3, f3, f1
    ps_sub f4, f4, f2
    ps_madd f1, f3, f0, f1
    ps_madd f2, f4, f0, f2
    psq_stux f1, dst, r12, 1, 6
    psq_stux f2, dst, dstSize, 0, 6
    add dst, dst, padding
pairs:
    cmpwi numVertices, 0
    mtctr numVertices
    blelr
    psq_lux f1, start, r11, 0, 6
    psq_lux f2, start, r11, 0, 6
    psq_lux f3, start, r11, 0, 6
    psq_lux f4, end, r11, 0, 6
    psq_lux f5, end, r11, 0, 6
    psq_lux f6, end, r11, 0, 6
    ps_sub f4, f4, f1
    ps_sub f5, f5, f2
    ps_sub f6, f6, f3
loop:
    ps_madd f7, f4, f0, f1
    psq_lux f1, start, r11, 0, 6
    psq_lux f4, end, r11, 0, 6
    psq_stux f7, dst, r12, 0, 6
    ps_madd f8, f5, f0, f2
    psq_lux f2, start, r11, 0, 6
    psq_lux f5, end, r11, 0, 6
    ps_madd f9, f6, f0, f3
    psq_lux f3, start, r11, 0, 6
    psq_lux f6, end, r11, 0, 6
    psq_stux f8, dst, r12, 1, 6
    add dst, dst, padding
    ps_merge10 f8, f8, f8
    psq_stux f8, dst, dstSize, 1, 6
    psq_stux f9, dst, dstSize, 0, 6
    add dst, dst, padding
    ps_sub f4, f4, f1
    ps_sub f5, f5, f2
    ps_sub f6, f6, f3
    bdnz loop
    blr
#endif // clang-format on
}
