/* RenderWare GameCube vertex arrays: the size of the instanced data header, and the size and the
 * vertex descriptors of the arrays of the indexed attributes. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>

/* The bytes of an attribute array, rounded up to 32 bytes */
#define ARRAYBYTES(bytes) (((bytes) + 31) & ~31)

/* The size of the instanced data header with a vertex descriptor per builder attribute */
RwUInt32 _rwGCNVertexBufferHeaderGetSize(RpGameCubeVertexDescBuilder *builder) {
    return sizeof(RpGameCubeInstanceData) +
           (builder->numAttributes - 1) * sizeof(RpGameCubeVertexDescriptor);
}

/* The bytes of texture coordinate set n's array, whose type is at bit 2 * n of the VCD high
 * register */
#define TEXCOORDARRAYBYTES(size, n)                                                                \
    do {                                                                                           \
        RwUInt32 type = (builder->vcd[1] >> (2 * (n))) & 3;                                        \
                                                                                                   \
        if (GAMECUBEATTRIBUTEINDEXED(type)) {                                                      \
            (size) += ARRAYBYTES(source->numElements[attribute] *                                  \
                                 rwGCNTexGetSize(builder, attribute - GX_VA_TEX0));                \
        }                                                                                          \
    } while (0)

/* The bytes of the arrays of the indexed attributes, each rounded up to 32 bytes */
RwUInt32 _rwGCNVertexBufferGetSize(RpGameCubeVertexDescBuilder *builder,
                                   RpGameCubeVertexSource *source) {
    RwUInt32 attribute;
    RwUInt32 size = 0;

    for (attribute = GX_VA_POS; attribute < GX_VA_TEX7 + 1; attribute++) {
        switch (attribute) {
        case GX_VA_POS: {
            RwUInt32 type = (builder->vcd[0] >> 9) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                size += ARRAYBYTES(source->numElements[attribute] * rwGCNPosGetSize(builder));
            }
            break;
        }
        case GX_VA_NRM: {
            RwUInt32 type = (builder->vcd[0] >> 11) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                if (((builder->vat[0] >> 9) & 1) == GX_NRM_NBT) {
                    /* normals, binormals and tangents */
                    size +=
                        ARRAYBYTES(source->numElements[GX_VA_NRM] * rwGCNNrmGetSize(builder) * 3);
                } else {
                    size += ARRAYBYTES(source->numElements[GX_VA_NRM] * rwGCNNrmGetSize(builder));
                }
            }
            break;
        }
        case GX_VA_CLR0:
        case GX_VA_CLR1: {
            RwUInt32 type = (builder->vcd[0] >> ((attribute - GX_VA_CLR0) * 2 + 13)) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                size += ARRAYBYTES(source->numElements[attribute] *
                                   rwGCNClrGetSize(builder, attribute - GX_VA_CLR0));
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
        instance->vertexDescriptors[numDescriptors].data = data;                                   \
        instance->vertexDescriptors[numDescriptors].attribute = attribute;                         \
        instance->vertexDescriptors[numDescriptors].stride = (elementSize);                        \
        instance->vertexDescriptors[numDescriptors].type = (type);                                 \
    } while (0)

/* Sets the vertex descriptor of texture coordinate set n's array */
#define TEXCOORDDESCRIPTOR(n)                                                                      \
    do {                                                                                           \
        RwUInt32 type = (builder->vcd[1] >> (2 * (n))) & 3;                                        \
                                                                                                   \
        if (GAMECUBEATTRIBUTEINDEXED(type)) {                                                      \
            RwUInt32 elementSize = rwGCNTexGetSize(builder, attribute - GX_VA_TEX0);               \
                                                                                                   \
            SETDESCRIPTOR(elementSize, type);                                                      \
            numDescriptors++;                                                                      \
            offset += ARRAYBYTES(elementSize * source->numElements[attribute]);                    \
        }                                                                                          \
    } while (0)

/* Lays out the arrays of the indexed attributes in the vertex data, each rounded up to 32 bytes,
 * and sets a vertex descriptor for each */
void _rwGCNVertexBufferInitialize(RpGameCubeVertexDescBuilder *builder,
                                  RpGameCubeInstanceData *instance, RpGameCubeVertexSource *source,
                                  void *vertexData) {
    RwInt32 numDescriptors = 0;
    RwUInt32 offset = 0;
    RwUInt32 attribute;

    for (attribute = GX_VA_POS; attribute < GX_VA_TEX7 + 1; attribute++) {
        void *data = (RwUInt8 *)vertexData + offset;

        switch (attribute) {
        case GX_VA_POS: {
            RwUInt32 type = (builder->vcd[0] >> 9) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                RwUInt32 elementSize = rwGCNPosGetSize(builder);

                SETDESCRIPTOR(elementSize, type);
                numDescriptors++;
                offset += ARRAYBYTES(elementSize * source->numElements[attribute]);
            }
            break;
        }
        case GX_VA_NRM: {
            RwUInt32 type = (builder->vcd[0] >> 11) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                if (((builder->vat[0] >> 9) & 1) == GX_NRM_NBT) {
                    /* normals, binormals and tangents */
                    RwUInt32 elementSize = rwGCNNrmGetSize(builder) * 3;

                    SETDESCRIPTOR(elementSize, type);
                    offset += ARRAYBYTES(elementSize * source->numElements[GX_VA_NRM]);
                } else {
                    RwUInt32 elementSize = rwGCNNrmGetSize(builder);

                    SETDESCRIPTOR(elementSize, type);
                    offset += ARRAYBYTES(elementSize * source->numElements[GX_VA_NRM]);
                }
                numDescriptors++;
            }
            break;
        }
        case GX_VA_CLR0:
        case GX_VA_CLR1: {
            RwUInt32 type = (builder->vcd[0] >> ((attribute - GX_VA_CLR0) * 2 + 13)) & 3;

            if (GAMECUBEATTRIBUTEINDEXED(type)) {
                RwUInt32 elementSize = rwGCNClrGetSize(builder, attribute - GX_VA_CLR0);

                SETDESCRIPTOR(elementSize, type);
                numDescriptors++;
                offset += ARRAYBYTES(elementSize * source->numElements[attribute]);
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
    instance->numVertexDescriptors = numDescriptors;
}
