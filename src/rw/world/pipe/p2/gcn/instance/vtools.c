/* RenderWare GameCube vertex arrays: writing the data of the indexed attributes. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>

/* FixedPointScale is a project name for the scale calculation. */
//! @bug The original can shift a signed 1 into the sign bit or beyond the word.
//! Portable builds reproduce PowerPC slw, which uses the low six bits of the count
//! and returns zero for counts 32 through 63. The result is converted as signed.
#ifndef SHADOW_MATCHING

static RwInt32 FixedPointScale(RwUInt32 shift) {
    shift &= 63;
    if (shift >= 32) {
        return 0;
    }
    if (shift == 31) {
        return -2147483647 - 1;
    }
    return 1 << shift;
}

#else
#define FixedPointScale(shift) (1 << (shift))
#endif

/* Writes a set of texture coordinates of the component type and scale that the format has for it */
#define WRITETEXCOORDS(n, compType, fixedPointScale)                                               \
    do {                                                                                           \
        type = (vtxDesc->VCDRegHI >> (2 * (n))) & 3;                                               \
        if (GAMECUBEATTRIBUTEINDEXED(type)) {                                                      \
            fmt = (compType);                                                                      \
            scale = (fixedPointScale);                                                             \
            _rwGCNVtxFmtInstTex(vtxBufHeader->attr[count].array, vtxBufData->data[i], fmt, scale,  \
                                vtxBufData->num[i], vtxBufHeader->attr[count].stride);             \
            count++;                                                                               \
        }                                                                                          \
    } while (0)

/* Writes the arrays of the indexed attributes through their vertex descriptors; positions are
 * made relative to the origin */
void _rwGCNVertexBufferFill(rwVertexDescriptor *vtxDesc, RxGameCubeVertexBuffer *vtxBufHeader,
                            rwGCNVertexBufferData *vtxBufData, RwBool cmpNrm,
                            const RwV3d *posOrigin) {
    RwUInt32 count = 0;
    RwUInt32 i;

    for (i = GX_VA_POS; i < GX_VA_TEX7 + 1; i++) {
        RwUInt32 fmt;
        RwReal scale;
        RwUInt32 type;

        switch (i) {
        case GX_VA_POS:
            type = (vtxDesc->VCDRegLO >> 9) & 3;
            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                RwUInt32 cnt = vtxDesc->VATRegA & 1;

                if (cnt == GX_POS_XYZ) {
                    fmt = (vtxDesc->VATRegA >> 1) & 7;
                    scale = FixedPointScale((vtxDesc->VATRegA >> 4) & 0x1F);
                    _rwGCNVtxFmtInstPos3D(vtxBufHeader->attr[count].array, vtxBufData->data[i], fmt,
                                          scale, vtxBufData->num[i],
                                          vtxBufHeader->attr[count].stride, posOrigin);
                    count++;
                }
            }
            break;
        case GX_VA_NRM:
            type = (vtxDesc->VCDRegLO >> 11) & 3;
            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                RwUInt32 cnt = (vtxDesc->VATRegA >> 9) & 1;

                fmt = (vtxDesc->VATRegA >> 10) & 7;
                if (cnt == GX_NRM_NBT) {
                    if (!cmpNrm) {
                        _rwGCNVtxFmtInstNBT(vtxBufHeader->attr[count].array, vtxBufData->data[i],
                                            fmt, vtxBufData->num[i],
                                            vtxBufHeader->attr[count].stride);
                    } else {
                        _rwGCNVtxFmtInstNBTCmp(vtxBufHeader->attr[count].array, vtxBufData->data[i],
                                               fmt, vtxBufData->num[i],
                                               vtxBufHeader->attr[count].stride);
                    }
                } else if (!cmpNrm) {
                    _rwGCNVtxFmtInstNrm(vtxBufHeader->attr[count].array, vtxBufData->data[i], fmt,
                                        vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                } else {
                    _rwGCNVtxFmtInstNrmCmp(vtxBufHeader->attr[count].array, vtxBufData->data[i],
                                           fmt, vtxBufData->num[i],
                                           vtxBufHeader->attr[count].stride);
                }
                count++;
            }
            break;
        case GX_VA_CLR0:
        case GX_VA_CLR1:
            type = (vtxDesc->VCDRegLO >> ((i - GX_VA_CLR0) * 2 + 13)) & 3;
            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                fmt = (vtxDesc->VATRegA >> ((i - GX_VA_CLR0) * 4 + 14)) & 7;
                _rwGCNVtxFmtInstClr(vtxBufHeader->attr[count].array, vtxBufData->data[i], fmt,
                                    vtxBufData->num[i], vtxBufHeader->attr[count].stride);
                count++;
            }
            break;
        /* Except for sets 0 and 4 to 7 the original masks the scale instead of the fraction
         * field, (1 << (fmt >> shift)) & 0x1F (sic). */
        case GX_VA_TEX0:
            WRITETEXCOORDS(0, (vtxDesc->VATRegA >> 22) & 7,
                           FixedPointScale((vtxDesc->VATRegA >> 25) & 0x1F));
            break;
        case GX_VA_TEX1:
            WRITETEXCOORDS(1, (vtxDesc->VATRegB >> 1) & 7,
                           FixedPointScale(vtxDesc->VATRegB >> 4) & 0x1F);
            break;
        case GX_VA_TEX2:
            WRITETEXCOORDS(2, (vtxDesc->VATRegB >> 10) & 7,
                           FixedPointScale(vtxDesc->VATRegB >> 13) & 0x1F);
            break;
        case GX_VA_TEX3:
            WRITETEXCOORDS(3, (vtxDesc->VATRegB >> 19) & 7,
                           FixedPointScale(vtxDesc->VATRegB >> 22) & 0x1F);
            break;
        case GX_VA_TEX4:
            WRITETEXCOORDS(4, (vtxDesc->VATRegB >> 28) & 7,
                           FixedPointScale(vtxDesc->VATRegC & 0x1F));
            break;
        case GX_VA_TEX5:
            WRITETEXCOORDS(5, (vtxDesc->VATRegC >> 6) & 7,
                           FixedPointScale((vtxDesc->VATRegC >> 9) & 0x1F));
            break;
        case GX_VA_TEX6:
            WRITETEXCOORDS(6, (vtxDesc->VATRegC >> 15) & 7,
                           FixedPointScale((vtxDesc->VATRegC >> 18) & 0x1F));
            break;
        case GX_VA_TEX7:
            WRITETEXCOORDS(7, (vtxDesc->VATRegC >> 24) & 7,
                           FixedPointScale((vtxDesc->VATRegC >> 27) & 0x1F));
            break;
        }
    }
}
