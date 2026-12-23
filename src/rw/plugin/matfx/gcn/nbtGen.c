/* RenderWare material effects plugin (plugin ID 0x120), GameCube multi-texturing: building the
 * binormals and tangents of instanced geometry whose multi-texture effects need them. */
#include "rw/rpmatfx.h"
#include <dolphin/gx.h>
#include <dolphin/os/OSCache.h>
#include "layout_check.h"

/* The binormal and tangent of a vertex are built once: each vertex's binormal starts with this
 * marker until a triangle that uses the vertex builds them (names inferred) */
#define rpMTNBTUNBUILTS8 0xFF
#define rpMTNBTUNBUILTS16 0xFFFF
#define rpMTNBTUNBUILTREAL 3.4028235e38f /* the largest float */

/* The vertices of a triangle that builds the binormal and tangent of its first vertex, in the
 * vertex format's component types.
 * A debug build of another GameCube game with this version of the library has this record and the
 * static functions that the compiler expanded in CalcMeshNBTs, with these names, parameters and
 * variables. */
typedef struct _rwDlNBTDataTag {
    /* 0x00 */ void *pos0;
    /* 0x04 */ void *pos1;
    /* 0x08 */ void *pos2;
    /* 0x0C */ void *nrm0; /* the first vertex's normal, binormal and tangent */
    /* 0x10 */ void *tex0;
    /* 0x14 */ void *tex1;
    /* 0x18 */ void *tex2;
    /* 0x1C */ RwUInt8 posCompSize; /* the bytes of a component */
    /* 0x1D */ RwUInt8 nrmCompSize;
    /* 0x1E */ RwUInt8 texCompSize;
    /* 0x1F */ RwUInt8 pad;
} _rwDlNBTDataTag;
CHECK_SIZEOF(_rwDlNBTDataTag, 0x20);

void CalcNBT(_rwDlNBTDataTag *nbtData);

/* Points a triangle at the attributes of its vertices (name inferred) */
#define MTNBTSETTRIANGLE(nbtData, i0, i1, i2, pos, nbt, tex)                                       \
    do {                                                                                           \
        (nbtData)->pos0 = (pos) + (nbtData)->posCompSize * 3 * (i0);                               \
        (nbtData)->pos1 = (pos) + (nbtData)->posCompSize * 3 * (i1);                               \
        (nbtData)->pos2 = (pos) + (nbtData)->posCompSize * 3 * (i2);                               \
        (nbtData)->nrm0 = (nbt) + (nbtData)->nrmCompSize * 9 * (i0);                               \
        (nbtData)->tex0 = (tex) + (nbtData)->texCompSize * 2 * (i0);                               \
        (nbtData)->tex1 = (tex) + (nbtData)->texCompSize * 2 * (i1);                               \
        (nbtData)->tex2 = (tex) + (nbtData)->texCompSize * 2 * (i2);                               \
    } while (0)

/* Sets up the triangle of a triangle strip's vertex with 8-bit indices: the vertex with its
 * neighbours, stepping over degenerate triangles, in the strip's winding */
static void TriStripNBTDataSetup8(_rwDlNBTDataTag *nbtData, RwUInt8 *indices, RwUInt32 stride,
                                  RwUInt8 *pos, RwUInt8 *nbt, RwUInt8 *tex, RwInt32 i) {
    RwUInt8 i0 = indices[stride * i];
    RwUInt8 i1;
    RwUInt8 i2;
    RwUInt8 itemp;

    if (i < 2) {
        if (i == 0) {
            i1 = indices[stride];
            i2 = indices[stride * 2];
        } else {
            i2 = indices[0];
            i1 = indices[stride * 2];
        }
    } else {
        i1 = indices[stride * (i - 2)];
        i2 = indices[stride * (i - 1)];
        if (i1 == i2) {
            itemp = indices[stride * (i + 1)];
            if (i0 == itemp) {
                i++;
                i1 = indices[stride * (i + 1)];
                if (i0 == i1) {
                    i++;
                    i1 = indices[stride * (i + 1)];
                }
                i2 = indices[stride * (i + 2)];
            } else {
                i1 = i2;
                i2 = itemp;
            }
        }
        if (i & 1) {
            itemp = i2;
            i2 = i1;
            i1 = itemp;
        }
    }
    MTNBTSETTRIANGLE(nbtData, i0, i1, i2, pos, nbt, tex);
}

