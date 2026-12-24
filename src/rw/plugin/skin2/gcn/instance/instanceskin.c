/* RenderWare skinning plugin (plugin ID 0x116), GameCube: the instancing of skinned geometries for
 * the skin pipeline. */
#include "rw/rpskin.h"
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <string.h>

/* The mesh at an index of a geometry's mesh header: the meshes follow the header */
#define GEOMETRYMESH(geometry, index) (((RpMesh *)((geometry)->mesh + 1)) + (index))

/* Builds the distinct values of a skinned geometry's vertex streams and each mesh's indices into
 * them: positions, normals, prelit colors and texture coordinates, then the bone indices and
 * weights (bytes for skins with several weights per vertex). Positions and normals depend on the
 * indices and weights, and those on the positions and normals. Returns TRUE on success. */
static RwBool ReconditionVertexIndexData(RpGeometry *geometry,
                                         RpGameCubeBuiltStream **vertexDataRemapped,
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
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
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

    skin = RpSkinGeometryGetSkin(geometry);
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

    vertexDataMaps = VertexDataCreateMaps(vtxData, numEntries, geometry->numVertices);
    if (vertexDataMaps == NULL) {
        return FALSE;
    }
    *vertexDataRemapped =
        VertexDataCreateRemapped(vertexDataMaps, vtxData, numEntries, geometry->numVertices);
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

        (*indexDataRemapped)[i] = IndexDataCreateRemapped(
            vertexDataMaps, &indexData[i * (numEntries - 2)], numEntries - 2, mesh->numIndices);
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
static RpGameCubeVertexDescBuilder VtxDesc;

/* The GX index type for a stream with count distinct values */
#define SKININDEXTYPE(count) ((count) >= 255 ? rwGCNAT_INDEX16 : rwGCNAT_INDEX8)

/* Describes a skinned geometry's vertices to GX: a matrix index for rigid skins, then indexed
 * positions, normals (or normals, binormals and tangents), prelit colors and texture coordinates
 * in the geometry's vertex format */
static RpGameCubeVertexDescBuilder *
VtxDescInitOptimized(RpGeometry *geometry, RpGameCubeBuiltStream *vertexDataRemapped) {
    RwUInt32 numAttr;
    RpGameCubeVertexFormat *vtxFmt;
    RpSkin *skin = RpSkinGeometryGetSkin(geometry);
    RwInt32 j;

    vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    if (vtxFmt == NULL) {
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
    }

    _rwVertexDescriptorInit(&VtxDesc);
    _rwGCNVertexDescSetVAT(&VtxDesc, 0);
    if (skin->maxNumWeightsForVertex == 1) {
        _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_PNMTXIDX, rwGCNAT_DIRECT);
    }
    _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_POS, rwGCNCC_POS_XYZ, vtxFmt->posType,
                                   vtxFmt->posFrac);
    numAttr = 0;
    _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_POS,
                                   SKININDEXTYPE(vertexDataRemapped[numAttr].count));
    numAttr++;

    if (geometry->flags & rpGEOMETRYNORMALS) {
        if (vtxFmt->normalNbt != 0) {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_NBT, rwGCNCC_NRM_NBT,
                                           vtxFmt->normalType, 0);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_NBT,
                                           SKININDEXTYPE(vertexDataRemapped[numAttr].count));
        } else {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_NRM, rwGCNCC_NRM_XYZ,
                                           vtxFmt->normalType, 0);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_NRM,
                                           SKININDEXTYPE(vertexDataRemapped[numAttr].count));
        }
        numAttr++;
    }
    if (geometry->flags & rpGEOMETRYPRELIT) {
        _rwGCNVertexDescSetElementAttr(
            &VtxDesc, rwGCNVA_CLR0,
            vtxFmt->colorType > rpRGBX8 ? rwGCNCC_CLR_RGBA : rwGCNCC_CLR_RGB, vtxFmt->colorType, 0);
        _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_CLR0,
                                       SKININDEXTYPE(vertexDataRemapped[numAttr].count));
        numAttr++;
    }
    if (geometry->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        for (j = 0; j < geometry->numTexCoordSets; j++) {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_TEX0 + j, rwGCNCC_TEX_ST,
                                           vtxFmt->texCoordType[j], vtxFmt->texCoordFrac[j]);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_TEX0 + j,
                                           SKININDEXTYPE(vertexDataRemapped[numAttr].count));
            numAttr++;
        }
    }

    _rwGCNVertexDescSetNumIndexedAttr(&VtxDesc, numAttr);
    return &VtxDesc;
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
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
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
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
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
static RwUInt16 *CreateMatrixIndexListOptimized(RpSkin *skin, RxVertexIndex *indices,
                                                RwUInt32 *matrixIndices, RwInt32 numIndices,
                                                RwUInt32 meshIndex) {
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
RwResEntry *_rwDlGeometrySkinInstanceOptimized(RpGeometry *geometry, void *owner,
                                               RwResEntry **resEntryOwner) {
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

    ReconditionVertexIndexData(geometry, &vertexDataRemapped, &indexDataRemapped);
    vtxDesc = VtxDescInitOptimized(geometry, vertexDataRemapped);
    VertexDataSetupOptimized(&vtxBufData, vertexDataRemapped, geometry);

    /* the vertex data header, the display list records, then the display lists, which are aligned
     * to 32 bytes */
    vBufferHeaderSize = _rwGCNVertexBufferHeaderGetSize(vtxDesc);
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

            _rwGCNTriStripGetStats(indexDataRemapped[i][0].indices,
                                   GEOMETRYMESH(geometry, i)->numIndices, &numStrips, &numIndices,
                                   TRUE);
            size += _rwGCNDisplayListGetSize(vtxDesc, numStrips, numIndices);
        } else {
            RwUInt32 numIndices = GEOMETRYMESH(geometry, i)->numIndices;

            size += _rwGCNDisplayListGetSize(vtxDesc, 1, numIndices);
        }
    }
    vBufferSize = _rwGCNVertexBufferGetSize(vtxDesc, &vtxBufData);
    size += vBufferSize;

    resEntry = RwMalloc(size + sizeof(RwResEntry), rwMEMHINT_SKIN);
    resEntry->link.next = NULL;
    resEntry->link.prev = NULL;
    resEntry->owner = owner;
    resEntry->size = size;
    resEntry->ownerRef = resEntryOwner;
    resEntry->destroyNotify = _rxGCResEntryWaitDone;
    *resEntryOwner = resEntry;

    memory = resEntry + 1;
    memset(memory, 0, size);
    vbHeader = memory;
    vbHeader->syncToken = _RwDlTokenLastSeen;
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
        } else if (vtxFmt->colorType > rpRGBX8) {
            vbHeader->flags |= rpGAMECUBEINSTANCEPRELITALPHA;
        } else {
            vbHeader->flags &= ~rpGAMECUBEINSTANCEPRELITALPHA;
        }
    }

    memory = (RwUInt8 *)memory + vBufferHeaderSize;
    displayLists = memory;
    memory = (RwUInt8 *)memory + displayListSize;
    memory = (void *)OSRoundUp32B(memory);
    skin = RpSkinGeometryGetSkin(geometry);
    for (i = 0; i < geometry->mesh->numMeshes; i++) {
        RwUInt32 numStrips;
        RwUInt32 numIndices;
        RwUInt32 displayListstride;
        RwUInt32 displayListSize;
        RpGameCubeIndexSource displayListData;
        RwUInt16 *matrixIndices = NULL;

        if (geometry->flags & rpGEOMETRYTRISTRIP) {
            _rwGCNTriStripGetStats(indexDataRemapped[i][0].indices,
                                   GEOMETRYMESH(geometry, i)->numIndices, &numStrips, &numIndices,
                                   TRUE);
        } else {
            numIndices = GEOMETRYMESH(geometry, i)->numIndices;
            numStrips = 1;
        }
        displayListSize = _rwGCNDisplayListGetSize(vtxDesc, numStrips, numIndices);
        _rwGCNDisplayListInitialize(&displayLists[i], i, displayListSize, memory);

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
            matrixIndices = CreateMatrixIndexListOptimized(
                skin, indexDataRemapped[i][0].indices, vertexDataRemapped[numElements].data,
                GEOMETRYMESH(geometry, i)->numIndices, i);
            IndexDataSetupOptimized(&displayListData, indexDataRemapped[i], geometry,
                                    matrixIndices);
        }
        displayListstride = _rwGCNDisplayListGetStride(vtxDesc);
        _rwGCNDisplayListFill(vtxDesc, &displayLists[i], &displayListData,
                              GEOMETRYMESH(geometry, i)->numIndices,
                              (geometry->flags & rpGEOMETRYTRISTRIP) ? TRUE : FALSE,
                              displayListstride, TRUE, primTypeVAT, NULL);
        if (matrixIndices != NULL) {
            RwFree(matrixIndices);
        }
        memory = (RwUInt8 *)memory + displayListSize;
    }

    _rwGCNVertexBufferInitialize(vtxDesc, vbHeader, &vtxBufData, memory);
    _rwGCNVertexBufferFill(vtxDesc, vbHeader, &vtxBufData, FALSE, NULL);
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
static RpGameCubeVertexDescBuilder *VtxDescInitFast(RpGeometry *geometry) {
    RwUInt32 numAttr;
    RwUInt32 numVerts = geometry->numVertices;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    RwInt32 j;

    if (vtxFmt == NULL) {
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
    }

    _rwVertexDescriptorInit(&VtxDesc);
    _rwGCNVertexDescSetVAT(&VtxDesc, 0);
    _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_PNMTXIDX, rwGCNAT_DIRECT);
    _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_POS, rwGCNCC_POS_XYZ, vtxFmt->posType,
                                   vtxFmt->posFrac);
    _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_POS, SKININDEXTYPE(numVerts));
    numAttr = 1;

    if (geometry->flags & rpGEOMETRYNORMALS) {
        if (vtxFmt->normalNbt != 0) {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_NBT, rwGCNCC_NRM_NBT,
                                           vtxFmt->normalType, 0);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_NBT, SKININDEXTYPE(numVerts));
        } else {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_NRM, rwGCNCC_NRM_XYZ,
                                           vtxFmt->normalType, 0);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_NRM, SKININDEXTYPE(numVerts));
        }
        numAttr = 2;
    }
    if (geometry->flags & rpGEOMETRYPRELIT) {
        _rwGCNVertexDescSetElementAttr(
            &VtxDesc, rwGCNVA_CLR0,
            vtxFmt->colorType > rpRGBX8 ? rwGCNCC_CLR_RGBA : rwGCNCC_CLR_RGB, vtxFmt->colorType, 0);
        _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_CLR0, SKININDEXTYPE(numVerts));
        numAttr++;
    }
    if (geometry->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        for (j = 0; j < geometry->numTexCoordSets; j++) {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_TEX0 + j, rwGCNCC_TEX_ST,
                                           vtxFmt->texCoordType[j], vtxFmt->texCoordFrac[j]);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_TEX0 + j, SKININDEXTYPE(numVerts));
            numAttr++;
        }
    }

    _rwGCNVertexDescSetNumIndexedAttr(&VtxDesc, numAttr);
    return &VtxDesc;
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
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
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
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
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

