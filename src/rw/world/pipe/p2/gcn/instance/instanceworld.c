/* RenderWare GameCube instancing of world sectors, the counterpart of
 * rw/world/pipe/p2/gcn/instance/instancegeom.c: with each stream's distinct values indexed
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

/* the vertex descriptor of the world sector that is being instanced */
static RpGameCubeVertexDescBuilder VtxDesc;

/* Builds the distinct values of a world sector's vertex streams and each mesh's indices into
 * them. The sector's normals are compared as words, so their padding is cleared first. Returns
 * TRUE on success. */
static RwBool ReconditionVertexIndexData(RpWorld *world, RpWorldSector *sector,
                                         RpGameCubeBuiltStream **vertexDataRemapped,
                                         rwGCNIndexDataRemapped ***indexDataRemapped) {
    RpGameCubeStreamSource vtxData[16];
    RpGameCubeStreamRemap *vertexDataMaps;
    rwGCNIndexData *indexData;
    RwInt32 numEntries;
    RwInt32 numMeshes;
    RwInt32 i;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEWORLDVERTEXFORMAT(world);

    if (vtxFmt == NULL) {
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
    }

    numEntries = 0;
    vtxData[numEntries].data = sector->vertices;
    vtxData[numEntries].type = rwDATATYPE_V3D;
    vtxData[numEntries].dependencies[0] = -1;
    numEntries++;
    if (world->flags & rpWORLDNORMALS) {
        RwInt32 i;

        for (i = 0; i < sector->numVertices; i++) {
            sector->normals[i].pad = 0;
        }
        vtxData[numEntries].data = sector->normals;
        vtxData[numEntries].type = rwDATATYPE_INT32;
        vtxData[numEntries].dependencies[0] = -1;
        numEntries++;
    }
    if (world->flags & rpWORLDPRELIT) {
        vtxData[numEntries].data = sector->preLitLum;
        vtxData[numEntries].type = rwDATATYPE_INT32;
        vtxData[numEntries].dependencies[0] = -1;
        numEntries++;
    }
    if (world->flags & (rpWORLDTEXTURED | rpWORLDTEXTURED2)) {
        for (i = 0; i < world->numTexCoordSets; i++) {
            vtxData[numEntries].data = sector->texCoords[i];
            vtxData[numEntries].type = rwDATATYPE_V2D;
            vtxData[numEntries].dependencies[0] = -1;
            numEntries++;
        }
    }

    vertexDataMaps = VertexDataCreateMaps(vtxData, numEntries, sector->numVertices);
    if (vertexDataMaps == NULL) {
        return FALSE;
    }
    *vertexDataRemapped =
        VertexDataCreateRemapped(vertexDataMaps, vtxData, numEntries, sector->numVertices);
    if (*vertexDataRemapped == NULL) {
        RwFree(vertexDataMaps);
        return FALSE;
    }

    numMeshes = sector->mesh->numMeshes;
    indexData = RwMalloc(numEntries * (numMeshes * sizeof(rwGCNIndexData)), rwMEMHINT_INSTANCETEMP);
    if (indexData == NULL) {
        RwFree(*vertexDataRemapped);
        RwFree(vertexDataMaps);
        return FALSE;
    }
    memset(indexData, 0, numEntries * (numMeshes * sizeof(rwGCNIndexData)));
    for (i = 0; i < numMeshes; i++) {
        RpMesh *mesh = &MESHES(sector->mesh)[i];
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
        RpMesh *mesh = &MESHES(sector->mesh)[i];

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

/* Describes a world sector's vertices to GX, each attribute indexed into its distinct values */
static RpGameCubeVertexDescBuilder *
VtxDescInitOptimized(RpWorld *world, RpGameCubeBuiltStream *vertexDataRemapped) {
    RwUInt32 numAttr;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEWORLDVERTEXFORMAT(world);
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

    if (world->flags & rpWORLDNORMALS) {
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
    if (world->flags & rpWORLDPRELIT) {
        _rwGCNVertexDescSetElementAttr(
            &VtxDesc, rwGCNVA_CLR0,
            vtxFmt->colorType > rpRGBX8 ? rwGCNCC_CLR_RGBA : rwGCNCC_CLR_RGB, vtxFmt->colorType, 0);
        _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_CLR0,
                                       INDEXTYPE(vertexDataRemapped[numAttr].count));
        numAttr++;
    }
    if (world->flags & (rpWORLDTEXTURED | rpWORLDTEXTURED2)) {
        for (j = 0; j < world->numTexCoordSets; j++) {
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
 * 0x8046CBEC, 0x8046D058, 0x8046D504 and 0x8046D7C0), and so does ReconditionVertexIndexData
 * (0x8046C504). */
static inline void VertexDataSetupOptimized(RpGameCubeVertexSource *vtxBufferData,
                                            RpGameCubeBuiltStream *vtxDataRemapped,
                                            RpWorld *world) {
    RwUInt32 numElements;
    RwUInt32 flags = world->flags;
    RwUInt8 numTexCoords = world->numTexCoordSets;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEWORLDVERTEXFORMAT(world);
    RwUInt32 i;

    if (vtxFmt == NULL) {
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
    }

    numElements = 0;
    vtxBufferData->numElements[GX_VA_POS] = vtxDataRemapped[numElements].count;
    vtxBufferData->data[GX_VA_POS] = vtxDataRemapped[numElements].data;
    numElements++;
    if (flags & rpWORLDNORMALS) {
        vtxBufferData->numElements[GX_VA_NRM] = vtxDataRemapped[numElements].count;
        vtxBufferData->data[GX_VA_NRM] = vtxDataRemapped[numElements].data;
        numElements++;
    }
    if (flags & rpWORLDPRELIT) {
        vtxBufferData->numElements[GX_VA_CLR0] = vtxDataRemapped[numElements].count;
        vtxBufferData->data[GX_VA_CLR0] = vtxDataRemapped[numElements].data;
        numElements++;
    }
    if (flags & (rpWORLDTEXTURED | rpWORLDTEXTURED2)) {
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
                                           RpWorld *world) {
    RwUInt32 numElements;
    RwUInt32 flags = world->flags;
    RwUInt8 numTexCoords = world->numTexCoordSets;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEWORLDVERTEXFORMAT(world);
    RwUInt32 i;

    if (vtxFmt == NULL) {
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
    }

    numElements = 0;
    indexBufferData->indices[GX_VA_POS] = indexDataRemapped[numElements].indices;
    numElements++;
    if (flags & rpWORLDNORMALS) {
        indexBufferData->indices[GX_VA_NRM] = indexDataRemapped[numElements].indices;
        numElements++;
    }
    if (flags & rpWORLDPRELIT) {
        indexBufferData->indices[GX_VA_CLR0] = indexDataRemapped[numElements].indices;
        numElements++;
    }
    if (flags & (rpWORLDTEXTURED | rpWORLDTEXTURED2)) {
        for (i = 0; i < numTexCoords; i++) {
            indexBufferData->indices[GX_VA_TEX0 + i] = indexDataRemapped[numElements].indices;
            numElements++;
        }
    }
}

/* Instances a world sector with each stream's distinct values, and with its positions relative to
 * its box's corner */
RwResEntry *_rwDlWorldSectorInstanceOptimized(RpWorld *world, RpWorldSector *sector, void *owner,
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

    ReconditionVertexIndexData(world, sector, &vertexDataRemapped, &indexDataRemapped);
    vtxDesc = VtxDescInitOptimized(world, vertexDataRemapped);
    VertexDataSetupOptimized(&vtxBufData, vertexDataRemapped, world);

    /* the vertex buffer's header, the display list records, then the display lists */
    vBufferHeaderSize = _rwGCNVertexBufferHeaderGetSize(vtxDesc);
    displayListSize = sector->mesh->numMeshes * sizeof(RpGameCubeDisplayList);
    size = vBufferHeaderSize + displayListSize;
    /* room to align the display list data to 32 bytes */
    size += 31;
    if (world->flags & rpWORLDTRISTRIP) {
        primTypeVAT = GX_TRIANGLESTRIP;
    } else {
        primTypeVAT = GX_TRIANGLES;
    }
    for (i = 0; i < sector->mesh->numMeshes; i++) {
        if (world->flags & rpWORLDTRISTRIP) {
            RwUInt32 numStrips;
            RwUInt32 numIndices;

            _rwGCNTriStripGetStats(indexDataRemapped[i][0].indices,
                                   MESHES(sector->mesh)[i].numIndices, &numStrips, &numIndices,
                                   TRUE);
            size += _rwGCNDisplayListGetSize(vtxDesc, numStrips, numIndices);
        } else {
            RwUInt32 numIndices = MESHES(sector->mesh)[i].numIndices;

            size += _rwGCNDisplayListGetSize(vtxDesc, 1, numIndices);
        }
    }
    vBufferSize = _rwGCNVertexBufferGetSize(vtxDesc, &vtxBufData);
    size += vBufferSize;

    resEntry = RwMalloc(size + sizeof(RwResEntry), rwMEMHINT_INSTANCE);
    resEntry->link.next = NULL;
    resEntry->link.prev = NULL;
    resEntry->owner = sector;
    resEntry->size = size;
    resEntry->ownerRef = &sector->repEntry;
    resEntry->destroyNotify = _rxGCResEntryWaitDone;
    sector->repEntry = resEntry;

    memory = resEntry + 1;
    memset(memory, 0, size);
    vbHeader = memory;
    vbHeader->syncToken = _RwDlTokenLastSeen;
    vbHeader->serialNum = sector->mesh->serialNum;
    vbHeader->flags = 0;
    /* whether the prelit colours have alpha: from the vertex format, or without one from whether
     * any vertex is translucent */
    if (world->flags & rpWORLDPRELIT) {
        RpGameCubeVertexFormat *vtxFmt = GAMECUBEWORLDVERTEXFORMAT(world);

        if (vtxFmt == NULL) {
            RwInt32 i;

            vbHeader->flags &= ~rpGAMECUBEINSTANCEPRELITALPHA;
            for (i = 0; i < sector->numVertices; i++) {
                if (sector->preLitLum[i].alpha < 255) {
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
    for (i = 0; i < sector->mesh->numMeshes; i++) {
        RwUInt32 numStrips;
        RwUInt32 numIndices;
        RwUInt32 displayListstride;
        RwUInt32 displayListSize;
        RpGameCubeIndexSource displayListData;

        if (world->flags & rpWORLDTRISTRIP) {
            _rwGCNTriStripGetStats(indexDataRemapped[i][0].indices,
                                   MESHES(sector->mesh)[i].numIndices, &numStrips, &numIndices,
                                   TRUE);
        } else {
            numIndices = MESHES(sector->mesh)[i].numIndices;
            numStrips = 1;
        }
        displayListSize = _rwGCNDisplayListGetSize(vtxDesc, numStrips, numIndices);
        _rwGCNDisplayListInitialize(&displayLists[i], i, displayListSize, memory);

        IndexDataSetupOptimized(&displayListData, indexDataRemapped[i], world);
        displayListstride = _rwGCNDisplayListGetStride(vtxDesc);
        _rwGCNDisplayListFill(vtxDesc, &displayLists[i], &displayListData,
                              MESHES(sector->mesh)[i].numIndices,
                              (world->flags & rpWORLDTRISTRIP) ? TRUE : FALSE, displayListstride,
                              TRUE, primTypeVAT, &sector->tightBoundingBox.inf);
        memory = (RwUInt8 *)memory + displayListSize;
    }

    _rwGCNVertexBufferInitialize(vtxDesc, vbHeader, &vtxBufData, memory);
    _rwGCNVertexBufferFill(vtxDesc, vbHeader, &vtxBufData, TRUE, &sector->tightBoundingBox.inf);
    DCFlushRange(vbHeader, size);
    GXInvalidateVtxCache();

    for (i = 0; i < sector->mesh->numMeshes; i++) {
        RwFree(indexDataRemapped[i]);
    }
    RwFree(indexDataRemapped);
    RwFree(vertexDataRemapped);
    return resEntry;
}

/* Describes a world sector's vertices to GX with every attribute indexed by vertex */
static RpGameCubeVertexDescBuilder *VtxDescInitFast(RpWorld *world, RpWorldSector *sector) {
    RwUInt32 numAttr;
    RwUInt32 numVerts = sector->numVertices;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEWORLDVERTEXFORMAT(world);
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

    if (world->flags & rpWORLDNORMALS) {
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
    if (world->flags & rpWORLDPRELIT) {
        _rwGCNVertexDescSetElementAttr(
            &VtxDesc, rwGCNVA_CLR0,
            vtxFmt->colorType > rpRGBX8 ? rwGCNCC_CLR_RGBA : rwGCNCC_CLR_RGB, vtxFmt->colorType, 0);
        _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_CLR0, INDEXTYPE(numVerts));
        numAttr++;
    }
    if (world->flags & (rpWORLDTEXTURED | rpWORLDTEXTURED2)) {
        for (j = 0; j < world->numTexCoordSets; j++) {
            _rwGCNVertexDescSetElementAttr(&VtxDesc, rwGCNVA_TEX0 + j, rwGCNCC_TEX_ST,
                                           vtxFmt->texCoordType[j], vtxFmt->texCoordFrac[j]);
            _rwGCNVertexDescSetElementDesc(&VtxDesc, rwGCNVA_TEX0 + j, INDEXTYPE(numVerts));
            numAttr++;
        }
    }

    _rwGCNVertexDescSetNumIndexedAttr(&VtxDesc, numAttr);
    return &VtxDesc;
}

/* Sets where the vertex buffer's elements come from: the sector's own arrays. The debug build has
 * numElements here too. Nothing reads it; that it is counted, as in VertexDataSetupOptimized, is
 * inferred. */
static inline void VertexDataFastSetup(RpGameCubeVertexSource *vtxBufferData, RpWorld *world,
                                       RpWorldSector *sector) {
    RwUInt32 numElements;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEWORLDVERTEXFORMAT(world);
    RwInt32 i;

    if (vtxFmt == NULL) {
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
    }

    numElements = 0;
    vtxBufferData->numElements[GX_VA_POS] = sector->numVertices;
    vtxBufferData->data[GX_VA_POS] = sector->vertices;
    numElements++;
    if (world->flags & rpWORLDNORMALS) {
        vtxBufferData->numElements[GX_VA_NRM] = sector->numVertices;
        vtxBufferData->data[GX_VA_NRM] = sector->normals;
        numElements++;
    }
    if (world->flags & rpWORLDPRELIT) {
        vtxBufferData->numElements[GX_VA_CLR0] = sector->numVertices;
        vtxBufferData->data[GX_VA_CLR0] = sector->preLitLum;
        numElements++;
    }
    if (world->flags & (rpWORLDTEXTURED | rpWORLDTEXTURED2)) {
        for (i = 0; i < world->numTexCoordSets; i++) {
            vtxBufferData->numElements[GX_VA_TEX0 + i] = sector->numVertices;
            vtxBufferData->data[GX_VA_TEX0 + i] = sector->texCoords[i];
            numElements++;
        }
    }
}

/* Sets where a display list's indices come from: the mesh's own indices for every stream */
static inline void IndexDataSetupFast(RpGameCubeIndexSource *indexBufferData,
                                      RxVertexIndex *indices, RpWorld *world) {
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEWORLDVERTEXFORMAT(world);
    RwInt32 i;

    if (vtxFmt == NULL) {
        vtxFmt = _rpGameCubeVtxFmtGetDefault();
    }

    indexBufferData->indices[GX_VA_POS] = indices;
    if (world->flags & rpWORLDNORMALS) {
        indexBufferData->indices[GX_VA_NRM] = indices;
    }
    if (world->flags & rpWORLDPRELIT) {
        indexBufferData->indices[GX_VA_CLR0] = indices;
    }
    if (world->flags & (rpWORLDTEXTURED | rpWORLDTEXTURED2)) {
        for (i = 0; i < world->numTexCoordSets; i++) {
            indexBufferData->indices[GX_VA_TEX0 + i] = indices;
        }
    }
}

/* Instances a world sector with every stream indexed by vertex, and with its positions relative to
 * its box's corner. A world instanced for the platform gives the sector a separate allocation. */
RwResEntry *_rwDlWorldSectorInstanceFast(RpWorld *world, RpWorldSector *sector, void *owner,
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

    vtxDesc = VtxDescInitFast(world, sector);
    VertexDataFastSetup(&vtxBufData, world, sector);

    /* the vertex buffer's header, the display list records, then the display lists */
    vBufferHeaderSize = _rwGCNVertexBufferHeaderGetSize(vtxDesc);
    displayListSize = sector->mesh->numMeshes * sizeof(RpGameCubeDisplayList);
    size = vBufferHeaderSize + displayListSize;
    /* room to align the display list data to 32 bytes */
    size += 31;
    if (world->flags & rpWORLDTRISTRIP) {
        primTypeVAT = GX_TRIANGLESTRIP;
    } else {
        primTypeVAT = GX_TRIANGLES;
    }
    for (i = 0; i < sector->mesh->numMeshes; i++) {
        numIndices = MESHES(sector->mesh)[i].numIndices;
        size += _rwGCNDisplayListGetSize(vtxDesc, 1, numIndices);
    }
    vBufferSize = _rwGCNVertexBufferGetSize(vtxDesc, &vtxBufData);
    size += vBufferSize;

    if (world->flags & rpWORLDNATIVEINSTANCE) {
        resEntry = RwMalloc(size + sizeof(RwResEntry), rwMEMHINT_INSTANCE);
        resEntry->link.next = NULL;
        resEntry->link.prev = NULL;
        resEntry->owner = sector;
        resEntry->size = size;
        resEntry->ownerRef = &sector->repEntry;
        resEntry->destroyNotify = _rxGCResEntryWaitDone;
        sector->repEntry = resEntry;
    } else {
        resEntry = RwResourcesAllocateResEntry(owner, resEntryOwner, size, _rxGCResEntryWaitDone);
    }

    memory = resEntry + 1;
    memset(memory, 0, size);
    vbHeader = memory;
    vbHeader->syncToken = _RwDlTokenLastSeen;
    vbHeader->serialNum = sector->mesh->serialNum;
    vbHeader->flags = 0;
    /* whether the prelit colours have alpha: from the vertex format, or without one from whether
     * any vertex is translucent */
    if (world->flags & rpWORLDPRELIT) {
        RpGameCubeVertexFormat *vtxFmt = GAMECUBEWORLDVERTEXFORMAT(world);

        if (vtxFmt == NULL) {
            RwInt32 i;

            vbHeader->flags &= ~rpGAMECUBEINSTANCEPRELITALPHA;
            for (i = 0; i < sector->numVertices; i++) {
                if (sector->preLitLum[i].alpha < 255) {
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
    for (i = 0; i < sector->mesh->numMeshes; i++) {
        RwUInt32 displayListSize;
        RpGameCubeIndexSource displayListData;

        numIndices = MESHES(sector->mesh)[i].numIndices;
        displayListSize = _rwGCNDisplayListGetSize(vtxDesc, 1, numIndices);
        _rwGCNDisplayListInitialize(&displayLists[i], i, displayListSize, memory);

        IndexDataSetupFast(&displayListData, MESHES(sector->mesh)[i].indices, world);
        _rwGCNDisplayListFill(
            vtxDesc, &displayLists[i], &displayListData, MESHES(sector->mesh)[i].numIndices, FALSE,
            _rwGCNDisplayListGetStride(vtxDesc), TRUE, primTypeVAT, &sector->tightBoundingBox.inf);
        memory = (RwUInt8 *)memory + displayListSize;
    }

    _rwGCNVertexBufferInitialize(vtxDesc, vbHeader, &vtxBufData, memory);
    _rwGCNVertexBufferFill(vtxDesc, vbHeader, &vtxBufData, TRUE, &sector->tightBoundingBox.inf);
    DCFlushRange(vbHeader, size);
    GXInvalidateVtxCache();
    return resEntry;
}