/* TriStripNBTDataSetup8 with 16-bit indices */
static void TriStripNBTDataSetup16(_rwDlNBTDataTag *nbtData, RwUInt8 *indices, RwUInt32 stride,
                                   RwUInt8 *pos, RwUInt8 *nbt, RwUInt8 *tex, RwInt32 i) {
    RwUInt16 i0 = *(RwUInt16 *)(indices + stride * i);
    RwUInt16 i1;
    RwUInt16 i2;
    RwUInt16 itemp;

    if (i < 2) {
        if (i == 0) {
            i1 = *(RwUInt16 *)(indices + stride);
            i2 = *(RwUInt16 *)(indices + stride * 2);
        } else {
            i2 = *(RwUInt16 *)indices;
            i1 = *(RwUInt16 *)(indices + stride * 2);
        }
    } else {
        i1 = *(RwUInt16 *)(indices + stride * (i - 2));
        i2 = *(RwUInt16 *)(indices + stride * (i - 1));
        if (i1 == i2) {
            itemp = *(RwUInt16 *)(indices + stride * (i + 1));
            if (i0 == itemp) {
                i++;
                i1 = *(RwUInt16 *)(indices + stride * (i + 1));
                if (i0 == i1) {
                    i++;
                    i1 = *(RwUInt16 *)(indices + stride * (i + 1));
                }
                i2 = *(RwUInt16 *)(indices + stride * (i + 2));
            } else {
                i1 = i2;
                i2 = itemp;
            }
        }
        if (i & 1) {
            itemp = i2;
            i2 = i1;
            i1 = itemp;
        }
    }
    MTNBTSETTRIANGLE(nbtData, i0, i1, i2, pos, nbt, tex);
}

/* Sets up the triangle of a triangle list's vertex with 8-bit indices */
static inline void TriListNBTDataSetup8(_rwDlNBTDataTag *nbtData, RwUInt8 *indices, RwUInt32 stride,
                                        RwUInt8 *pos, RwUInt8 *nbt, RwUInt8 *tex, RwInt32 i) {
    RwUInt8 i0 = indices[stride * i];
    RwUInt8 i1;
    RwUInt8 i2;

    switch (i % 3) {
    case 0:
        i1 = indices[stride * (i + 1)];
        i2 = indices[stride * (i + 2)];
        break;
    case 1:
        i1 = indices[stride * (i + 1)];
        i2 = indices[stride * (i - 1)];
        break;
    case 2:
        i1 = indices[stride * (i - 2)];
        i2 = indices[stride * (i - 1)];
        break;
    default:
        return;
    }
    MTNBTSETTRIANGLE(nbtData, i0, i1, i2, pos, nbt, tex);
}

/* TriListNBTDataSetup8 with 16-bit indices */
static inline void TriListNBTDataSetup16(_rwDlNBTDataTag *nbtData, RwUInt8 *indices,
                                         RwUInt32 stride, RwUInt8 *pos, RwUInt8 *nbt, RwUInt8 *tex,
                                         RwInt32 i) {
    RwUInt16 i0 = *(RwUInt16 *)(indices + stride * i);
    RwUInt16 i1;
    RwUInt16 i2;

    switch (i % 3) {
    case 0:
        i1 = *(RwUInt16 *)(indices + stride * (i + 1));
        i2 = *(RwUInt16 *)(indices + stride * (i + 2));
        break;
    case 1:
        i1 = *(RwUInt16 *)(indices + stride * (i + 1));
        i2 = *(RwUInt16 *)(indices + stride * (i - 1));
        break;
    case 2:
        i1 = *(RwUInt16 *)(indices + stride * (i - 2));
        i2 = *(RwUInt16 *)(indices + stride * (i - 1));
        break;
    default:
        return;
    }
    MTNBTSETTRIANGLE(nbtData, i0, i1, i2, pos, nbt, tex);
}

/* Sets GQR5, GQR6 and GQR7 for the positions, normals and texture coordinates of a vertex format,
 * or for floats without a format, and stores the sizes of their components. The old GQR5 goes to
 * *gqr5Val. */
