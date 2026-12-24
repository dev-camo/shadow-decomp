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

/* Writes texture coordinate sets whose component type and scale occupy the same VAT word.
 * Matching workaround: the byte local matches the vertex format's texCoord. Using the component
 * expression directly changes seven words per set. Revisit if the original component type or
 * texture coordinate writer is recovered. */
#define WRITETEXCOORDS(n, compType, scale)                                                         \
    do {                                                                                           \
        RwUInt32 type = (builder->VCDRegHI >> (2 * (n))) & 3;                                      \
                                                                                                   \
        if (GAMECUBEATTRIBUTEINDEXED(type)) {                                                      \
            RwUInt8 componentType = (compType);                                                    \
                                                                                                   \
            _rwGCNVtxFmtInstTex(instance->attr[numDescriptors].array, source->data[attribute],     \
                                componentType, source->num[attribute],                             \
                                instance->attr[numDescriptors].stride, (scale));                   \
            numDescriptors++;                                                                      \
        }                                                                                          \
    } while (0)

/* Writes the arrays of the indexed attributes through their vertex descriptors; positions are
 * made relative to the origin */
void _rwGCNVertexBufferFill(rwVertexDescriptor *builder, RxGameCubeVertexBuffer *instance,
                            rwGCNVertexBufferData *source, RwBool compressedNormals,
                            const RwV3d *origin) {
    RwInt32 numDescriptors = 0;
    RwUInt32 attribute;

    for (attribute = GX_VA_POS; attribute < GX_VA_TEX7 + 1; attribute++) {
        switch (attribute) {
        case GX_VA_POS: {
            RwUInt32 type = (builder->VCDRegLO >> 9) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                RwUInt32 vat = builder->VATRegA;

                if ((vat & 1) == GX_POS_XYZ) {
                    _rwGCNVtxFmtInstPos3D(instance->attr[numDescriptors].array,
                                          source->data[attribute], (vat >> 1) & 7,
                                          source->num[attribute],
                                          instance->attr[numDescriptors].stride, origin,
                                          FixedPointScale((vat >> 4) & 0x1F));
                    numDescriptors++;
                }
            }
            break;
        }
        case GX_VA_NRM: {
            RwUInt32 type = (builder->VCDRegLO >> 11) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                RwUInt32 vat = builder->VATRegA;
                RwInt32 compType = (vat >> 10) & 7;
                if (((vat >> 9) & 1) == GX_NRM_NBT) {
                    if (!compressedNormals) {
                        _rwGCNVtxFmtInstNBT(
                            instance->attr[numDescriptors].array, source->data[attribute], compType,
                            source->num[attribute], instance->attr[numDescriptors].stride);
                    } else {
                        _rwGCNVtxFmtInstNBTCmp(
                            instance->attr[numDescriptors].array, source->data[attribute], compType,
                            source->num[attribute], instance->attr[numDescriptors].stride);
                    }
                } else if (!compressedNormals) {
                    _rwGCNVtxFmtInstNrm(instance->attr[numDescriptors].array,
                                        source->data[attribute], compType, source->num[attribute],
                                        instance->attr[numDescriptors].stride);
                } else {
                    _rwGCNVtxFmtInstNrmCmp(
                        instance->attr[numDescriptors].array, source->data[attribute], compType,
                        source->num[attribute], instance->attr[numDescriptors].stride);
                }
                numDescriptors++;
            }
            break;
        }
        case GX_VA_CLR0:
        case GX_VA_CLR1: {
            RwUInt32 type = (builder->VCDRegLO >> ((attribute - GX_VA_CLR0) * 2 + 13)) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                _rwGCNVtxFmtInstClr(instance->attr[numDescriptors].array, source->data[attribute],
                                    (builder->VATRegA >> ((attribute - GX_VA_CLR0) * 4 + 14)) & 7,
                                    source->num[attribute], instance->attr[numDescriptors].stride);
                numDescriptors++;
            }
            break;
        }
        /* Except for sets 0 and 4 to 7 the original masks the scale instead of the fraction
         * field, (1 << (vat >> shift)) & 0x1F (sic). */
        case GX_VA_TEX0:
            WRITETEXCOORDS(0, (builder->VATRegA >> 22) & 7,
                           FixedPointScale((builder->VATRegA >> 25) & 0x1F));
            break;
        case GX_VA_TEX1:
            WRITETEXCOORDS(1, (builder->VATRegB >> 1) & 7,
                           FixedPointScale(builder->VATRegB >> 4) & 0x1F);
            break;
        case GX_VA_TEX2:
            WRITETEXCOORDS(2, (builder->VATRegB >> 10) & 7,
                           FixedPointScale(builder->VATRegB >> 13) & 0x1F);
            break;
        case GX_VA_TEX3:
            WRITETEXCOORDS(3, (builder->VATRegB >> 19) & 7,
                           FixedPointScale(builder->VATRegB >> 22) & 0x1F);
            break;
        case GX_VA_TEX4: {
            /* Matching workaround: only set 4 takes its type and scale from different VAT
             * words. Using WRITETEXCOORDS here changes eight instructions. Revisit with
             * the original texture coordinate writer. */
            RwUInt32 type = (builder->VCDRegHI >> 8) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                _rwGCNVtxFmtInstTex(instance->attr[numDescriptors].array, source->data[attribute],
                                    (builder->VATRegB >> 28) & 7, source->num[attribute],
                                    instance->attr[numDescriptors].stride,
                                    FixedPointScale(builder->VATRegC & 0x1F));
                numDescriptors++;
            }
            break;
        }
        case GX_VA_TEX5:
            WRITETEXCOORDS(5, (builder->VATRegC >> 6) & 7,
                           FixedPointScale((builder->VATRegC >> 9) & 0x1F));
            break;
        case GX_VA_TEX6:
            WRITETEXCOORDS(6, (builder->VATRegC >> 15) & 7,
                           FixedPointScale((builder->VATRegC >> 18) & 0x1F));
            break;
        case GX_VA_TEX7:
            WRITETEXCOORDS(7, (builder->VATRegC >> 24) & 7,
                           FixedPointScale((builder->VATRegC >> 27) & 0x1F));
            break;
        }
    }
}
