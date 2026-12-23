/* RenderWare GameCube display list filling: splitting a mesh's indices into triangle strips at
 * degenerate triangles, and writing a mesh's display list: a 3-byte header per strip followed by
 * each vertex's attributes, as indices or as direct data. The names of the parameters and variables
 * are those of a debug build of another GameCube game with this version of the library. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>

/* Whether the triangle of three indices has distinct vertices */
#define TRIANGLEVALID(a, b, c) ((a) != (b) && (a) != (c) && (b) != (c))

/* Counts the triangle strips of a mesh's indices and the indices they take: a strip continues while
 * its triangles are valid. With preserveWindingOrder every strip starts at an even triangle, which
 * keeps its winding: a strip that would start at an odd one starts a triangle earlier, and a single
 * degenerate triangle before an odd one stays in the strip */
void _rwGCNTriStripGetStats(RxVertexIndex *indices, RwUInt32 numIndices, RwUInt32 *numStripsOut,
                            RwUInt32 *numIndicesOut, RwBool preserveWindingOrder) {
    RwUInt32 length;
    RwUInt32 i;

    *numStripsOut = 0;
    *numIndicesOut = 0;
    length = 0;
    for (i = 0; i < numIndices - 2; i++) {
        if (TRIANGLEVALID(indices[i], indices[i + 1], indices[i + 2])) {
            if (length == 0 && (i & 1) && preserveWindingOrder) {
                length = 2;
            } else {
                length++;
            }
        } else if (length != 0) {
            if (preserveWindingOrder && i < numIndices - 3) {
                if (TRIANGLEVALID(indices[i + 1], indices[i + 2], indices[i + 3])) {
                    if (((i + 1) & 1) == 0) {
                        *numIndicesOut += length + 2;
                        length = 0;
                        (*numStripsOut)++;
                    } else {
                        length++;
                    }
                } else {
                    *numIndicesOut += length + 2;
                    length = 0;
                    (*numStripsOut)++;
                }
            } else {
                *numIndicesOut += length + 2;
                length = 0;
                (*numStripsOut)++;
            }
        }
    }
    if (length != 0) {
        *numIndicesOut += length + 2;
        (*numStripsOut)++;
    }
}

/* Writes indices of a GX index type at a stride. The compiler expanded this function in
 * _rwGCNInstanceIndices. A debug build of another GameCube game with this version of the library
 * has it as a function of its own, with this name and these parameters. It is not static there;
 * this game has no copy of it. */
static inline void _rwGCNInstanceIndicesCopy(RxVertexIndex *indices, RwUInt32 numIndices,
                                             RwUInt32 stride, RwUInt32 indexType, void *memory) {
    if (indexType == GX_INDEX8) {
        RwUInt32 i;

        for (i = 0; i < numIndices; i++) {
            *(RwUInt8 *)memory = *indices++;
            memory = (RwUInt8 *)memory + stride;
        }
    } else if (indexType == GX_INDEX16) {
        RwUInt32 i;

        for (i = 0; i < numIndices; i++) {
            *(RwUInt16 *)memory = *indices++;
            memory = (RwUInt8 *)memory + stride;
        }
    }
}

/* Ends the current strip at index i: writes its indices after its header */
#define ENDSTRIPINDICES()                                                                          \
    do {                                                                                           \
        _rwGCNInstanceIndicesCopy(indices + (i - length), length + 2, stride, indexType,           \
                                  (RwUInt8 *)memory + numStripsWritten * 3 +                       \
                                      numIndicesWritten * stride);                                 \
        numIndicesWritten += length + 2;                                                           \
        numStripsWritten++;                                                                        \
        length = 0;                                                                                \
    } while (0)

/* Writes one attribute's indices into a mesh's display list, split into the triangle strips that
 * the position indices give, each after its 3-byte header */