static inline void CalcNBTSetup(RpGameCubeVertexFormat *vtxFmt, RwUInt8 *posSize, RwUInt8 *nrmSize,
                                RwUInt8 *texSize, RwUInt32 *gqr5Val) {
    register RwUInt32 tmpReg; /* asm operands need registers */
    register RwUInt32 posGQR;
    register RwUInt32 nrmGQR;
    register RwUInt32 texGQR;
    register RwUInt32 *gqr5ValReg = gqr5Val;

    if (vtxFmt != NULL) {
        /* indexed by the GX component type (GX_U8, GX_S8, GX_U16, GX_S16, GX_F32): the GQR load
         * type, the bytes of a component, and a normal's fraction bits (6 for S8, 14 for S16) */
        RwUInt8 vtxFmtTypeConvTable[5] = {4, 6, 5, 7, 0};
        RwUInt8 vtxFmtSizeConvTable[5] = {1, 1, 2, 2, 4};
        RwUInt8 vtxFmtNormFracTable[5] = {0, 6, 0, 14, 0};

        posGQR = (vtxFmt->posFrac << 8) | vtxFmtTypeConvTable[vtxFmt->posType];
        posGQR |= posGQR << 16;
        *posSize = vtxFmtSizeConvTable[vtxFmt->posType];
        nrmGQR = (vtxFmtNormFracTable[vtxFmt->normalType] << 8) |
                 vtxFmtTypeConvTable[vtxFmt->normalType];
        nrmGQR |= nrmGQR << 16;
        *nrmSize = vtxFmtSizeConvTable[vtxFmt->normalType];
        texGQR = (vtxFmt->texCoordFrac[0] << 8) | vtxFmtTypeConvTable[vtxFmt->texCoordType[0]];
        texGQR |= texGQR << 16;
        *texSize = vtxFmtSizeConvTable[vtxFmt->texCoordType[0]];
    } else {
        posGQR = 0;
        *posSize = sizeof(RwReal);
        nrmGQR = 0;
        *nrmSize = sizeof(RwReal);
        texGQR = 0;
        //! @bug With no format, the original leaves *texSize unset. MTNBTSETTRIANGLE
        //! reads it for the texture offsets. GQR7 is zero for float texture coordinates.
#ifndef SHADOW_MATCHING
        *texSize = sizeof(RwReal);
#endif
    }

    // clang-format off
    asm {
        mfspr tmpReg, GQR5
        stw tmpReg, 0(gqr5ValReg)
        mtspr GQR5, posGQR
        mtspr GQR6, nrmGQR
        mtspr GQR7, texGQR
    }
    // clang-format on
}

/* Restores GQR5. Moving to and from a GQR has no C form, hence the asm */
static inline void CalcNBTRestore(RwUInt32 gqr5Val) {
    register RwUInt32 tmpReg;

    // clang-format off
    asm {
        lwz tmpReg, gqr5Val
        mtspr GQR5, tmpReg
    }
    // clang-format on
}

/* The display list walk of CalcMeshNBTs for a normal component type: each primitive's vertices
 * whose binormal is still marked unbuilt are built, with the triangles set up by setTriangle16 for
 * 16-bit indices or setTriangle8 for 8-bit indices. A display list ends at its size or at a zero
 * command. (name inferred)
 *
 * The macro is the display list loop of CalcMeshNBTs: it updates its locals bytesProcessed,
 * numVertices, dListData, i, opCode and nbtData, and reads dList, vbHeader, pos, nbt, uvs and
 * stride */
#define MTNBTBUILDPRIMITIVES(component, marker16, marker8, setTriangle16, setTriangle8)            \
    while (bytesProcessed < dList->size) {                                                         \
        bytesProcessed += 3;                                                                       \
        numVertices = *(RwUInt16 *)(dListData + 1);                                                \
        dListData += 3;                                                                            \
        if (vbHeader->vertexDescriptors[0].type == GX_INDEX16) {                                   \
            for (i = 0; i < numVertices; i++) {                                                    \
                RwUInt16 index = *(RwUInt16 *)(dListData + stride * i);                            \
                component value = ((component *)nbt)[index * 9 + 3];                               \
                                                                                                   \
                if (value == (marker16)) {                                                         \
                    setTriangle16(&nbtData, dListData, stride, pos, nbt, uvs, i);                  \
                    CalcNBT(&nbtData);                                                             \
                }                                                                                  \
            }                                                                                      \
        } else {                                                                                   \
            for (i = 0; i < numVertices; i++) {                                                    \
                RwUInt8 index = dListData[stride * i];                                             \
                component value = ((component *)nbt)[index * 9 + 3];                               \
                                                                                                   \
                if (value == (marker8)) {                                                          \
                    setTriangle8(&nbtData, dListData, stride, pos, nbt, uvs, i);                   \
                    CalcNBT(&nbtData);                                                             \
                }                                                                                  \
            }                                                                                      \
        }                                                                                          \
        dListData += stride * numVertices;                                                         \
        bytesProcessed += stride * numVertices;                                                    \
        opCode = *dListData;                                                                       \
        if (opCode == 0) {                                                                         \
            break;                                                                                 \
        }                                                                                          \
    }

