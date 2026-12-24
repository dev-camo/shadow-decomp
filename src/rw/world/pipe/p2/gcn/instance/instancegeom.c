/* RenderWare GameCube instancing of geometries: with each stream's distinct values indexed
 * separately (optimized), or with every stream indexed by vertex (fast). A debug build of another
 * GameCube game with this version of the library has the four small static functions, which this
 * compiler expanded, as functions of their own, with these names and parameters. */
#include "rw/rpworld.h"
#include <dolphin/gx.h>
#include <dolphin/os.h>
#include <string.h>

#define rwMEMHINT_INSTANCE (rwMEMHINTDUR_EVENT | rwID_WORLDPIPEMODULE)
#define rwMEMHINT_INSTANCETEMP (rwMEMHINTDUR_FUNCTION | rwID_WORLDPIPEMODULE)

/* The meshes after a mesh header. The instancing functions look a mesh up again for each member
 * they read, as the original loads the header's address again each time. */
#define MESHES(header) ((RpMesh *)((header) + 1))

/* The GX index type for a stream with count distinct values */
#define INDEXTYPE(count) ((count) >= 255 ? rwGCNAT_INDEX16 : rwGCNAT_INDEX8)

/* the vertex descriptor of the geometry that is being instanced */
static RpGameCubeVertexDescBuilder VtxDesc;

/* Builds the distinct values of a geometry's vertex streams and each mesh's indices into them.
 * Returns TRUE on success. */
static RwBool ReconditionVertexIndexData(RpGeometry *geometry,
                                         RpGameCubeBuiltStream **vertexDataRemapped,
                                         rwGCNIndexDataRemapped ***indexDataRemapped) {
    RpGameCubeStreamSource vtxData[16];
    RpGameCubeStreamRemap *vertexDataMaps;
    rwGCNIndexData *indexData;
    RpMorphTarget *morphTarget;
    RwInt32 numEntries;
    RwInt32 numMeshes;
    RwInt32 i;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);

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

    /* each mesh's indices, once per stream */
    numMeshes = geometry->mesh->numMeshes;
    indexData = RwMalloc(numEntries * (numMeshes * sizeof(rwGCNIndexData)), rwMEMHINT_INSTANCETEMP);
    if (indexData == NULL) {
        RwFree(*vertexDataRemapped);
        RwFree(vertexDataMaps);
        return FALSE;
    }
    memset(indexData, 0, numEntries * (numMeshes * sizeof(rwGCNIndexData)));
    for (i = 0; i < numMeshes; i++) {
        RpMesh *mesh = &MESHES(geometry->mesh)[i];
        RwInt32 j;

        for (j = 0; j < numEntries; j++) {
            indexData[i * numEntries + j].indices = mesh->indices;
        }
    }

    *indexDataRemapped =
        RwMalloc(numMeshes * sizeof(rwGCNIndexDataRemapped *), rwMEMHINT_INSTANCETEMP);
    if (*indexDataRemapped == NULL) {
        RwFree(indexData);
        RwFree(*vertexDataRemapped);
        RwFree(vertexDataMaps);
        return FALSE;
    }
    for (i = 0; i < numMeshes; i++) {
        RpMesh *mesh = &MESHES(geometry->mesh)[i];

        (*indexDataRemapped)[i] = IndexDataCreateRemapped(
            vertexDataMaps, &indexData[i * numEntries], numEntries, mesh->numIndices);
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

/* Describes a geometry's vertices to GX: positions, normals (or normals, binormals and tangents),
 * prelit colours and texture coordinates, each indexed into its distinct values */
static RpGameCubeVertexDescBuilder *
VtxDescInitOptimized(RpGeometry *geometry, RpGameCubeBuiltStream *vertexDataRemapped) {
    RwUInt32 numAttr;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    RwInt32 j;

    if (vtxFmt == NULL) {
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
    }

    _rwVertexDescriptorInit(&VtxDesc);
    _rwGCNVertexDescSetVAT(&VtxDesc, 0);
    _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_POS, rwGCNCC_POS_XYZ, vtxFmt->posType,
                                   vtxFmt->posFrac);
    numAttr = 0;
    _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_POS,
                                   INDEXTYPE(vertexDataRemapped[numAttr].count));
    numAttr++;

    if (geometry->flags & rpGEOMETRYNORMALS) {
        if (vtxFmt->normalNbt != 0) {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_NBT, rwGCNCC_NRM_NBT,
                                           vtxFmt->normalType, 0);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_NBT,
                                           INDEXTYPE(vertexDataRemapped[numAttr].count));
        } else {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_NRM, rwGCNCC_NRM_XYZ,
                                           vtxFmt->normalType, 0);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_NRM,
                                           INDEXTYPE(vertexDataRemapped[numAttr].count));
        }
        numAttr++;
    }
    if (geometry->flags & rpGEOMETRYPRELIT) {
        _rwGCNVertexDescSetElementAttr(
            &VtxDesc, rwGCNVA_CLR0,
            vtxFmt->colorType > rpRGBX8 ? rwGCNCC_CLR_RGBA : rwGCNCC_CLR_RGB, vtxFmt->colorType, 0);
        _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_CLR0,
                                       INDEXTYPE(vertexDataRemapped[numAttr].count));
        numAttr++;
    }
    if (geometry->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        for (j = 0; j < geometry->numTexCoordSets; j++) {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_TEX0 + j, rwGCNCC_TEX_ST,
                                           vtxFmt->texCoordType[j], vtxFmt->texCoordFrac[j]);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_TEX0 + j,
                                           INDEXTYPE(vertexDataRemapped[numAttr].count));
            numAttr++;
        }
    }

    _rwGCNVertexDescSetNumIndexedAttr(&VtxDesc, numAttr);
    return &VtxDesc;
}

