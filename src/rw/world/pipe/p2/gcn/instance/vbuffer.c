/* RenderWare GameCube vertex arrays: the size of the instanced data header, and the size and the
 * vertex descriptors of the arrays of the indexed attributes. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>

/* The bytes of an attribute array, rounded up to 32 bytes */
#define ARRAYBYTES(bytes) (((bytes) + 31) & ~31)

/* The size of the instanced data header with a vertex descriptor per builder attribute */
RwUInt32 _rwGCNVertexBufferHeaderGetSize(rwVertexDescriptor *vtxDesc) {
    return sizeof(RxGameCubeVertexBuffer) +
           (vtxDesc->numAttrArrays - 1) * sizeof(RxGameCubeVertexAttr);
}

/* The bytes of texture coordinate set n's array, whose type is at bit 2 * n of the VCD high
 * register */
#define TEXCOORDARRAYBYTES(size, n)                                                                \
    do {                                                                                           \
        RwUInt32 type = (vtxDesc->VCDRegHI >> (2 * (n))) & 3;                                      \
                                                                                                   \
        if (GAMECUBEATTRIBUTEINDEXED(type)) {                                                      \
            (size) += ARRAYBYTES(vtxBufData->num[i] * rwGCNTexGetSize(vtxDesc, i - GX_VA_TEX0));   \
        }                                                                                          \
    } while (0)

/* The bytes of the arrays of the indexed attributes, each rounded up to 32 bytes */
RwUInt32 _rwGCNVertexBufferGetSize(rwVertexDescriptor *vtxDesc, rwGCNVertexBufferData *vtxBufData) {
    RwUInt32 i;
    RwUInt32 size = 0;

    for (i = GX_VA_POS; i < GX_VA_TEX7 + 1; i++) {
        switch (i) {
        case GX_VA_POS: {
            RwUInt32 type = (vtxDesc->VCDRegLO >> 9) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                size += ARRAYBYTES(vtxBufData->num[i] * rwGCNPosGetSize(vtxDesc));
            }
            break;
        }
        case GX_VA_NRM: {
            RwUInt32 type = (vtxDesc->VCDRegLO >> 11) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                if (((vtxDesc->VATRegA >> 9) & 1) == GX_NRM_NBT) {
                    /* normals, binormals and tangents */
                    size += ARRAYBYTES(vtxBufData->num[GX_VA_NRM] * rwGCNNrmGetSize(vtxDesc) * 3);
                } else {
                    size += ARRAYBYTES(vtxBufData->num[GX_VA_NRM] * rwGCNNrmGetSize(vtxDesc));
                }
            }
            break;
        }
        case GX_VA_CLR0:
        case GX_VA_CLR1: {
            RwUInt32 type = (vtxDesc->VCDRegLO >> ((i - GX_VA_CLR0) * 2 + 13)) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                size += ARRAYBYTES(vtxBufData->num[i] * rwGCNClrGetSize(vtxDesc, i - GX_VA_CLR0));
            }
            break;
        }
        case GX_VA_TEX0:
            TEXCOORDARRAYBYTES(size, 0);
            break;
        case GX_VA_TEX1:
            TEXCOORDARRAYBYTES(size, 1);
            break;
        case GX_VA_TEX2:
            TEXCOORDARRAYBYTES(size, 2);
            break;
        case GX_VA_TEX3:
            TEXCOORDARRAYBYTES(size, 3);
            break;
        case GX_VA_TEX4:
            TEXCOORDARRAYBYTES(size, 4);
            break;
        case GX_VA_TEX5:
            TEXCOORDARRAYBYTES(size, 5);
            break;
        case GX_VA_TEX6:
            TEXCOORDARRAYBYTES(size, 6);
            break;
        case GX_VA_TEX7:
            TEXCOORDARRAYBYTES(size, 7);
            break;
        }
    }
    return size;
}