/* Builds the binormals and tangents of the vertices of a mesh's display list that are still
 * marked unbuilt */
static void CalcMeshNBTs(RpGameCubeInstanceData *vbHeader, RpGameCubeDisplayList *dList,
                         RpGameCubeVertexFormat *vtxFmt) {
    RwUInt32 i;
    RwUInt32 gqr5Val; /* GQR5 is restored after the display list */
    RwUInt32 bytesProcessed;
    RwUInt32 stride; /* the bytes of a vertex's indices in the display list */
    RwUInt8 *pos;
    RwUInt8 *uvs;
    RwUInt8 *nbt;
    RwUInt8 *dListData;
    _rwDlNBTDataTag nbtData;
    RwUInt16 numVertices;
    RwUInt8 opCode;

    pos = vbHeader->vertexDescriptors[0].data;
    nbt = vbHeader->vertexDescriptors[1].data;
    for (i = 2; vbHeader->vertexDescriptors[i].attribute != GX_VA_TEX0; i++) {
    }
    uvs = vbHeader->vertexDescriptors[i].data;

    stride = 0;
    for (i = 0; i < vbHeader->numVertexDescriptors; i++) {
        if (vbHeader->vertexDescriptors[i].type == GX_INDEX16) {
            stride += 2;
        } else {
            stride += 1;
        }
    }

    CalcNBTSetup(vtxFmt, &nbtData.posCompSize, &nbtData.nrmCompSize, &nbtData.texCompSize,
                 &gqr5Val);

    dListData = dList->data;
    bytesProcessed = 0;
    opCode = *dListData;
    if (opCode == GX_TRIANGLESTRIP) {
        if (vtxFmt != NULL) {
            if (vtxFmt->normalType == GX_S8) {
                MTNBTBUILDPRIMITIVES(RwUInt8, rpMTNBTUNBUILTS8, rpMTNBTUNBUILTS8,
                                     TriStripNBTDataSetup16, TriStripNBTDataSetup8);
            } else if (vtxFmt->normalType == GX_S16) {
                /* with 8-bit indices this compares with the float marker, which a 16-bit
                 * binormal never equals, so no vertex is built */
                MTNBTBUILDPRIMITIVES(RwUInt16, rpMTNBTUNBUILTS16, rpMTNBTUNBUILTREAL,
                                     TriStripNBTDataSetup16, TriStripNBTDataSetup8);
            } else {
                MTNBTBUILDPRIMITIVES(RwReal, rpMTNBTUNBUILTREAL, rpMTNBTUNBUILTREAL,
                                     TriStripNBTDataSetup16, TriStripNBTDataSetup8);
            }
        } else {
            MTNBTBUILDPRIMITIVES(RwReal, rpMTNBTUNBUILTREAL, rpMTNBTUNBUILTREAL,
                                 TriStripNBTDataSetup16, TriStripNBTDataSetup8);
        }
    } else {
        if (vtxFmt != NULL) {
            if (vtxFmt->normalType == GX_S8) {
                MTNBTBUILDPRIMITIVES(RwUInt8, rpMTNBTUNBUILTS8, rpMTNBTUNBUILTS8,
                                     TriListNBTDataSetup16, TriListNBTDataSetup8);
            } else if (vtxFmt->normalType == GX_S16) {
                /* the float marker again, as for the strips */
                MTNBTBUILDPRIMITIVES(RwUInt16, rpMTNBTUNBUILTS16, rpMTNBTUNBUILTREAL,
                                     TriListNBTDataSetup16, TriListNBTDataSetup8);
            } else {
                MTNBTBUILDPRIMITIVES(RwReal, rpMTNBTUNBUILTREAL, rpMTNBTUNBUILTREAL,
                                     TriListNBTDataSetup16, TriListNBTDataSetup8);
            }
        } else {
            MTNBTBUILDPRIMITIVES(RwReal, rpMTNBTUNBUILTREAL, rpMTNBTUNBUILTREAL,
                                 TriListNBTDataSetup16, TriListNBTDataSetup8);
        }
    }

    CalcNBTRestore(gqr5Val);
}

/* Whether a GameCube effect's texture coordinate generator uses binormals or tangents: it
 * generates from them or bump maps (name inferred) */