/* The GX matrix slot (3 rows each) of each index of a rigid skin's mesh, as
 * CreateMatrixIndexListOptimized */
static RwUInt16 *CreateMatrixIndexList(RpSkin *skin, RpMesh *mesh, RwUInt32 meshIndex) {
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
RwResEntry *_rwDlGeometrySkinInstanceFast(RpGeometry *geometry, void *owner,
                                          RwResEntry **resEntryOwner) {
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
    RpSkin *skin = RpSkinGeometryGetSkin(geometry);

    vtxDesc = VtxDescInitFast(geometry);
    VertexDataFastSetup(&vtxBufData, geometry);

    /* the vertex data header, the display list records, then the display lists, which are aligned
     * to 32 bytes */
    vBufferHeaderSize = _rwGCNVertexBufferHeaderGetSize(vtxDesc);
    displayListSize = geometry->mesh->numMeshes * sizeof(RpGameCubeDisplayList);
    size = vBufferHeaderSize + 31 + displayListSize;
    if (geometry->flags & rpGEOMETRYTRISTRIP) {
        primTypeVAT = GX_TRIANGLESTRIP;
    } else {
        primTypeVAT = GX_TRIANGLES;
    }
    for (i = 0; i < geometry->mesh->numMeshes; i++) {
        RwUInt32 numIndices = GEOMETRYMESH(geometry, i)->numIndices;

        size += _rwGCNDisplayListGetSize(vtxDesc, 1, numIndices);
    }
    vBufferSize = _rwGCNVertexBufferGetSize(vtxDesc, &vtxBufData);
    size += vBufferSize;

    if (geometry->flags & rpGEOMETRYNATIVEINSTANCE) {
        resEntry = RwMalloc(size + sizeof(RwResEntry), rwMEMHINT_SKIN);
        resEntry->link.next = NULL;
        resEntry->link.prev = NULL;
        resEntry->owner = owner;
        resEntry->size = size;
        resEntry->ownerRef = resEntryOwner;
        resEntry->destroyNotify = _rxGCResEntryWaitDone;
        *resEntryOwner = resEntry;
    } else {
        resEntry = RwResourcesAllocateResEntry(owner, resEntryOwner, size, _rxGCResEntryWaitDone);
    }

    memory = resEntry + 1;
    memset(memory, 0, size);
    vbHeader = memory;
    vbHeader->syncToken = _RwDlTokenLastSeen;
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
        } else if (vtxFmt->colorType > rpRGBX8) {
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

        displayListSize = _rwGCNDisplayListGetSize(vtxDesc, 1, mesh->numIndices);
        _rwGCNDisplayListInitialize(&displayLists[i], i, displayListSize, memory);
        matrixIndices = CreateMatrixIndexList(skin, mesh, i);
        IndexDataSetupFast(&displayListData, mesh->indices, matrixIndices, geometry);
        /* the original reads geometry->mesh again for this call (USA (GUPE8P) 0x80450CC4) */
        _rwGCNDisplayListFill(vtxDesc, &displayLists[i], &displayListData,
                              GEOMETRYMESH(geometry, i)->numIndices, FALSE,
                              _rwGCNDisplayListGetStride(vtxDesc), TRUE, primTypeVAT, NULL);
        RwFree(matrixIndices);
        memory = (RwUInt8 *)memory + displayListSize;
    }

    _rwGCNVertexBufferInitialize(vtxDesc, vbHeader, &vtxBufData, memory);
    _rwGCNVertexBufferFill(vtxDesc, vbHeader, &vtxBufData, FALSE, NULL);
    DCFlushRange(vbHeader, size);
    GXInvalidateVtxCache();
    return resEntry;
}