void _rwGCNInstanceIndices(RxVertexIndex *posIndices, RxVertexIndex *indices, RwUInt32 numIndices,
                           RwBool removeDegen, RwUInt32 stride, RwUInt32 indexType,
                           RwBool preserveWindingOrder, void *memory) {
    RwUInt32 numStripsWritten = 0;
    RwUInt32 numIndicesWritten = 0;
    RwUInt32 length = 0;
    RwUInt32 i;

    if (removeDegen) {
        for (i = 0; i < numIndices - 2; i++) {
            if (TRIANGLEVALID(posIndices[i], posIndices[i + 1], posIndices[i + 2])) {
                if (length == 0 && (i & 1) && preserveWindingOrder) {
                    length = 2;
                } else {
                    length++;
                }
            } else if (length != 0) {
                if (preserveWindingOrder && i < numIndices - 3) {
                    if (TRIANGLEVALID(posIndices[i + 1], posIndices[i + 2], posIndices[i + 3])) {
                        if (((i + 1) & 1) == 0) {
                            ENDSTRIPINDICES();
                        } else {
                            length++;
                        }
                    } else {
                        ENDSTRIPINDICES();
                    }
                } else {
                    ENDSTRIPINDICES();
                }
            }
        }
        if (length != 0) {
            _rwGCNInstanceIndicesCopy(indices + (i - length), length + 2, stride, indexType,
                                      (RwUInt8 *)memory + numStripsWritten * 3 +
                                          numIndicesWritten * stride);
        }
    } else {
        _rwGCNInstanceIndicesCopy(indices, numIndices, stride, indexType, memory);
    }
}

/* Ends the current strip at index i: writes its header */
#define ENDSTRIPHEADER()                                                                           \
    do {                                                                                           \
        RwUInt8 *header = (RwUInt8 *)memory + numStripsWritten * 3 + numIndicesWritten * stride;   \
                                                                                                   \
        header[0] = primTypeVAT;                                                                   \
        *(RwUInt16 *)(header + 1) = length + 2;                                                    \
        numIndicesWritten += length + 2;                                                           \
        numStripsWritten++;                                                                        \
        length = 0;                                                                                \
    } while (0)

/* Writes the 3-byte headers of a mesh's display list: the GX primitive and its vertex count, for
 * each triangle strip or for the whole mesh */
static void WriteHeaders(RxVertexIndex *posIndices, RwUInt32 numIndices, RwBool removeDegen,
                         RwUInt32 stride, RwUInt8 primTypeVAT, RwBool preserveWindingOrder,
                         void *memory) {
    RwUInt32 i;
    RwUInt32 numStripsWritten = 0;
    RwUInt32 numIndicesWritten = 0;
    RwUInt32 length = 0;

    if (removeDegen) {
        for (i = 0; i < numIndices - 2; i++) {
            if (TRIANGLEVALID(posIndices[i], posIndices[i + 1], posIndices[i + 2])) {
                if (length == 0 && (i & 1) && preserveWindingOrder) {
                    length = 2;
                } else {
                    length++;
                }
            } else if (length != 0) {
                if (preserveWindingOrder && i < numIndices - 3) {
                    if (TRIANGLEVALID(posIndices[i + 1], posIndices[i + 2], posIndices[i + 3])) {
                        if (((i + 1) & 1) == 0) {
                            ENDSTRIPHEADER();
                        } else {
                            length++;
                        }
                    } else {
                        ENDSTRIPHEADER();
                    }
                } else {
                    ENDSTRIPHEADER();
                }
            }
        }
        if (length != 0) {
            RwUInt8 *header = (RwUInt8 *)memory + numStripsWritten * 3 + numIndicesWritten * stride;

            header[0] = primTypeVAT;
            *(RwUInt16 *)(header + 1) = length + 2;
        }
    } else {
        RwUInt8 *header = memory;

        header[0] = primTypeVAT;
        *(RwUInt16 *)(header + 1) = numIndices;
    }
}

/* Writes the indices of an indexed attribute into the display list and adds the bytes they take
 * per vertex (one for GX_INDEX8, two for GX_INDEX16) to offset; the direct attributes are written
 * by the callers */