#define MTGCNTEXGENNEEDSNBT(texGen)                                                                \
    ((texGen)->src == GX_TG_BINRM || (texGen)->src == GX_TG_TANGENT ||                             \
     ((texGen)->func >= GX_TG_BUMP0 && (texGen)->func <= GX_TG_BUMP7))

/* Marks the binormals of numVerts normals of the component type unbuilt, counting with i (name
 * inferred) */
#define MTNBTMARKUNBUILT(component, normals, numVerts, marker, i)                                  \
    do {                                                                                           \
        component *nbt = (normals);                                                                \
                                                                                                   \
        nbt += 3;                                                                                  \
        for ((i) = 0; (i) < (numVerts); (i)++) {                                                   \
            *nbt = (marker);                                                                       \
            nbt += 9;                                                                              \
        }                                                                                          \
    } while (0)

/* Builds the binormals and tangents of the meshes whose materials have a GameCube multi-texture
 * effect that needs them */
void _rpGameCubeMTPipeDataCalcNBTs(RpGameCubeRenderMesh *pipeData, RpGameCubeVertexFormat *vtxFmt,
                                   RwInt32 numVerts) {
    RpGameCubeInstanceData *vbHeader = (RpGameCubeInstanceData *)(pipeData->repEntry + 1);
    RpGameCubeDisplayList *dList;
    RpMeshHeader *meshHeader = pipeData->meshHeader;
    RpMesh *mesh;
    RwInt32 i;

    dList = RPGAMECUBEINSTANCEDISPLAYLISTS(vbHeader);

    /* mark every vertex's binormal unbuilt */
    if (vtxFmt != NULL) {
        if (vtxFmt->normalType == GX_S8) {
            MTNBTMARKUNBUILT(RwUInt8, vbHeader->vertexDescriptors[1].data, numVerts,
                             rpMTNBTUNBUILTS8, i);
        } else if (vtxFmt->normalType == GX_S16) {
            MTNBTMARKUNBUILT(RwUInt16, vbHeader->vertexDescriptors[1].data, numVerts,
                             rpMTNBTUNBUILTS16, i);
        } else {
            MTNBTMARKUNBUILT(RwReal, vbHeader->vertexDescriptors[1].data, numVerts,
                             rpMTNBTUNBUILTREAL, i);
        }
    } else {
        MTNBTMARKUNBUILT(RwReal, vbHeader->vertexDescriptors[1].data, numVerts, rpMTNBTUNBUILTREAL,
                         i);
    }

    mesh = (RpMesh *)(meshHeader + 1);
    for (i = 0; i < meshHeader->numMeshes; i++) {
        RpMultiTexture *multiTexture = RpMaterialGetMultiTexture(mesh->material, rwID_GAMECUBE);

        if (multiTexture != NULL && multiTexture->effect != NULL &&
            multiTexture->effect->platformID == rwID_GAMECUBE) {
            MTEffectGameCube *config = RpGameCubeMTEffectGetConfig(multiTexture->effect);
            RwInt32 j;

            for (j = 0; j < config->numTexGens; j++) {
                MTEffectGameCubeTexGen *texGen = &config->texGens[j];

                if (MTGCNTEXGENNEEDSNBT(texGen)) {
                    CalcMeshNBTs(vbHeader, dList, vtxFmt);
                    break;
                }
            }
        }
        dList++;
        mesh++;
    }

    DCFlushRange(vbHeader->vertexDescriptors[1].data,
                 numVerts * vbHeader->vertexDescriptors[1].stride);
    GXInvalidateVtxCache();
}