/* Sets the next vertex descriptor to an attribute array of elements of the given size */
#define SETDESCRIPTOR(elementSize, type)                                                           \
    do {                                                                                           \
        vtxBufHeader->attr[count].array = data;                                                    \
        vtxBufHeader->attr[count].attr = i;                                                        \
        vtxBufHeader->attr[count].stride = (elementSize);                                          \
        vtxBufHeader->attr[count].indexType = (type);                                              \
    } while (0)

/* Sets the vertex descriptor of texture coordinate set n's array */
#define TEXCOORDDESCRIPTOR(n)                                                                      \
    do {                                                                                           \
        RwUInt32 type = (vtxDesc->VCDRegHI >> (2 * (n))) & 3;                                      \
                                                                                                   \
        if (GAMECUBEATTRIBUTEINDEXED(type)) {                                                      \
            RwUInt32 size = rwGCNTexGetSize(vtxDesc, i - GX_VA_TEX0);                              \
                                                                                                   \
            SETDESCRIPTOR(size, type);                                                             \
            count++;                                                                               \
            offset += ARRAYBYTES(size * vtxBufData->num[i]);                                       \
        }                                                                                          \
    } while (0)

/* Lays out the arrays of the indexed attributes in the vertex data, each rounded up to 32 bytes,
 * and sets a vertex descriptor for each */
void _rwGCNVertexBufferInitialize(rwVertexDescriptor *vtxDesc, RxGameCubeVertexBuffer *vtxBufHeader,
                                  rwGCNVertexBufferData *vtxBufData, void *memory) {
    RwInt32 count = 0;
    RwUInt32 offset = 0;
    RwUInt32 i;

    for (i = GX_VA_POS; i < GX_VA_TEX7 + 1; i++) {
        void *data = (RwUInt8 *)memory + offset;

        switch (i) {
        case GX_VA_POS: {
            RwUInt32 type = (vtxDesc->VCDRegLO >> 9) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                RwUInt32 size = rwGCNPosGetSize(vtxDesc);

                SETDESCRIPTOR(size, type);
                count++;
                offset += ARRAYBYTES(size * vtxBufData->num[i]);
            }
            break;
        }
        case GX_VA_NRM: {
            RwUInt32 type = (vtxDesc->VCDRegLO >> 11) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                if (((vtxDesc->VATRegA >> 9) & 1) == GX_NRM_NBT) {
                    /* normals, binormals and tangents */
                    RwUInt32 size = rwGCNNrmGetSize(vtxDesc) * 3;

                    SETDESCRIPTOR(size, type);
                    offset += ARRAYBYTES(size * vtxBufData->num[GX_VA_NRM]);
                } else {
                    RwUInt32 size = rwGCNNrmGetSize(vtxDesc);

                    SETDESCRIPTOR(size, type);
                    offset += ARRAYBYTES(size * vtxBufData->num[GX_VA_NRM]);
                }
                count++;
            }
            break;
        }
        case GX_VA_CLR0:
        case GX_VA_CLR1: {
            RwUInt32 type = (vtxDesc->VCDRegLO >> ((i - GX_VA_CLR0) * 2 + 13)) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                RwUInt32 size = rwGCNClrGetSize(vtxDesc, i - GX_VA_CLR0);

                SETDESCRIPTOR(size, type);
                count++;
                offset += ARRAYBYTES(size * vtxBufData->num[i]);
            }
            break;
        }
        case GX_VA_TEX0:
            TEXCOORDDESCRIPTOR(0);
            break;
        case GX_VA_TEX1:
            TEXCOORDDESCRIPTOR(1);
            break;
        case GX_VA_TEX2:
            TEXCOORDDESCRIPTOR(2);
            break;
        case GX_VA_TEX3:
            TEXCOORDDESCRIPTOR(3);
            break;
        case GX_VA_TEX4:
            TEXCOORDDESCRIPTOR(4);
            break;
        case GX_VA_TEX5:
            TEXCOORDDESCRIPTOR(5);
            break;
        case GX_VA_TEX6:
            TEXCOORDDESCRIPTOR(6);
            break;
        case GX_VA_TEX7:
            TEXCOORDDESCRIPTOR(7);
            break;
        }
    }
    vtxBufHeader->numAttrArrays = count;
}
