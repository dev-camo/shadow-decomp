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
#define INDEXTYPE(count) ((count) >= 255 ? GX_INDEX16 : GX_INDEX8)

/* the vertex descriptor of the world sector that is being instanced */
static RpGameCubeVertexDescBuilder lbl_805E18C0;

/* Builds the distinct values of a world sector's vertex streams and each mesh's indices into
 * them. The sector's normals are compared as words, so their padding is cleared first. Returns
 * TRUE on success. */
static RwBool fn_8046C4D0(RpWorld *world, RpWorldSector *sector,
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
        vtxFmt = fn_80462E1C();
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

    vertexDataMaps = fn_80466194(vtxData, numEntries, sector->numVertices);
    if (vertexDataMaps == NULL) {
        return FALSE;
    }
    *vertexDataRemapped = fn_80465ED4(vertexDataMaps, vtxData, numEntries, sector->numVertices);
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

        (*indexDataRemapped)[i] =
            fn_80465CDC(vertexDataMaps, &indexData[i * numEntries], numEntries, mesh->numIndices);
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
static RpGameCubeVertexDescBuilder *fn_8046C94C(RpWorld *world,
                                                RpGameCubeBuiltStream *vertexDataRemapped) {
    RwUInt32 numAttr;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEWORLDVERTEXFORMAT(world);
    RwInt32 j;

    if (vtxFmt == NULL) {
        vtxFmt = fn_80462E1C();
    }

    fn_8046FC1C(&lbl_805E18C0);
    fn_8046FC48(&lbl_805E18C0, 0);
    fn_8046FC50(&lbl_805E18C0, GX_VA_POS, GX_POS_XYZ, vtxFmt->posType, vtxFmt->posFrac);
    numAttr = 0;
    fn_8046FF34(&lbl_805E18C0, GX_VA_POS, INDEXTYPE(vertexDataRemapped[numAttr].count));
    numAttr++;

    if (world->flags & rpWORLDNORMALS) {
        if (vtxFmt->normalNbt != 0) {
            fn_8046FC50(&lbl_805E18C0, GX_VA_NBT, GX_NRM_NBT, vtxFmt->normalType, 0);
            fn_8046FF34(&lbl_805E18C0, GX_VA_NBT, INDEXTYPE(vertexDataRemapped[numAttr].count));
        } else {
            fn_8046FC50(&lbl_805E18C0, GX_VA_NRM, GX_NRM_XYZ, vtxFmt->normalType, 0);
            fn_8046FF34(&lbl_805E18C0, GX_VA_NRM, INDEXTYPE(vertexDataRemapped[numAttr].count));
        }
        numAttr++;
    }
    if (world->flags & rpWORLDPRELIT) {
        fn_8046FC50(&lbl_805E18C0, GX_VA_CLR0,
                    vtxFmt->colorType > GX_RGBX8 ? GX_CLR_RGBA : GX_CLR_RGB, vtxFmt->colorType, 0);
        fn_8046FF34(&lbl_805E18C0, GX_VA_CLR0, INDEXTYPE(vertexDataRemapped[numAttr].count));
        numAttr++;
    }
    if (world->flags & (rpWORLDTEXTURED | rpWORLDTEXTURED2)) {
        for (j = 0; j < world->numTexCoordSets; j++) {
            fn_8046FC50(&lbl_805E18C0, GX_VA_TEX0 + j, GX_TEX_ST, vtxFmt->texCoordType[j],
                        vtxFmt->texCoordFrac[j]);
            fn_8046FF34(&lbl_805E18C0, GX_VA_TEX0 + j,
                        INDEXTYPE(vertexDataRemapped[numAttr].count));
            numAttr++;
        }
    }

    fn_8047046C(&lbl_805E18C0, numAttr);
    return &lbl_805E18C0;
}

/* Sets where the vertex buffer's elements come from: the remapped data of each stream. This
 * function and the three like it look the vertex format up without using it (calls at USA (GUPE8P)
 * 0x8046CBEC, 0x8046D058, 0x8046D504 and 0x8046D7C0), and so does fn_8046C4D0 (0x8046C504). */
static inline void VertexDataSetupOptimized(RpGameCubeVertexSource *vtxBufferData,
                                            RpGameCubeBuiltStream *vtxDataRemapped,
                                            RpWorld *world) {
    RwUInt32 numElements;
    RwUInt32 flags = world->flags;
    RwUInt8 numTexCoords = world->numTexCoordSets;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEWORLDVERTEXFORMAT(world);
    RwUInt32 i;

    if (vtxFmt == NULL) {
        vtxFmt = fn_80462E1C();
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
        vtxFmt = fn_80462E1C();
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
RwResEntry *fn_8046CB94(RpWorld *world, RpWorldSector *sector, void *owner,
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

    fn_8046C4D0(world, sector, &vertexDataRemapped, &indexDataRemapped);
    vtxDesc = fn_8046C94C(world, vertexDataRemapped);
    VertexDataSetupOptimized(&vtxBufData, vertexDataRemapped, world);

    /* the vertex buffer's header, the display list records, then the display lists */
    vBufferHeaderSize = fn_8046EE8C(vtxDesc);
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

            fn_8046D8C8(indexDataRemapped[i][0].indices, MESHES(sector->mesh)[i].numIndices,
                        &numStrips, &numIndices, TRUE);
            size += fn_8046B094(vtxDesc, numStrips, numIndices);
        } else {
            RwUInt32 numIndices = MESHES(sector->mesh)[i].numIndices;

            size += fn_8046B094(vtxDesc, 1, numIndices);
        }
    }
    vBufferSize = fn_8046EEA0(vtxDesc, &vtxBufData);
    size += vBufferSize;

    resEntry = RwMalloc(size + sizeof(RwResEntry), rwMEMHINT_INSTANCE);
    resEntry->link.next = NULL;
    resEntry->link.prev = NULL;
    resEntry->owner = sector;
    resEntry->size = size;
    resEntry->ownerRef = &sector->repEntry;
    resEntry->destroyNotify = fn_8046288C;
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
    for (i = 0; i < sector->mesh->numMeshes; i++) {
        RwUInt32 numStrips;
        RwUInt32 numIndices;
        RwUInt32 displayListstride;
        RwUInt32 displayListSize;
        RpGameCubeIndexSource displayListData;

        if (world->flags & rpWORLDTRISTRIP) {
            fn_8046D8C8(indexDataRemapped[i][0].indices, MESHES(sector->mesh)[i].numIndices,
                        &numStrips, &numIndices, TRUE);
        } else {
            numIndices = MESHES(sector->mesh)[i].numIndices;
            numStrips = 1;
        }
        displayListSize = fn_8046B094(vtxDesc, numStrips, numIndices);
        fn_8046B0E0(&displayLists[i], i, displayListSize, memory);

        IndexDataSetupOptimized(&displayListData, indexDataRemapped[i], world);
        displayListstride = fn_8046ACBC(vtxDesc);
        fn_8046E594(vtxDesc, &displayLists[i], &displayListData, MESHES(sector->mesh)[i].numIndices,
                    (world->flags & rpWORLDTRISTRIP) ? TRUE : FALSE, displayListstride, TRUE,
                    primTypeVAT, &sector->tightBoundingBox.inf);
        memory = (RwUInt8 *)memory + displayListSize;
    }

    fn_8046F208(vtxDesc, vbHeader, &vtxBufData, memory);
    fn_8046F6CC(vtxDesc, vbHeader, &vtxBufData, TRUE, &sector->tightBoundingBox.inf);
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
static RpGameCubeVertexDescBuilder *fn_8046D2B8(RpWorld *world, RpWorldSector *sector) {
    RwUInt32 numAttr;
    RwUInt32 numVerts = sector->numVertices;
    RpGameCubeVertexFormat *vtxFmt = GAMECUBEWORLDVERTEXFORMAT(world);
    RwInt32 j;

    if (vtxFmt == NULL) {
        vtxFmt = fn_80462E1C();
    }

    fn_8046FC1C(&lbl_805E18C0);
    fn_8046FC48(&lbl_805E18C0, 0);
    fn_8046FC50(&lbl_805E18C0, GX_VA_POS, GX_POS_XYZ, vtxFmt->posType, vtxFmt->posFrac);
    numAttr = 0;
    fn_8046FF34(&lbl_805E18C0, GX_VA_POS, INDEXTYPE(numVerts));
    numAttr++;

    if (world->flags & rpWORLDNORMALS) {
        if (vtxFmt->normalNbt != 0) {
            fn_8046FC50(&lbl_805E18C0, GX_VA_NBT, GX_NRM_NBT, vtxFmt->normalType, 0);
            fn_8046FF34(&lbl_805E18C0, GX_VA_NBT, INDEXTYPE(numVerts));
        } else {
            fn_8046FC50(&lbl_805E18C0, GX_VA_NRM, GX_NRM_XYZ, vtxFmt->normalType, 0);
            fn_8046FF34(&lbl_805E18C0, GX_VA_NRM, INDEXTYPE(numVerts));
        }
        numAttr++;
    }
    if (world->flags & rpWORLDPRELIT) {
        fn_8046FC50(&lbl_805E18C0, GX_VA_CLR0,
                    vtxFmt->colorType > GX_RGBX8 ? GX_CLR_RGBA : GX_CLR_RGB, vtxFmt->colorType, 0);
        fn_8046FF34(&lbl_805E18C0, GX_VA_CLR0, INDEXTYPE(numVerts));
        numAttr++;
    }
    if (world->flags & (rpWORLDTEXTURED | rpWORLDTEXTURED2)) {
        for (j = 0; j < world->numTexCoordSets; j++) {
            fn_8046FC50(&lbl_805E18C0, GX_VA_TEX0 + j, GX_TEX_ST, vtxFmt->texCoordType[j],
                        vtxFmt->texCoordFrac[j]);
            fn_8046FF34(&lbl_805E18C0, GX_VA_TEX0 + j, INDEXTYPE(numVerts));
            numAttr++;
        }
    }

    fn_8047046C(&lbl_805E18C0, numAttr);
    return &lbl_805E18C0;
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
        vtxFmt = fn_80462E1C();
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
        vtxFmt = fn_80462E1C();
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
RwResEntry *fn_8046D4C8(RpWorld *world, RpWorldSector *sector, void *owner,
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

    vtxDesc = fn_8046D2B8(world, sector);
    VertexDataFastSetup(&vtxBufData, world, sector);

    /* the vertex buffer's header, the display list records, then the display lists */
    vBufferHeaderSize = fn_8046EE8C(vtxDesc);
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
        size += fn_8046B094(vtxDesc, 1, numIndices);
    }
    vBufferSize = fn_8046EEA0(vtxDesc, &vtxBufData);
    size += vBufferSize;

    if (world->flags & rpWORLDNATIVEINSTANCE) {
        resEntry = RwMalloc(size + sizeof(RwResEntry), rwMEMHINT_INSTANCE);
        resEntry->link.next = NULL;
        resEntry->link.prev = NULL;
        resEntry->owner = sector;
        resEntry->size = size;
        resEntry->ownerRef = &sector->repEntry;
        resEntry->destroyNotify = fn_8046288C;
        sector->repEntry = resEntry;
    } else {
        resEntry = RwResourcesAllocateResEntry(owner, resEntryOwner, size, fn_8046288C);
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
    for (i = 0; i < sector->mesh->numMeshes; i++) {
        RwUInt32 displayListSize;
        RpGameCubeIndexSource displayListData;

        numIndices = MESHES(sector->mesh)[i].numIndices;
        displayListSize = fn_8046B094(vtxDesc, 1, numIndices);
        fn_8046B0E0(&displayLists[i], i, displayListSize, memory);

        IndexDataSetupFast(&displayListData, MESHES(sector->mesh)[i].indices, world);
        fn_8046E594(vtxDesc, &displayLists[i], &displayListData, MESHES(sector->mesh)[i].numIndices,
                    FALSE, fn_8046ACBC(vtxDesc), TRUE, primTypeVAT, &sector->tightBoundingBox.inf);
        memory = (RwUInt8 *)memory + displayListSize;
    }

    fn_8046F208(vtxDesc, vbHeader, &vtxBufData, memory);
    fn_8046F6CC(vtxDesc, vbHeader, &vtxBufData, TRUE, &sector->tightBoundingBox.inf);
    DCFlushRange(vbHeader, size);
    GXInvalidateVtxCache();
    return resEntry;
}