RwBool _rpGameCubeMTPipeDataQueryNBTs(RpGameCubeRenderMesh *pipeData) {
    RpMeshHeader *meshHeader = pipeData->meshHeader;
    RpMesh *mesh = (RpMesh *)(meshHeader + 1);
    RwInt32 i;

    for (i = 0; i < meshHeader->numMeshes; i++, mesh++) {
        RpMultiTexture *multiTexture = RpMaterialGetMultiTexture(mesh->material, rwID_GAMECUBE);

        if (multiTexture != NULL && multiTexture->effect != NULL &&
            multiTexture->effect->platformID == rwID_GAMECUBE) {
            MTEffectGameCube *config = RpGameCubeMTEffectGetConfig(multiTexture->effect);
            RwInt32 j;

            for (j = 0; j < config->numTexGens; j++) {
                MTEffectGameCubeTexGen *texGen = &config->texGens[j];

                if (MTGCNTEXGENNEEDSNBT(texGen)) {
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

/* Builds the binormal and tangent of a triangle's first vertex from the triangle's positions and
 * texture coordinates, loading and storing the components through GQR5 (positions), GQR6 (normals)
 * and GQR7 (texture coordinates). The binormal is the direction of the texture's S axis made
 * perpendicular to the normal, normalized and flipped for a mirrored texture; the tangent is the
 * binormal before the flip crossed with the normal. The original contains paired-single
 * loads and stores through the GQRs (psq_l, psq_st), which C cannot express, so it is written
 * as an asm function */
asm void CalcNBT(register _rwDlNBTDataTag *nbtData) {
#ifdef __MWERKS__ // clang-format off
    nofralloc
    lbz r4, _rwDlNBTDataTag.posCompSize(nbtData)
    rotlwi r4, r4, 1
    lwz r5, _rwDlNBTDataTag.pos0(nbtData)
    psq_l f0, 0(r5), 0, 5
    add r5, r5, r4
    psq_l f1, 0(r5), 1, 5
    lwz r5, _rwDlNBTDataTag.pos1(nbtData)
    psq_l f2, 0(r5), 0, 5
    add r5, r5, r4
    psq_l f3, 0(r5), 1, 5
    lwz r5, _rwDlNBTDataTag.pos2(nbtData)
    psq_l f4, 0(r5), 0, 5
    add r5, r5, r4
    psq_l f5, 0(r5), 1, 5
    lwz r5, _rwDlNBTDataTag.tex0(nbtData)
    psq_l f6, 0(r5), 0, 7
    lwz r5, _rwDlNBTDataTag.tex1(nbtData)
    psq_l f7, 0(r5), 0, 7
    lwz r5, _rwDlNBTDataTag.tex2(nbtData)
    psq_l f8, 0(r5), 0, 7
    ps_sub f9, f2, f0
    ps_sub f10, f3, f1
    ps_sub f11, f4, f0
    ps_sub f12, f5, f1
    ps_sub f0, f7, f6
    ps_sub f1, f8, f6
    ps_muls1 f2, f9, f1
    ps_muls1 f3, f10, f1
    ps_muls1 f4, f11, f0
    ps_muls1 f5, f12, f0
    ps_sub f6, f4, f2
    ps_sub f7, f5, f3
    ps_merge10 f1, f1, f1
    ps_mul f0, f0, f1
    ps_merge10 f1, f0, f0
    ps_cmpu0 cr2, f1, f0
    lbz r4, _rwDlNBTDataTag.nrmCompSize(nbtData)
    rotlwi r5, r4, 1
    lwz r6, _rwDlNBTDataTag.nrm0(nbtData)
    psq_l f8, 0(r6), 0, 6
    add r6, r6, r5
    psq_l f9, 0(r6), 1, 6
    add r6, r6, r4
    ps_mul f10, f8, f6
    ps_mul f11, f9, f7
    ps_sum1 f12, f10, f10, f10
    ps_sum0 f12, f11, f11, f12
    ps_merge00 f12, f12, f12
    ps_neg f12, f12
    ps_madd f0, f8, f12, f6
    ps_madd f1, f9, f12, f7
    ps_mul f2, f0, f0
    ps_mul f3, f1, f1
    ps_sum1 f12, f2, f2, f2
    ps_sum0 f12, f3, f3, f12
    ps_sub f4, f4, f4
    ps_cmpu0 cr1, f12, f4
    ble cr1, zero_length
    ps_rsqrte f12, f12
    ps_muls0 f0, f0, f12
    ps_muls0 f1, f1, f12
zero_length:
    ps_muls0 f2, f0, f9
    ps_muls0 f3, f8, f1
    ps_merge10 f8, f8, f8
    ps_mul f4, f0, f8
    ps_merge10 f5, f2, f3
    ps_merge10 f6, f3, f2
    ps_merge10 f7, f4, f4
    ps_sub f2, f5, f6
    ps_sub f3, f4, f7
    bge cr2, same_winding
    ps_neg f0, f0
    ps_neg f1, f1
same_winding:
    psq_st f0, 0(r6), 0, 6
    add r6, r6, r5
    psq_st f1, 0(r6), 1, 6
    add r6, r6, r4
    psq_st f2, 0(r6), 0, 6
    add r6, r6, r5
    psq_st f3, 0(r6), 1, 6
    blr
#endif // clang-format on
}
