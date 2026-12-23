/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the skin's native data (the byte weights
 * and indices the kernels read) and its native stream format, and the instancing of skinned
 * geometries for the skin pipeline. A debug build of another GameCube game with this version of the
 * library has the first two functions in skingcn.c, those of the native data in skinstream.c and
 * those of the instancing in instanceskin.c. */
#include "rw/rpskin.h"
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <string.h>

/* The mesh at an index of a geometry's mesh header: the meshes follow the header */
#define GEOMETRYMESH(geometry, index) (((RpMesh *)((geometry)->mesh + 1)) + (index))

/* Prepares a geometry's skin for instancing: native geometries have their vertices and normals
 * marked for reinstancing, others get the byte weights the kernels read */
RpGeometry *fn_8044E6BC(RpGeometry *geometry) {
    RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);

    if (skin != NULL) {
        if (geometry->flags & rpGEOMETRYNATIVE) {
            if (geometry->flags & rpGEOMETRYNORMALS) {
                geometry->lockedSinceLastInst |= rpGEOMETRYLOCKVERTICES | rpGEOMETRYLOCKNORMALS;
            } else {
                geometry->lockedSinceLastInst |= rpGEOMETRYLOCKVERTICES;
            }
            skin->positions = NULL;
            skin->normals = NULL;
        } else if (fn_8044E408(skin, geometry->numVertices) == NULL) {
            return NULL;
        }
    }
    return geometry;
}

/* Releases a geometry's skin data for the kernels */
RpGeometry *fn_8044E758(RpGeometry *geometry) {
    RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);

    if (skin->weights != NULL) {
        RwFree(skin->weights);
        skin->weights = NULL;
        skin->indices = NULL;
    }
    skin->positions = NULL;
    skin->normals = NULL;
    return geometry;
}

/* The size of a native skin in the stream. The bind-pose buffers go back to the geometry's
 * instanced data first, which the generic instancing then owns. */
RwInt32 fn_8044E7D0(const RpGeometry *geometry) {
    RwInt32 size;
    RpSkin *skin = RPSKINGEOMETRYGETDATA(geometry);

    /* the struct chunk header, the platform and the counts, then the used bones */
    size = skin->numBoneIds + 20;
    if (skin->maxNumWeightsForVertex > 1) {
        size += geometry->numVertices * (skin->maxNumWeightsForVertex * 2);
    }
    size += skin->numBones * sizeof(RwMatrix);
    if (skin->positions != NULL) {
        RpGameCubeInstanceData *vbHeader = (RpGameCubeInstanceData *)(geometry->repEntry + 1);

        SKINVERTEXBUFFERENTRY(vbHeader->vertexDescriptors[0].data)->ownerRef = NULL;
        vbHeader->vertexDescriptors[0].data = skin->positions;
        if (geometry->flags & rpGEOMETRYNORMALS) {
            vbHeader->vertexDescriptors[1].data = skin->normals;
        }
        geometry->repEntry->destroyNotify = fn_8046288C;
        skin->positions = NULL;
        skin->normals = NULL;
    }
    size += fn_8044BDBC(skin);
    return size;
}

/* Writes a native skin: a struct chunk with the platform, the counts, the used bones, the byte
 * indices and weights, the matrices and the split data */
RwStream *fn_8044E89C(RwStream *stream, const RpGeometry *geometry) {
    RwPlatformID id = rwID_GAMECUBE;
    RwUInt32 skinInfo;
    RwInt32 numVertices;
    RwInt32 size;
    RwInt32 maxWeights;
    const RpSkin *skin;

    if (fn_8047CEF0(stream, rwID_STRUCT, fn_8044E7D0(geometry) - 12, RW_STREAM_VERSION,
                    RW_STREAM_BUILD) == NULL) {
        return NULL;
    }
    if (fn_8047D458(stream, &id, sizeof(RwInt32)) == NULL) {
        return NULL;
    }

    numVertices = geometry->numVertices;
    skin = RPSKINGEOMETRYGETDATA(geometry);
    /* the byte lengths below use this count, read with the packed counts */
    maxWeights = skin->maxNumWeightsForVertex;
    skinInfo =
        ((maxWeights & 0xFF) << 16) | ((skin->numBoneIds & 0xFF) << 8) | (skin->numBones & 0xFF);
    if (fn_8047D458(stream, (RwInt32 *)&skinInfo, sizeof(RwUInt32)) == NULL) {
        return NULL;
    }
    if (fn_80480ED0(stream, skin->boneIds, skin->numBoneIds) == NULL) {
        return NULL;
    }
    if (skin->maxNumWeightsForVertex > 1) {
        size = maxWeights * numVertices;
        if (fn_80480ED0(stream, skin->indices, size) == NULL) {
            return NULL;
        }
        if (fn_80480ED0(stream, skin->weights, size) == NULL) {
            return NULL;
        }
    }
    if (fn_80480ED0(stream, skin->skinToBoneMatrices, skin->numBones * sizeof(RwMatrix)) == NULL) {
        return NULL;
    }
    if (fn_8044BB18(stream, skin) != NULL) {
        return stream;
    }
    return NULL;
}