#define FILLINDEXED(offset, type)                                                                  \
    do {                                                                                           \
        if ((type) != GX_NONE) {                                                                   \
            _rwGCNInstanceIndices(displayListData->indices[GX_VA_POS],                             \
                                  displayListData->indices[i], numIndices, removeDegen, stride,    \
                                  (type), preserveWindingOrder, memory);                           \
            if ((type) == GX_INDEX8) {                                                             \
                (offset) += 1;                                                                     \
            } else if ((type) == GX_INDEX16) {                                                     \
                (offset) += 2;                                                                     \
            }                                                                                      \
        }                                                                                          \
    } while (0)

/* Fills texture coordinate set n, whose descriptor type is at bit 2 * n of the VCD high register,
 * with its component type and the fixed point scale from the VAT */
#define FILLTEXCOORDS(offset, n, componentType, fixedPointScale)                                   \
    do {                                                                                           \
        type = (vtxDesc->vcd[1] >> (2 * (n))) & 3;                                                 \
        if (type == GX_DIRECT) {                                                                   \
            fmt = (componentType);                                                                 \
            scale = (fixedPointScale);                                                             \
            _rwGCNVtxFmtInstTex(memory, displayListData->indices[i], fmt, numIndices, stride,      \
                                scale);                                                            \
            (offset) += rwGCNTexGetSize(vtxDesc, n);                                               \
        } else {                                                                                   \
            FILLINDEXED(offset, type);                                                             \
        }                                                                                          \
    } while (0)

/* The fixed point scale of a texture coordinate set from its VAT fraction field. Except for set 0
 * the original masks the scale instead of the field, (1 << (vat >> shift)) & 0x1F (sic). */
#define TEXSCALE(vat, shift) ((1 << ((vat) >> (shift))) & 0x1F)