/* Sets where the vertex buffer's elements come from: the remapped data of each stream. This
 * function and the three like it look the vertex format up without using it (calls at USA (GUPE8P)
 * 0x8046B7F8, 0x8046BC60, 0x8046C10C and 0x8046C3C4), and so does ReconditionVertexIndexData
 * (0x8046B140). */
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

/* Sets where a display list's indices come from: a mesh's remapped indices for each stream */
static inline void IndexDataSetupOptimized(RpGameCubeIndexSource *indexBufferData,
                                           rwGCNIndexDataRemapped *indexDataRemapped,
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

/* Instances a geometry with each stream's distinct values: the vertex buffer and a display list per
 * mesh (triangle strips when the geometry has them) */
RwResEntry *_rwDlGeometryInstanceOptimized(RpGeometry *geometry, void *owner,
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
    RwUInt32 numStrips;
    RwUInt32 numIndices;

    ReconditionVertexIndexData(geometry, &vertexDataRemapped, &indexDataRemapped);
    vtxDesc = VtxDescInitOptimized(geometry, vertexDataRemapped);
    VertexDataSetupOptimized(&vtxBufData, vertexDataRemapped, geometry);

    /* the vertex buffer's header, the display list records, then the display lists */
    vBufferHeaderSize = _rwGCNVertexBufferHeaderGetSize(vtxDesc);
    displayListSize = geometry->mesh->numMeshes * sizeof(RpGameCubeDisplayList);
    size = vBufferHeaderSize + displayListSize;
    /* room to align the display list data to 32 bytes */
    size += 31;
    if (geometry->flags & rpGEOMETRYTRISTRIP) {
        primTypeVAT = GX_TRIANGLESTRIP;
    } else {
        primTypeVAT = GX_TRIANGLES;
    }
    for (i = 0; i < geometry->mesh->numMeshes; i++) {
        if (geometry->flags & rpGEOMETRYTRISTRIP) {
            _rwGCNTriStripGetStats(indexDataRemapped[i][0].indices,
                                   MESHES(geometry->mesh)[i].numIndices, &numStrips, &numIndices,
                                   TRUE);
            size += _rwGCNDisplayListGetSize(vtxDesc, numStrips, numIndices);
        } else {
            numIndices = MESHES(geometry->mesh)[i].numIndices;
            size += _rwGCNDisplayListGetSize(vtxDesc, 1, numIndices);
        }
    }
    vBufferSize = _rwGCNVertexBufferGetSize(vtxDesc, &vtxBufData);
    size += vBufferSize;

    resEntry = RwMalloc(size + sizeof(RwResEntry), rwMEMHINT_INSTANCE);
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
    /* whether the prelit colours have alpha: from the vertex format, or without one from whether
     * any vertex is translucent */
    if (geometry->flags & rpGEOMETRYPRELIT) {
        RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);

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
        RwUInt32 displayListstride;
        RwUInt32 displayListSize;
        RpGameCubeIndexSource displayListData;

        if (geometry->flags & rpGEOMETRYTRISTRIP) {
            _rwGCNTriStripGetStats(indexDataRemapped[i][0].indices,
                                   MESHES(geometry->mesh)[i].numIndices, &numStrips, &numIndices,
                                   TRUE);
        } else {
            numIndices = MESHES(geometry->mesh)[i].numIndices;
            numStrips = 1;
        }
        displayListSize = _rwGCNDisplayListGetSize(vtxDesc, numStrips, numIndices);
        _rwGCNDisplayListInitialize(&displayLists[i], i, displayListSize, memory);

        IndexDataSetupOptimized(&displayListData, indexDataRemapped[i], geometry);
        displayListstride = _rwGCNDisplayListGetStride(vtxDesc);
        _rwGCNDisplayListFill(vtxDesc, &displayLists[i], &displayListData,
                              MESHES(geometry->mesh)[i].numIndices,
                              (geometry->flags & rpGEOMETRYTRISTRIP) ? TRUE : FALSE,
                              displayListstride, TRUE, primTypeVAT, NULL);
        memory = (RwUInt8 *)memory + displayListSize;
    }

    _rwGCNVertexBufferInitialize(vtxDesc, vbHeader, &vtxBufData, memory);
    _rwGCNVertexBufferFill(vtxDesc, vbHeader, &vtxBufData, FALSE, NULL);
    DCFlushRange(vbHeader, size);
    GXInvalidateVtxCache();

    for (i = 0; i < geometry->mesh->numMeshes; i++) {
        RwFree(indexDataRemapped[i]);
    }
    RwFree(indexDataRemapped);
    RwFree(vertexDataRemapped);
    return resEntry;
}