/* Reads a native skin; its byte weights and indices, matrices and used bones share one block */
RwStream *fn_8044EAD0(RwStream *stream, RpGeometry *geometry) {
    RwUInt32 version;
    RwUInt32 size;
    RwUInt32 skinInfo;
    RwInt32 numVertices;
    RwPlatformID id;
    RpSkin *skin;

    if (!fn_8047CF50(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RWERRORPLUGIN(rpID_SKINPLUGIN, (E_RW_BADVERSION));
        return NULL;
    }
    if (fn_8047D868(stream, &id, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (id != rwID_GAMECUBE) {
        return NULL;
    }

    skin = RwFreeListAlloc(lbl_8056D708.freeList, rwMEMHINT_SKIN);
    memset(skin, 0, sizeof(RpSkin));
    if (fn_8047D868(stream, (RwInt32 *)&skinInfo, sizeof(RwUInt32)) == NULL) {
        return NULL;
    }
    skin->numBones = skinInfo & 0xFF;
    skin->numBoneIds = (skinInfo >> 8) & 0xFF;
    skin->maxNumWeightsForVertex = (skinInfo >> 16) & 0xFF;
    numVertices = geometry->numVertices;

    /* the rest of the chunk, after the platform and the counts */
    size -= 8;
    if (skin->maxNumWeightsForVertex > 1) {
        skin->weights = RwMalloc(size + 5, rwMEMHINT_SKIN);
        skin->indices = skin->weights + skin->maxNumWeightsForVertex * numVertices;
        skin->indices = (RwUInt8 *)(((RwUInt32)skin->indices + 3) & ~3);
        skin->skinToBoneMatrices =
            (RwMatrix *)(skin->indices + skin->maxNumWeightsForVertex * numVertices);
        skin->skinToBoneMatrices = (RwMatrix *)(((RwUInt32)skin->skinToBoneMatrices + 3) & ~3);
        skin->boneIds = (RwUInt8 *)(skin->skinToBoneMatrices + skin->numBones);

        size = skin->numBoneIds;
        if (fn_80480D4C(stream, skin->boneIds, size) != size) {
            return NULL;
        }
        size = skin->maxNumWeightsForVertex * numVertices;
        if (fn_80480D4C(stream, skin->indices, size) != size) {
            return NULL;
        }
        size = skin->maxNumWeightsForVertex * numVertices;
        if (fn_80480D4C(stream, skin->weights, size) != size) {
            return NULL;
        }
        size = skin->numBones * sizeof(RwMatrix);
        if (fn_80480D4C(stream, skin->skinToBoneMatrices, size) != size) {
            return NULL;
        }
    } else {
        skin->weights = RwMalloc(size + 3, rwMEMHINT_SKIN);
        skin->skinToBoneMatrices = (RwMatrix *)skin->weights;
        skin->skinToBoneMatrices = (RwMatrix *)(((RwUInt32)skin->skinToBoneMatrices + 3) & ~3);
        skin->boneIds = (RwUInt8 *)(skin->skinToBoneMatrices + skin->numBones);

        size = skin->numBoneIds;
        if (fn_80480D4C(stream, skin->boneIds, size) != size) {
            return NULL;
        }
        size = skin->numBones * sizeof(RwMatrix);
        if (fn_80480D4C(stream, skin->skinToBoneMatrices, size) != size) {
            return NULL;
        }
    }

    if (fn_8044BBFC(stream, skin) == NULL) {
        return NULL;
    }
    fn_8044CCC0(geometry, skin);
    return stream;
}

/* The size of an atomic's skin chunk: none, but the atomic's bind-pose buffers are given back to
 * its instanced data first */
RwInt32 fn_8044EE3C(const RpAtomic *atomic) {
    SkinAtomicData *atomicData = RPSKINATOMICGETDATA(atomic);

    if (atomicData->positions != NULL) {
        RpGameCubeInstanceData *vbHeader = (RpGameCubeInstanceData *)(atomic->repEntry + 1);

        SKINVERTEXBUFFERENTRY(vbHeader->vertexDescriptors[0].data)->ownerRef = NULL;
        vbHeader->vertexDescriptors[0].data = atomicData->positions;
        if (atomic->geometry->flags & rpGEOMETRYNORMALS) {
            vbHeader->vertexDescriptors[1].data = atomicData->normals;
        }
        atomic->repEntry->destroyNotify = fn_8046288C;
        atomicData->positions = NULL;
        atomicData->normals = NULL;
    }
    return 0;
}

/* Builds the distinct values of a skinned geometry's vertex streams and each mesh's indices into
 * them: positions, normals, prelit colors and texture coordinates, then the bone indices and
 * weights (bytes for skins with several weights per vertex). Positions and normals depend on the
 * indices and weights, and those on the positions and normals. Returns TRUE on success. */
RwBool fn_8044EEAC(RpGeometry *geometry, RpGameCubeBuiltStream **vertexDataRemapped,
                   rwGCNIndexDataRemapped ***indexDataRemapped) {
    RpGameCubeStreamSource vtxData[16];
    RpGameCubeStreamRemap *vertexDataMaps;
    rwGCNIndexData *indexData;
    RpMorphTarget *morphTarget;
    RwUInt32 numEntries;
    RwInt32 numMeshes;
    RwInt32 i;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    RpSkin *skin;

    /* the format is looked up here, but not used */
    if (vtxFmt == NULL) {
        vtxFmt = fn_80462E1C();
    }

    morphTarget = geometry->morphTarget;
    numEntries = 0;
    vtxData[numEntries].data = morphTarget->verts;
    vtxData[numEntries].type = rwDATATYPE_V3D;
    vtxData[numEntries].dependencies[0] = -1;
    numEntries++;
    if (geometry->flags & rpGEOMETRYNORMALS) {
        vtxData[numEntries].data = morphTarget->normals;
        vtxData[numEntries].type = rwDATATYPE_V3D;
        vtxData[numEntries].dependencies[0] = -1;
        numEntries++;
    }
    if (geometry->flags & rpGEOMETRYPRELIT) {
        vtxData[numEntries].data = geometry->preLitLum;
        vtxData[numEntries].type = rwDATATYPE_INT32;
        vtxData[numEntries].dependencies[0] = -1;
        numEntries++;
    }
    if (geometry->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        for (i = 0; i < geometry->numTexCoordSets; i++) {
            vtxData[numEntries].data = geometry->texCoords[i];
            vtxData[numEntries].type = rwDATATYPE_V2D;
            vtxData[numEntries].dependencies[0] = -1;
            numEntries++;
        }
    }

    skin = fn_8044CCAC(geometry);
    if (skin->maxNumWeightsForVertex > 1) {
        vtxData[numEntries].data = skin->indices;
        switch (skin->maxNumWeightsForVertex) {
        case 1:
            vtxData[numEntries].type = rwDATATYPE_INT8;
            break;
        case 2:
            vtxData[numEntries].type = rwDATATYPE_INT16;
            break;
        case 3:
            vtxData[numEntries].type = rwDATATYPE_INT24;
            break;
        case 4:
            vtxData[numEntries].type = rwDATATYPE_INT32;
            break;
        }
    } else {
        vtxData[numEntries].data = skin->vertexBoneIndices;
        vtxData[numEntries].type = rwDATATYPE_INT32;
    }
    vtxData[numEntries].dependencies[0] = -1;
    numEntries++;
    if (skin->maxNumWeightsForVertex > 1) {
        vtxData[numEntries].data = skin->weights;
        vtxData[numEntries].type = vtxData[numEntries - 1].type;
        vtxData[numEntries].dependencies[0] = -1;
        numEntries++;
    } else {
        vtxData[numEntries].data = skin->vertexBoneWeights;
        vtxData[numEntries].type = rwDATATYPE_V4D;
        vtxData[numEntries].dependencies[0] = -1;
        numEntries++;
    }

    if (geometry->flags & rpGEOMETRYNORMALS) {
        vtxData[0].dependencies[0] = 1;
        vtxData[0].dependencies[1] = numEntries - 2;
        vtxData[0].dependencies[2] = numEntries - 1;
        vtxData[0].dependencies[3] = -1;
        vtxData[1].dependencies[0] = 0;
        vtxData[1].dependencies[1] = numEntries - 2;
        vtxData[1].dependencies[2] = numEntries - 1;
        vtxData[1].dependencies[3] = -1;
        vtxData[numEntries - 2].dependencies[0] = 0;
        vtxData[numEntries - 2].dependencies[1] = 1;
        vtxData[numEntries - 2].dependencies[2] = numEntries - 1;
        vtxData[numEntries - 2].dependencies[3] = -1;
        vtxData[numEntries - 1].dependencies[0] = 0;
        vtxData[numEntries - 1].dependencies[1] = 1;
        vtxData[numEntries - 1].dependencies[2] = numEntries - 2;
        vtxData[numEntries - 1].dependencies[3] = -1;
    } else {
        vtxData[0].dependencies[0] = numEntries - 2;
        vtxData[0].dependencies[1] = numEntries - 1;
        vtxData[0].dependencies[2] = -1;
        vtxData[numEntries - 2].dependencies[0] = 0;
        vtxData[numEntries - 2].dependencies[1] = numEntries - 1;
        vtxData[numEntries - 2].dependencies[2] = -1;
        vtxData[numEntries - 1].dependencies[0] = 0;
        vtxData[numEntries - 1].dependencies[1] = numEntries - 2;
        vtxData[numEntries - 1].dependencies[2] = -1;
    }

    vertexDataMaps = fn_80466194(vtxData, numEntries, geometry->numVertices);
    if (vertexDataMaps == NULL) {
        return FALSE;
    }
    *vertexDataRemapped = fn_80465ED4(vertexDataMaps, vtxData, numEntries, geometry->numVertices);
    if (*vertexDataRemapped == NULL) {
        RwFree(vertexDataMaps);
        return FALSE;
    }

    /* each mesh's indices, once per stream other than the bone indices and weights */
    numMeshes = geometry->mesh->numMeshes;
    indexData =
        RwMalloc((numEntries - 2) * (numMeshes * sizeof(rwGCNIndexData)), rwMEMHINT_SKINTEMP);
    if (indexData == NULL) {
        RwFree(*vertexDataRemapped);
        RwFree(vertexDataMaps);
        return FALSE;
    }
    memset(indexData, 0, (numEntries - 2) * (numMeshes * sizeof(rwGCNIndexData)));
    for (i = 0; i < numMeshes; i++) {
        RpMesh *mesh = GEOMETRYMESH(geometry, i);
        RwUInt32 j;

        for (j = 0; j < numEntries - 2; j++) {
            indexData[i * (numEntries - 2) + j].indices = mesh->indices;
        }
    }

    *indexDataRemapped = RwMalloc(numMeshes * sizeof(rwGCNIndexDataRemapped *), rwMEMHINT_SKIN);
    if (*indexDataRemapped == NULL) {
        RwFree(indexData);
        RwFree(*vertexDataRemapped);
        RwFree(vertexDataMaps);
        return FALSE;
    }
    for (i = 0; i < numMeshes; i++) {
        RpMesh *mesh = GEOMETRYMESH(geometry, i);

        (*indexDataRemapped)[i] = fn_80465CDC(vertexDataMaps, &indexData[i * (numEntries - 2)],
                                              numEntries - 2, mesh->numIndices);
        if ((*indexDataRemapped)[i] == NULL) {
            /* (sic) frees only the earlier index lists, and not the first of them */
            while (--i > 0) {
                RwFree((*indexDataRemapped)[i]);
            }
            return FALSE;
        }
    }

    RwFree(indexData);
    RwFree(vertexDataMaps);
    return TRUE;
}

/* The vertex descriptors of a skinned geometry */
RpGameCubeVertexDescBuilder lbl_805E1560;

/* The GX index type for a stream with count distinct values */
#define SKININDEXTYPE(count) ((count) >= 255 ? GX_INDEX16 : GX_INDEX8)

/* Describes a skinned geometry's vertices to GX: a matrix index for rigid skins, then indexed
 * positions, normals (or normals, binormals and tangents), prelit colors and texture coordinates
 * in the geometry's vertex format */
RpGameCubeVertexDescBuilder *fn_8044F4D0(RpGeometry *geometry,
                                         RpGameCubeBuiltStream *vertexDataRemapped) {
    RwUInt32 numAttr;
    RpGameCubeVertexFormat *vtxFmt;
    RpSkin *skin = fn_8044CCAC(geometry);
    RwInt32 j;

    vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    if (vtxFmt == NULL) {
        vtxFmt = fn_80462E1C();
    }

    fn_8046FC1C(&lbl_805E1560);
    fn_8046FC48(&lbl_805E1560, 0);
    if (skin->maxNumWeightsForVertex == 1) {
        fn_8046FF34(&lbl_805E1560, GX_VA_PNMTXIDX, GX_DIRECT);
    }
    fn_8046FC50(&lbl_805E1560, GX_VA_POS, GX_POS_XYZ, vtxFmt->posType, vtxFmt->posFrac);
    numAttr = 0;
    fn_8046FF34(&lbl_805E1560, GX_VA_POS, SKININDEXTYPE(vertexDataRemapped[numAttr].count));
    numAttr++;

    if (geometry->flags & rpGEOMETRYNORMALS) {
        if (vtxFmt->normalNbt != 0) {
            fn_8046FC50(&lbl_805E1560, GX_VA_NBT, GX_NRM_NBT, vtxFmt->normalType, 0);
            fn_8046FF34(&lbl_805E1560, GX_VA_NBT, SKININDEXTYPE(vertexDataRemapped[numAttr].count));
        } else {
            fn_8046FC50(&lbl_805E1560, GX_VA_NRM, GX_NRM_XYZ, vtxFmt->normalType, 0);
            fn_8046FF34(&lbl_805E1560, GX_VA_NRM, SKININDEXTYPE(vertexDataRemapped[numAttr].count));
        }
        numAttr++;
    }
    if (geometry->flags & rpGEOMETRYPRELIT) {
        fn_8046FC50(&lbl_805E1560, GX_VA_CLR0,
                    vtxFmt->colorType > GX_RGBX8 ? GX_CLR_RGBA : GX_CLR_RGB, vtxFmt->colorType, 0);
        fn_8046FF34(&lbl_805E1560, GX_VA_CLR0, SKININDEXTYPE(vertexDataRemapped[numAttr].count));
        numAttr++;
    }
    if (geometry->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        for (j = 0; j < geometry->numTexCoordSets; j++) {
            fn_8046FC50(&lbl_805E1560, GX_VA_TEX0 + j, GX_TEX_ST, vtxFmt->texCoordType[j],
                        vtxFmt->texCoordFrac[j]);
            fn_8046FF34(&lbl_805E1560, GX_VA_TEX0 + j,
                        SKININDEXTYPE(vertexDataRemapped[numAttr].count));
            numAttr++;
        }
    }

    fn_8047046C(&lbl_805E1560, numAttr);
    return &lbl_805E1560;
}

/* Sets the source of a geometry's vertex attributes: its remapped streams. A debug build of another
 * GameCube game with this version of the library has it as a function of its own, with this name
 * and these parameters. The same holds for the three functions below that fill in a source. Each of
 * the four looks the vertex format up again without using it. */
static inline void VertexDataSetupOptimized(RpGameCubeVertexSource *vtxBufferData,
                                            RpGameCubeBuiltStream *vtxDataRemapped,
                                            RpGeometry *geometry) {
    RwUInt32 numElements;
    RwUInt32 flags = geometry->flags;
    RwUInt8 numTexCoords = geometry->numTexCoordSets;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    RwUInt32 i;

    if (vtxFmt == NULL) {
        vtxFmt = fn_80462E1C();
    }
    numElements = 0;
    vtxBufferData->numElements[GX_VA_POS] = vtxDataRemapped[numElements].count;
    vtxBufferData->data[GX_VA_POS] = vtxDataRemapped[numElements].data;
    numElements++;
    if (flags & rpGEOMETRYNORMALS) {
        vtxBufferData->numElements[GX_VA_NRM] = vtxDataRemapped[numElements].count;
        vtxBufferData->data[GX_VA_NRM] = vtxDataRemapped[numElements].data;
        numElements++;
    }
    if (flags & rpGEOMETRYPRELIT) {
        vtxBufferData->numElements[GX_VA_CLR0] = vtxDataRemapped[numElements].count;
        vtxBufferData->data[GX_VA_CLR0] = vtxDataRemapped[numElements].data;
        numElements++;
    }
    if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        for (i = 0; i < numTexCoords; i++) {
            vtxBufferData->numElements[GX_VA_TEX0 + i] = vtxDataRemapped[numElements].count;
            vtxBufferData->data[GX_VA_TEX0 + i] = vtxDataRemapped[numElements].data;
            numElements++;
        }
    }
}

/* Sets the source of a mesh's attribute indices: its remapped indices for each stream, and the GX
 * matrix slots of a rigid skin */
static inline void IndexDataSetupOptimized(RpGameCubeIndexSource *indexBufferData,
                                           rwGCNIndexDataRemapped *indexDataRemapped,
                                           RpGeometry *geometry, RwUInt16 *matrixIndices) {
    RwUInt32 numElements;
    RwUInt32 flags = geometry->flags;
    RwUInt8 numTexCoords = geometry->numTexCoordSets;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    RwUInt32 i;

    if (vtxFmt == NULL) {
        vtxFmt = fn_80462E1C();
    }
    if (matrixIndices != NULL) {
        indexBufferData->indices[GX_VA_PNMTXIDX] = matrixIndices;
    }
    numElements = 0;
    indexBufferData->indices[GX_VA_POS] = indexDataRemapped[numElements].indices;
    numElements++;
    if (flags & rpGEOMETRYNORMALS) {
        indexBufferData->indices[GX_VA_NRM] = indexDataRemapped[numElements].indices;
        numElements++;
    }
    if (flags & rpGEOMETRYPRELIT) {
        indexBufferData->indices[GX_VA_CLR0] = indexDataRemapped[numElements].indices;
        numElements++;
    }
    if (flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        for (i = 0; i < numTexCoords; i++) {
            indexBufferData->indices[GX_VA_TEX0 + i] = indexDataRemapped[numElements].indices;
            numElements++;
        }
    }
}

/* The GX matrix slot (3 rows each) of each index of a rigid skin's mesh: the position of the
 * vertex's bone among the mesh's split bones (at most 10), or among the skin's used bones */
RwUInt16 *fn_8044F740(RpSkin *skin, RxVertexIndex *indices, RwUInt32 *matrixIndices,
                      RwInt32 numIndices, RwUInt32 meshIndex) {
    RwInt32 j;
    RwUInt32 k;
    RwUInt16 *indexList;

    if (skin->skinSplitData.numMeshes != 0) {
        RwUInt8 *bone;
        RwUInt8 boneMap[10];
        RwUInt8 index = skin->skinSplitData.meshRLECount[meshIndex * 2] * 2;
        RwUInt8 count = skin->skinSplitData.meshRLECount[meshIndex * 2 + 1];

        bone = boneMap;
        for (j = 0; j < count; j++) {
            RwUInt8 start = skin->skinSplitData.meshRLE[index + j * 2];
            RwUInt8 run = skin->skinSplitData.meshRLE[index + j * 2 + 1];
            RwUInt8 k;

            for (k = 0; k < run; k++) {
                *bone++ = start + k;
            }
        }

        indexList = RwMalloc(numIndices * sizeof(RwUInt16), rwMEMHINT_SKIN);
        for (j = 0; j < numIndices; j++) {
            for (k = 0; k < 10; k++) {
                if (boneMap[k] == (RwUInt8)matrixIndices[indices[j]]) {
                    indexList[j] = k * 3;
                    break;
                }
            }
        }
    } else {
        indexList = RwMalloc(numIndices * sizeof(RwUInt16), rwMEMHINT_SKIN);
        for (j = 0; j < numIndices; j++) {
            for (k = 0; k < skin->numBoneIds; k++) {
                if (skin->boneIds[k] == (RwUInt8)matrixIndices[indices[j]]) {
                    indexList[j] = k * 3;
                    break;
                }
            }
        }
    }
    return indexList;
}

/* Instances a skinned geometry whose vertices are rebuilt as distinct values per stream: the
 * vertex data, a display list per mesh (triangle strips when the geometry has them) indexing each
 * stream, and for skins with several weights the built byte indices and weights */
RwResEntry *fn_8044F9E4(RpGeometry *geometry, void *owner, RwResEntry **resEntryOwner) {
    RwUInt32 i;
    RwUInt32 size;
    RwUInt32 vBufferHeaderSize;
    RwUInt32 displayListSize;
    RwUInt32 vBufferSize;
    RwResEntry *resEntry;
    void *memory;
    RpGameCubeInstanceData *vbHeader;
    RpGameCubeDisplayList *displayLists;
    RpGameCubeBuiltStream *vertexDataRemapped;
    rwGCNIndexDataRemapped **indexDataRemapped;
    RpGameCubeVertexDescBuilder *vtxDesc;
    RpGameCubeVertexSource vtxBufData;
    RwUInt8 primTypeVAT;
    RpSkin *skin;

    fn_8044EEAC(geometry, &vertexDataRemapped, &indexDataRemapped);
    vtxDesc = fn_8044F4D0(geometry, vertexDataRemapped);
    VertexDataSetupOptimized(&vtxBufData, vertexDataRemapped, geometry);

    /* the vertex data header, the display list records, then the display lists, which are aligned
     * to 32 bytes */
    vBufferHeaderSize = fn_8046EE8C(vtxDesc);
    displayListSize = geometry->mesh->numMeshes * sizeof(RpGameCubeDisplayList);
    size = vBufferHeaderSize + 31 + displayListSize;
    if (geometry->flags & rpGEOMETRYTRISTRIP) {
        primTypeVAT = GX_TRIANGLESTRIP;
    } else {
        primTypeVAT = GX_TRIANGLES;
    }
    /* the original reloads geometry->mesh after the calls in this loop and in the second one below,
     * so each mesh is read through the geometry at every use */
    for (i = 0; i < geometry->mesh->numMeshes; i++) {
        if (geometry->flags & rpGEOMETRYTRISTRIP) {
            RwUInt32 numStrips;
            RwUInt32 numIndices;

            fn_8046D8C8(indexDataRemapped[i][0].indices, GEOMETRYMESH(geometry, i)->numIndices,
                        &numStrips, &numIndices, TRUE);
            size += fn_8046B094(vtxDesc, numStrips, numIndices);
        } else {
            RwUInt32 numIndices = GEOMETRYMESH(geometry, i)->numIndices;

            size += fn_8046B094(vtxDesc, 1, numIndices);
        }
    }
    vBufferSize = fn_8046EEA0(vtxDesc, &vtxBufData);
    size += vBufferSize;

    resEntry = RwMalloc(size + sizeof(RwResEntry), rwMEMHINT_SKIN);
    resEntry->link.next = NULL;
    resEntry->link.prev = NULL;
    resEntry->owner = owner;
    resEntry->size = size;
    resEntry->ownerRef = resEntryOwner;
    resEntry->destroyNotify = fn_8046288C;
    *resEntryOwner = resEntry;

    memory = resEntry + 1;
    memset(memory, 0, size);
    vbHeader = memory;
    vbHeader->syncToken = lbl_805F1678;
    vbHeader->serialNum = geometry->mesh->serialNum;
    vbHeader->flags = 0;
    if (geometry->flags & rpGEOMETRYPRELIT) {
        RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);

        /* whether the colors need alpha */
        if (vtxFmt == NULL) {
            RwInt32 i;

            vbHeader->flags &= ~rpGAMECUBEINSTANCEPRELITALPHA;
            for (i = 0; i < geometry->numVertices; i++) {
                if (geometry->preLitLum[i].alpha < 255) {
                    vbHeader->flags |= rpGAMECUBEINSTANCEPRELITALPHA;
                    break;
                }
            }
        } else if (vtxFmt->colorType > GX_RGBX8) {
            vbHeader->flags |= rpGAMECUBEINSTANCEPRELITALPHA;
        } else {
            vbHeader->flags &= ~rpGAMECUBEINSTANCEPRELITALPHA;
        }
    }

    memory = (RwUInt8 *)memory + vBufferHeaderSize;
    displayLists = memory;
    memory = (RwUInt8 *)memory + displayListSize;
    memory = (void *)OSRoundUp32B(memory);
    skin = fn_8044CCAC(geometry);
    for (i = 0; i < geometry->mesh->numMeshes; i++) {
        RwUInt32 numStrips;
        RwUInt32 numIndices;
        RwUInt32 displayListstride;
        RwUInt32 displayListSize;
        RpGameCubeIndexSource displayListData;
        RwUInt16 *matrixIndices = NULL;

        if (geometry->flags & rpGEOMETRYTRISTRIP) {
            fn_8046D8C8(indexDataRemapped[i][0].indices, GEOMETRYMESH(geometry, i)->numIndices,
                        &numStrips, &numIndices, TRUE);
        } else {
            numIndices = GEOMETRYMESH(geometry, i)->numIndices;
            numStrips = 1;
        }
        displayListSize = fn_8046B094(vtxDesc, numStrips, numIndices);
        fn_8046B0E0(&displayLists[i], i, displayListSize, memory);

        if (skin->maxNumWeightsForVertex > 1) {
            IndexDataSetupOptimized(&displayListData, indexDataRemapped[i], geometry, NULL);
        } else {
            RwInt32 numElements;
            RwInt32 numTexCoords;

            /* the matrix indices follow the positions, normals, colors and texture coordinates */
            numElements = 1;
            if (geometry->flags & rpGEOMETRYNORMALS) {
                numElements++;
            }
            if (geometry->flags & rpGEOMETRYPRELIT) {
                numElements++;
            }
            if (geometry->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
                for (numTexCoords = 0; numTexCoords < geometry->numTexCoordSets; numTexCoords++) {
                    numElements++;
                }
            }
            matrixIndices = fn_8044F740(skin, indexDataRemapped[i][0].indices,
                                        vertexDataRemapped[numElements].data,
                                        GEOMETRYMESH(geometry, i)->numIndices, i);
            IndexDataSetupOptimized(&displayListData, indexDataRemapped[i], geometry,
                                    matrixIndices);
        }
        displayListstride = fn_8046ACBC(vtxDesc);
        fn_8046E594(vtxDesc, &displayLists[i], &displayListData,
                    GEOMETRYMESH(geometry, i)->numIndices,
                    (geometry->flags & rpGEOMETRYTRISTRIP) ? TRUE : FALSE, displayListstride, TRUE,
                    primTypeVAT, NULL);
        if (matrixIndices != NULL) {
            RwFree(matrixIndices);
        }
        memory = (RwUInt8 *)memory + displayListSize;
    }

    fn_8046F208(vtxDesc, vbHeader, &vtxBufData, memory);
    fn_8046F6CC(vtxDesc, vbHeader, &vtxBufData, FALSE, NULL);
    if (skin->maxNumWeightsForVertex > 1) {
        RwInt32 numElements;
        RwInt32 numTexCoords;

        /* the matrix indices and weights follow the other streams, as above */
        numElements = 1;
        if (geometry->flags & rpGEOMETRYNORMALS) {
            numElements++;
        }
        if (geometry->flags & rpGEOMETRYPRELIT) {
            numElements++;
        }
        if (geometry->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
            for (numTexCoords = 0; numTexCoords < geometry->numTexCoordSets; numTexCoords++) {
                numElements++;
            }
        }
        memcpy(skin->indices, vertexDataRemapped[numElements].data,
               skin->maxNumWeightsForVertex * vertexDataRemapped[numElements].count);
        memcpy(skin->weights, vertexDataRemapped[numElements + 1].data,
               skin->maxNumWeightsForVertex * vertexDataRemapped[numElements + 1].count);
    }
    geometry->numVertices = vertexDataRemapped[0].count;
    DCFlushRange(vbHeader, size);
    GXInvalidateVtxCache();

    for (i = 0; i < geometry->mesh->numMeshes; i++) {
        RwFree(indexDataRemapped[i]);
    }
    RwFree(indexDataRemapped);
    RwFree(vertexDataRemapped);
    return resEntry;
}

/* Describes a rigid skinned geometry's vertices to GX: a matrix index, then positions, normals
 * (or normals, binormals and tangents), prelit colors and texture coordinates indexed by vertex */
RpGameCubeVertexDescBuilder *fn_80450448(RpGeometry *geometry) {
    RwUInt32 numAttr;
    RwUInt32 numVerts = geometry->numVertices;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    RwInt32 j;

    if (vtxFmt == NULL) {
        vtxFmt = fn_80462E1C();
    }

    fn_8046FC1C(&lbl_805E1560);
    fn_8046FC48(&lbl_805E1560, 0);
    fn_8046FF34(&lbl_805E1560, GX_VA_PNMTXIDX, GX_DIRECT);
    fn_8046FC50(&lbl_805E1560, GX_VA_POS, GX_POS_XYZ, vtxFmt->posType, vtxFmt->posFrac);
    fn_8046FF34(&lbl_805E1560, GX_VA_POS, SKININDEXTYPE(numVerts));
    numAttr = 1;

    if (geometry->flags & rpGEOMETRYNORMALS) {
        if (vtxFmt->normalNbt != 0) {
            fn_8046FC50(&lbl_805E1560, GX_VA_NBT, GX_NRM_NBT, vtxFmt->normalType, 0);
            fn_8046FF34(&lbl_805E1560, GX_VA_NBT, SKININDEXTYPE(numVerts));
        } else {
            fn_8046FC50(&lbl_805E1560, GX_VA_NRM, GX_NRM_XYZ, vtxFmt->normalType, 0);
            fn_8046FF34(&lbl_805E1560, GX_VA_NRM, SKININDEXTYPE(numVerts));
        }
        numAttr = 2;
    }
    if (geometry->flags & rpGEOMETRYPRELIT) {
        fn_8046FC50(&lbl_805E1560, GX_VA_CLR0,
                    vtxFmt->colorType > GX_RGBX8 ? GX_CLR_RGBA : GX_CLR_RGB, vtxFmt->colorType, 0);
        fn_8046FF34(&lbl_805E1560, GX_VA_CLR0, SKININDEXTYPE(numVerts));
        numAttr++;
    }
    if (geometry->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        for (j = 0; j < geometry->numTexCoordSets; j++) {
            fn_8046FC50(&lbl_805E1560, GX_VA_TEX0 + j, GX_TEX_ST, vtxFmt->texCoordType[j],
                        vtxFmt->texCoordFrac[j]);
            fn_8046FF34(&lbl_805E1560, GX_VA_TEX0 + j, SKININDEXTYPE(numVerts));
            numAttr++;
        }
    }

    fn_8047046C(&lbl_805E1560, numAttr);
    return &lbl_805E1560;
}

/* Sets the source of a geometry's vertex attributes: its own arrays, which are all indexed by
 * vertex. The debug build has numElements here too. Nothing reads it; that it is counted, as in
 * VertexDataSetupOptimized, is inferred. */
static inline void VertexDataFastSetup(RpGameCubeVertexSource *vtxBufferData,
                                       RpGeometry *geometry) {
    RwUInt32 numElements;
    RpMorphTarget *morphTarget;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    RwInt32 i;

    if (vtxFmt == NULL) {
        vtxFmt = fn_80462E1C();
    }

    numElements = 0;
    morphTarget = geometry->morphTarget;
    vtxBufferData->numElements[GX_VA_POS] = geometry->numVertices;
    vtxBufferData->data[GX_VA_POS] = morphTarget->verts;
    numElements++;
    if (geometry->flags & rpGEOMETRYNORMALS) {
        vtxBufferData->numElements[GX_VA_NRM] = geometry->numVertices;
        vtxBufferData->data[GX_VA_NRM] = morphTarget->normals;
        numElements++;
    }
    if (geometry->flags & rpGEOMETRYPRELIT) {
        vtxBufferData->numElements[GX_VA_CLR0] = geometry->numVertices;
        vtxBufferData->data[GX_VA_CLR0] = geometry->preLitLum;
        numElements++;
    }
    if (geometry->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        for (i = 0; i < geometry->numTexCoordSets; i++) {
            vtxBufferData->numElements[GX_VA_TEX0 + i] = geometry->numVertices;
            vtxBufferData->data[GX_VA_TEX0 + i] = geometry->texCoords[i];
            numElements++;
        }
    }
}

/* Sets the source of a rigid mesh's attribute indices: its own indices for every stream, and the GX
 * matrix slots of its vertices */
static inline void IndexDataSetupFast(RpGameCubeIndexSource *indexBufferData,
                                      RxVertexIndex *indices, RwUInt16 *matrixIndices,
                                      RpGeometry *geometry) {
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    RwInt32 i;

    if (vtxFmt == NULL) {
        vtxFmt = fn_80462E1C();
    }

    indexBufferData->indices[GX_VA_PNMTXIDX] = matrixIndices;
    indexBufferData->indices[GX_VA_POS] = indices;
    if (geometry->flags & rpGEOMETRYNORMALS) {
        indexBufferData->indices[GX_VA_NRM] = indices;
    }
    if (geometry->flags & rpGEOMETRYPRELIT) {
        indexBufferData->indices[GX_VA_CLR0] = indices;
    }
    if (geometry->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        for (i = 0; i < geometry->numTexCoordSets; i++) {
            indexBufferData->indices[GX_VA_TEX0 + i] = indices;
        }
    }
}

/* The GX matrix slot (3 rows each) of each index of a rigid skin's mesh, as fn_8044F740 */
RwUInt16 *fn_8045066C(RpSkin *skin, RpMesh *mesh, RwUInt32 meshIndex) {
    RwUInt32 j;
    RwUInt32 k;
    RwUInt16 *indexList;

    if (skin->skinSplitData.numMeshes != 0) {
        RwUInt8 *bone;
        RwUInt8 boneMap[10];
        RwUInt8 index = skin->skinSplitData.meshRLECount[meshIndex * 2] * 2;
        RwUInt8 count = skin->skinSplitData.meshRLECount[meshIndex * 2 + 1];

        bone = boneMap;
        for (j = 0; j < count; j++) {
            RwUInt8 start = skin->skinSplitData.meshRLE[index + j * 2];
            RwUInt8 run = skin->skinSplitData.meshRLE[index + j * 2 + 1];
            RwUInt8 k;

            for (k = 0; k < run; k++) {
                *bone++ = start + k;
            }
        }

        indexList = RwMalloc(mesh->numIndices * sizeof(RwUInt16), rwMEMHINT_SKIN);
        for (j = 0; j < mesh->numIndices; j++) {
            for (k = 0; k < 10; k++) {
                if (boneMap[k] == (RwUInt8)skin->vertexBoneIndices[mesh->indices[j]]) {
                    indexList[j] = k * 3;
                    break;
                }
            }
        }
    } else {
        indexList = RwMalloc(mesh->numIndices * sizeof(RwUInt16), rwMEMHINT_SKIN);
        for (j = 0; j < mesh->numIndices; j++) {
            for (k = 0; k < skin->numBoneIds; k++) {
                if (skin->boneIds[k] == (RwUInt8)skin->vertexBoneIndices[mesh->indices[j]]) {
                    indexList[j] = k * 3;
                    break;
                }
            }
        }
    }
    return indexList;
}

/* Instances a rigid skinned geometry: indexed vertex data and a display list per mesh whose
 * vertices carry their bone's GX matrix slot */
RwResEntry *fn_80450938(RpGeometry *geometry, void *owner, RwResEntry **resEntryOwner) {
    RwUInt32 i;
    RwUInt32 size;
    RwUInt32 vBufferHeaderSize;
    RwUInt32 displayListSize;
    RwUInt32 vBufferSize;
    RwResEntry *resEntry;
    void *memory;
    RpGameCubeInstanceData *vbHeader;
    RpGameCubeDisplayList *displayLists;
    RpGameCubeVertexDescBuilder *vtxDesc;
    RpGameCubeVertexSource vtxBufData;
    RwUInt8 primTypeVAT;
    RpSkin *skin = fn_8044CCAC(geometry);

    vtxDesc = fn_80450448(geometry);
    VertexDataFastSetup(&vtxBufData, geometry);

    /* the vertex data header, the display list records, then the display lists, which are aligned
     * to 32 bytes */
    vBufferHeaderSize = fn_8046EE8C(vtxDesc);
    displayListSize = geometry->mesh->numMeshes * sizeof(RpGameCubeDisplayList);
    size = vBufferHeaderSize + 31 + displayListSize;
    if (geometry->flags & rpGEOMETRYTRISTRIP) {
        primTypeVAT = GX_TRIANGLESTRIP;
    } else {
        primTypeVAT = GX_TRIANGLES;
    }
    for (i = 0; i < geometry->mesh->numMeshes; i++) {
        RwUInt32 numIndices = GEOMETRYMESH(geometry, i)->numIndices;

        size += fn_8046B094(vtxDesc, 1, numIndices);
    }
    vBufferSize = fn_8046EEA0(vtxDesc, &vtxBufData);
    size += vBufferSize;

    if (geometry->flags & rpGEOMETRYNATIVEINSTANCE) {
        resEntry = RwMalloc(size + sizeof(RwResEntry), rwMEMHINT_SKIN);
        resEntry->link.next = NULL;
        resEntry->link.prev = NULL;
        resEntry->owner = owner;
        resEntry->size = size;
        resEntry->ownerRef = resEntryOwner;
        resEntry->destroyNotify = fn_8046288C;
        *resEntryOwner = resEntry;
    } else {
        resEntry = fn_80480878(owner, resEntryOwner, size, fn_8046288C);
    }

    memory = resEntry + 1;
    memset(memory, 0, size);
    vbHeader = memory;
    vbHeader->syncToken = lbl_805F1678;
    vbHeader->serialNum = geometry->mesh->serialNum;
    vbHeader->flags = 0;
    if (geometry->flags & rpGEOMETRYPRELIT) {
        RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);

        /* whether the colors need alpha */
        if (vtxFmt == NULL) {
            RwInt32 i;

            vbHeader->flags &= ~rpGAMECUBEINSTANCEPRELITALPHA;
            for (i = 0; i < geometry->numVertices; i++) {
                if (geometry->preLitLum[i].alpha < 255) {
                    vbHeader->flags |= rpGAMECUBEINSTANCEPRELITALPHA;
                    break;
                }
            }
        } else if (vtxFmt->colorType > GX_RGBX8) {
            vbHeader->flags |= rpGAMECUBEINSTANCEPRELITALPHA;
        } else {
            vbHeader->flags &= ~rpGAMECUBEINSTANCEPRELITALPHA;
        }
    }

    memory = (RwUInt8 *)memory + vBufferHeaderSize;
    displayLists = memory;
    memory = (RwUInt8 *)memory + displayListSize;
    memory = (void *)OSRoundUp32B(memory);
    for (i = 0; i < geometry->mesh->numMeshes; i++) {
        RwUInt32 displayListSize;
        RpGameCubeIndexSource displayListData;
        RwUInt16 *matrixIndices;
        RpMesh *mesh = GEOMETRYMESH(geometry, i);

        displayListSize = fn_8046B094(vtxDesc, 1, mesh->numIndices);
        fn_8046B0E0(&displayLists[i], i, displayListSize, memory);
        matrixIndices = fn_8045066C(skin, mesh, i);
        IndexDataSetupFast(&displayListData, mesh->indices, matrixIndices, geometry);
        /* the original reads geometry->mesh again for this call (USA (GUPE8P) 0x80450CC4) */
        fn_8046E594(vtxDesc, &displayLists[i], &displayListData,
                    GEOMETRYMESH(geometry, i)->numIndices, FALSE, fn_8046ACBC(vtxDesc), TRUE,
                    primTypeVAT, NULL);
        RwFree(matrixIndices);
        memory = (RwUInt8 *)memory + displayListSize;
    }

    fn_8046F208(vtxDesc, vbHeader, &vtxBufData, memory);
    fn_8046F6CC(vtxDesc, vbHeader, &vtxBufData, FALSE, NULL);
    DCFlushRange(vbHeader, size);
    GXInvalidateVtxCache();
    return resEntry;
}