/* Writes a mesh's display list: the strip headers, then each vertex's attributes in GX order */
void _rwGCNDisplayListFill(RpGameCubeVertexDescBuilder *vtxDesc, RpGameCubeDisplayList *displayList,
                           RpGameCubeIndexSource *displayListData, RwUInt32 numIndices,
                           RwBool removeDegen, RwUInt32 stride, RwBool preserveWindingOrder,
                           RwUInt8 primTypeVAT, const RwV3d *posOrigin) {
    RwUInt32 offset;
    RwUInt32 type; /* of the attribute's descriptor */
    RwUInt32 fmt;  /* the component type */
    RwReal scale;
    RwUInt32 i; /* the attribute */

    WriteHeaders(displayListData->indices[GX_VA_POS], numIndices, removeDegen, stride, primTypeVAT,
                 preserveWindingOrder, displayList->data);
    /* the vertex attributes, which come before the array attributes, after the strip's header */
    for (i = GX_VA_PNMTXIDX, offset = 3; i < GX_POS_MTX_ARRAY; i++) {
        void *memory = (RwUInt8 *)displayList->data + offset;

        switch (i) {
        case GX_VA_PNMTXIDX:
        case GX_VA_TEX0MTXIDX:
        case GX_VA_TEX1MTXIDX:
        case GX_VA_TEX2MTXIDX:
        case GX_VA_TEX3MTXIDX:
        case GX_VA_TEX4MTXIDX:
        case GX_VA_TEX5MTXIDX:
        case GX_VA_TEX6MTXIDX:
        case GX_VA_TEX7MTXIDX:
            if ((1 << i) & vtxDesc->vcd[0]) {
                _rwGCNInstanceIndices(displayListData->indices[GX_VA_POS],
                                      displayListData->indices[i], numIndices, removeDegen, stride,
                                      GX_INDEX8, preserveWindingOrder, memory);
                offset++;
            }
            break;
        case GX_VA_POS:
            type = (vtxDesc->vcd[0] >> 9) & 3;
            if (type == GX_DIRECT) {
                RwUInt32 cnt = vtxDesc->vat[0] & 1;

                if (cnt == GX_POS_XYZ) {
                    RwUInt32 fmt = (vtxDesc->vat[0] >> 1) & 7;
                    RwReal scale = 1 << ((vtxDesc->vat[0] >> 4) & 0x1F);

                    _rwGCNVtxFmtInstPos3D(memory, displayListData->indices[i], fmt, numIndices,
                                          stride, posOrigin, scale);
                    offset += rwGCNPosGetSize(vtxDesc);
                }
            } else {
                FILLINDEXED(offset, type);
            }
            break;
        case GX_VA_NRM: {
            RwUInt32 cnt = (vtxDesc->vat[0] >> 9) & 1;

            type = (vtxDesc->vcd[0] >> 11) & 3;
            if (cnt == GX_NRM_NBT) {
                if (type == GX_DIRECT) {
                    offset += rwGCNNrmGetSize(vtxDesc) * 3;
                } else if (type != GX_NONE) {
                    RwUInt32 indexCnt;

                    if ((vtxDesc->vat[0] >> 31) == 0) {
                        indexCnt = 1;
                        _rwGCNInstanceIndices(displayListData->indices[GX_VA_POS],
                                              displayListData->indices[i], numIndices, removeDegen,
                                              stride, type, preserveWindingOrder, memory);
                    } else {
                        indexCnt = 3;
                    }
                    if (type == GX_INDEX8) {
                        offset += indexCnt;
                    } else if (type == GX_INDEX16) {
                        offset += indexCnt * 2;
                    }
                }
            } else if (type == GX_DIRECT) {
                RwUInt32 fmt = (vtxDesc->vat[0] >> 10) & 7;

                _rwGCNVtxFmtInstNrm(memory, displayListData->indices[i], fmt, numIndices, stride);
                offset += rwGCNNrmGetSize(vtxDesc);
            } else {
                FILLINDEXED(offset, type);
            }
            break;
        }
        case GX_VA_CLR0:
        case GX_VA_CLR1:
            type = (vtxDesc->vcd[0] >> ((i - GX_VA_CLR0) * 2 + 13)) & 3;
            if (type == GX_DIRECT) {
                RwUInt32 fmt = (vtxDesc->vat[0] >> ((i - GX_VA_CLR0) * 4 + 14)) & 7;

                _rwGCNVtxFmtInstClr(memory, displayListData->indices[i], fmt, numIndices, stride);
                offset += rwGCNClrGetSize(vtxDesc, i - GX_VA_CLR0);
            } else {
                FILLINDEXED(offset, type);
            }
            break;
        case GX_VA_TEX0:
            /* written out, as the original takes this set's scale before its component type */
            type = vtxDesc->vcd[1] & 3;
            if (type == GX_DIRECT) {
                scale = 1 << ((vtxDesc->vat[0] >> 25) & 0x1F);
                fmt = (vtxDesc->vat[0] >> 22) & 7;
                _rwGCNVtxFmtInstTex(memory, displayListData->indices[i], fmt, numIndices, stride,
                                    scale);
                offset += rwGCNTexGetSize(vtxDesc, 0);
            } else {
                FILLINDEXED(offset, type);
            }
            break;
        case GX_VA_TEX1:
            FILLTEXCOORDS(offset, 1, (vtxDesc->vat[1] >> 1) & 7, TEXSCALE(vtxDesc->vat[1], 4));
            break;
        case GX_VA_TEX2:
            FILLTEXCOORDS(offset, 2, (vtxDesc->vat[1] >> 10) & 7, TEXSCALE(vtxDesc->vat[1], 13));
            break;
        case GX_VA_TEX3:
            FILLTEXCOORDS(offset, 3, (vtxDesc->vat[1] >> 19) & 7, TEXSCALE(vtxDesc->vat[1], 22));
            break;
        case GX_VA_TEX4:
            FILLTEXCOORDS(offset, 4, (vtxDesc->vat[1] >> 28) & 7, TEXSCALE(vtxDesc->vat[2], 0));
            break;
        case GX_VA_TEX5:
            FILLTEXCOORDS(offset, 5, (vtxDesc->vat[2] >> 6) & 7, TEXSCALE(vtxDesc->vat[2], 9));
            break;
        case GX_VA_TEX6:
            FILLTEXCOORDS(offset, 6, (vtxDesc->vat[2] >> 15) & 7, TEXSCALE(vtxDesc->vat[2], 18));
            break;
        case GX_VA_TEX7:
            FILLTEXCOORDS(offset, 7, (vtxDesc->vat[2] >> 24) & 7, TEXSCALE(vtxDesc->vat[2], 27));
            break;
        }
    }
}