/* Describes a geometry's vertices to GX with every attribute indexed by vertex */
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
    _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_POS, rwGCNCC_POS_XYZ, vtxFmt->posType,
                                   vtxFmt->posFrac);
    numAttr = 0;
    _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_POS, INDEXTYPE(numVerts));
    numAttr++;

    if (geometry->flags & rpGEOMETRYNORMALS) {
        if (vtxFmt->normalNbt != 0) {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_NBT, rwGCNCC_NRM_NBT,
                                           vtxFmt->normalType, 0);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_NBT, INDEXTYPE(numVerts));
        } else {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_NRM, rwGCNCC_NRM_XYZ,
                                           vtxFmt->normalType, 0);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_NRM, INDEXTYPE(numVerts));
        }
        numAttr++;
    }
    if (geometry->flags & rpGEOMETRYPRELIT) {
        _rwGCNVertexDescSetElementAttr(
            &VtxDesc, rwGCNVA_CLR0,
            vtxFmt->colorType > rpRGBX8 ? rwGCNCC_CLR_RGBA : rwGCNCC_CLR_RGB, vtxFmt->colorType, 0);
        _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_CLR0, INDEXTYPE(numVerts));
        numAttr++;
    }
    if (geometry->flags & (rpGEOMETRYTEXTURED | rpGEOMETRYTEXTURED2)) {
        for (j = 0; j < geometry->numTexCoordSets; j++) {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_TEX0 + j, rwGCNCC_TEX_ST,
                                           vtxFmt->texCoordType[j], vtxFmt->texCoordFrac[j]);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_TEX0 + j, INDEXTYPE(numVerts));
            numAttr++;
        }
    }

    _rwGCNVertexDescSetNumIndexedAttr(&VtxDesc, numAttr);
    return &VtxDesc;
}

