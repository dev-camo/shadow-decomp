/* RenderWare GameCube display lists: the bytes of a vertex in a display list for a vertex
 * descriptor, the size of a display list, and preparing a mesh's display list record. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <string.h>

/* The bytes of a vertex attribute sent as the GX attribute type: its direct size, or an index */
#define ATTRIBUTEBYTES(stride, type, directSize)                                                   \
    do {                                                                                           \
        if ((type) == GX_DIRECT) {                                                                 \
            (stride) += (directSize);                                                              \
        } else if ((type) == GX_INDEX8) {                                                          \
            (stride) += 1;                                                                         \
        } else if ((type) == GX_INDEX16) {                                                         \
            (stride) += 2;                                                                         \
        }                                                                                          \
    } while (0)

RwUInt32 _rwGCNDisplayListGetStride(const rwVertexDescriptor *vtxDesc) {
    RwInt32 i;
    RwUInt32 type;
    RwUInt32 stride = 0;
    RwUInt32 cnt;

    /* the vertex attributes, which come before the array attributes */
    for (i = GX_VA_PNMTXIDX; i < GX_POS_MTX_ARRAY; i++) {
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
            /* the matrix indices are one bit each and sent as a byte */
            if ((1 << i) & vtxDesc->VCDRegLO) {
                stride++;
            }
            break;
        case GX_VA_POS:
            type = (vtxDesc->VCDRegLO >> 9) & 3;
            ATTRIBUTEBYTES(stride, type, rwGCNPosGetSize(vtxDesc));
            break;
        case GX_VA_NRM:
            cnt = (vtxDesc->VATRegA >> 9) & 1;
            type = (vtxDesc->VCDRegLO >> 11) & 3;
            if (cnt == GX_NRM_NBT) {
                cnt = 3;
                if ((vtxDesc->VATRegA >> 31) == 0) {
                    cnt = 1;
                }
                if (type == GX_DIRECT) {
                    stride += cnt * rwGCNNrmGetSize(vtxDesc);
                } else if (type == GX_INDEX8) {
                    stride += cnt;
                } else if (type == GX_INDEX16) {
                    stride += cnt * 2;
                }
            } else {
                ATTRIBUTEBYTES(stride, type, rwGCNNrmGetSize(vtxDesc));
            }
            break;
        case GX_VA_CLR0:
        case GX_VA_CLR1:
            type = (vtxDesc->VCDRegLO >> ((i - GX_VA_CLR0) * 2 + 13)) & 3;
            ATTRIBUTEBYTES(stride, type, rwGCNClrGetSize(vtxDesc, i - GX_VA_CLR0));
            break;
        case GX_VA_TEX0:
            type = (vtxDesc->VCDRegHI >> (2 * 0)) & 3;
            ATTRIBUTEBYTES(stride, type, rwGCNTexGetSize(vtxDesc, 0));
            break;
        case GX_VA_TEX1:
            type = (vtxDesc->VCDRegHI >> (2 * 1)) & 3;
            ATTRIBUTEBYTES(stride, type, rwGCNTexGetSize(vtxDesc, 1));
            break;
        case GX_VA_TEX2:
            type = (vtxDesc->VCDRegHI >> (2 * 2)) & 3;
            ATTRIBUTEBYTES(stride, type, rwGCNTexGetSize(vtxDesc, 2));
            break;
        case GX_VA_TEX3:
            type = (vtxDesc->VCDRegHI >> (2 * 3)) & 3;
            ATTRIBUTEBYTES(stride, type, rwGCNTexGetSize(vtxDesc, 3));
            break;
        case GX_VA_TEX4:
            type = (vtxDesc->VCDRegHI >> (2 * 4)) & 3;
            ATTRIBUTEBYTES(stride, type, rwGCNTexGetSize(vtxDesc, 4));
            break;
        case GX_VA_TEX5:
            type = (vtxDesc->VCDRegHI >> (2 * 5)) & 3;
            ATTRIBUTEBYTES(stride, type, rwGCNTexGetSize(vtxDesc, 5));
            break;
        case GX_VA_TEX6:
            type = (vtxDesc->VCDRegHI >> (2 * 6)) & 3;
            ATTRIBUTEBYTES(stride, type, rwGCNTexGetSize(vtxDesc, 6));
            break;
        case GX_VA_TEX7:
            type = (vtxDesc->VCDRegHI >> (2 * 7)) & 3;
            ATTRIBUTEBYTES(stride, type, rwGCNTexGetSize(vtxDesc, 7));
            break;
        }
    }
    return stride;
}

/* The size of a display list, rounded up to 32 bytes: each strip has a 3-byte header and each index
 * a vertex. A list of separate triangles counts as one strip. */
RwUInt32 _rwGCNDisplayListGetSize(const rwVertexDescriptor *vtxDesc, RwUInt32 numStrips,
                                  RwUInt32 numIndices) {
    RwUInt32 size;
    RwUInt32 stride = _rwGCNDisplayListGetStride(vtxDesc);

    size = numStrips * 3 + numIndices * stride;
    size = (size + 31) & ~31;
    return size;
}

/* Prepares a mesh's display list record over cleared data; the mesh index is not used */
void _rwGCNDisplayListInitialize(RxGameCubeDisplayList *displayList, RwInt32 meshIndex,
                                 RwUInt32 displayListSize, void *memory) {
    displayList->displayList = memory;
    displayList->size = displayListSize;
    memset(memory, 0, displayListSize);
}