/* Sets where the vertex buffer's elements come from: the geometry's own arrays. The debug build has
 * numElements here too. Nothing reads it; that it is counted, as in VertexDataSetupOptimized, is
 * inferred. */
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

/* Sets where a display list's indices come from: the mesh's own indices for every stream */
static inline void IndexDataSetupFast(RpGameCubeIndexSource *indexBufferData,
                                      RxVertexIndex *indices, RpGeometry *geometry) {
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);
    RwInt32 i;

    if (vtxFmt == NULL) {
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
    }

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

/* Instances a geometry with every stream indexed by vertex: the vertex buffer and a display list
 * per mesh (triangle strips when the geometry has them). A geometry instanced for the platform owns
 * a separate allocation. */
RwResEntry *_rwDlGeometryInstanceFast(RpGeometry *geometry, void *owner,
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
    RwUInt32 numIndices;

    vtxDesc = VtxDescInitFast(geometry);
    VertexDataFastSetup(&vtxBufData, geometry);

    /* the vertex buffer's header, the display list records, then the display lists */
    vBufferHeaderSize = _rwGCNVertexBufferHeaderGetSize(vtxDesc);
    displayListSize = geometry->mesh->numMeshes * sizeof(RpGameCubeDisplayList);
    size = vBufferHeaderSize + displayListSize;
    /* room to align the display list data to 32 bytes */
    size += 31;
    if (geometry->flags & rpGEOMETRYTRISTRIP) {
        primTypeVAT = GX_TRIANGLESTRIP;
    } else {
        primTypeVAT = GX_TRIANGLES;
    }
    for (i = 0; i < geometry->mesh->numMeshes; i++) {
        numIndices = MESHES(geometry->mesh)[i].numIndices;
        size += _rwGCNDisplayListGetSize(vtxDesc, 1, numIndices);
    }
    vBufferSize = _rwGCNVertexBufferGetSize(vtxDesc, &vtxBufData);
    size += vBufferSize;

    if (geometry->flags & rpGEOMETRYNATIVEINSTANCE) {
        resEntry = RwMalloc(size + sizeof(RwResEntry), rwMEMHINT_INSTANCE);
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
    /* whether the prelit colours have alpha: from the vertex format, or without one from whether
     * any vertex is translucent */
    if (geometry->flags & rpGEOMETRYPRELIT) {
        RpGameCubeVertexFormat *vtxFmt = GAMECUBEVERTEXFORMAT(geometry);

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

        numIndices = MESHES(geometry->mesh)[i].numIndices;
        displayListSize = _rwGCNDisplayListGetSize(vtxDesc, 1, numIndices);
        _rwGCNDisplayListInitialize(&displayLists[i], i, displayListSize, memory);

        IndexDataSetupFast(&displayListData, MESHES(geometry->mesh)[i].indices, geometry);
        _rwGCNDisplayListFill(vtxDesc, &displayLists[i], &displayListData,
                              MESHES(geometry->mesh)[i].numIndices, FALSE,
                              _rwGCNDisplayListGetStride(vtxDesc), TRUE, primTypeVAT, NULL);
        memory = (RwUInt8 *)memory + displayListSize;
    }

    _rwGCNVertexBufferInitialize(vtxDesc, vbHeader, &vtxBufData, memory);
    _rwGCNVertexBufferFill(vtxDesc, vbHeader, &vtxBufData, FALSE, NULL);
    DCFlushRange(vbHeader, size);
    GXInvalidateVtxCache();
    return resEntry;
}
