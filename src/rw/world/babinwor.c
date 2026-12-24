/* RenderWare worlds: the world and world sector "rights" stream extensions (the plugin that owns
 * their pipelines), and reading a world from a stream: the world, its material list and its tree of
 * plane and world sectors, all in one allocation. */
#include "rw/rpworld.h"
#include <string.h>
#include "layout_check.h"

/* the first stream version with the vertex indices before the material index in triangles */
#define rwSTREAMTRIANGLEVERSION 0x36002

/* A triangle as older streams store it, read in place of a current one (8 bytes) */
typedef union OldTriangle {
    RpTriangle read;
    struct {
        /* 0x0 */ RwUInt16 matIndex;
        /* 0x2 */ RwUInt16 vertIndex[3];
    } old;
} OldTriangle;
CHECK_SIZEOF(OldTriangle, 0x8);

/* The stream header of a world (0x40 bytes) */
typedef struct RpWorldChunkInfo {
    /* 0x00 */ RwBool rootIsWorldSector;
    /* 0x04 */ RwV3d invWorldOrigin;
    /* 0x10 */ RwInt32 numTriangles;
    /* 0x14 */ RwInt32 numVertices;
    /* 0x18 */ RwInt32 numPlaneSectors;
    /* 0x1C */ RwInt32 numWorldSectors;
    /* 0x20 */ RwInt32 colSectorSize; /* only in old streams */
    /* 0x24 */ RwInt32 format;        /* the world's flags */
    /* 0x28 */ RwBBox boundingBox;
} RpWorldChunkInfo;
CHECK_SIZEOF(RpWorldChunkInfo, 0x40);

/* The stream header of a plane sector (0x18 bytes) */
typedef struct RpPlaneSectorChunkInfo {
    /* 0x00 */ RwInt32 type;
    /* 0x04 */ RwReal value;
    /* 0x08 */ RwBool leftIsWorldSector;
    /* 0x0C */ RwBool rightIsWorldSector;
    /* 0x10 */ RwReal leftValue;
    /* 0x14 */ RwReal rightValue;
} RpPlaneSectorChunkInfo;
CHECK_SIZEOF(RpPlaneSectorChunkInfo, 0x18);

/* The stream header of a world sector (0x2C bytes) */
typedef struct RpWorldChunkInfoSector {
    /* 0x00 */ RwInt32 matListWindowBase;
    /* 0x04 */ RwInt32 numTriangles;
    /* 0x08 */ RwInt32 numVertices;
    /* 0x0C */ RwV3d inf;
    /* 0x18 */ RwV3d sup;
    /* 0x24 */ RwInt32 collSectorPresent;
    /* 0x28 */ RwInt32 unused;
} RpWorldChunkInfoSector;
CHECK_SIZEOF(RpWorldChunkInfoSector, 0x2C);

/* the world stream module's registration, then the rights read from the last world and world
 * sector streams: the plugin that owns the pipeline and its data, declared in reverse address order
 * (the compiler places them in .sbss last first) */
static RwModuleInfo binWorldModule;
static RwUInt32 lastSeenWorldRightsPluginId; /* world pipeline plugin */
static RwUInt32 lastSeenWorldExtraData;      /* world pipeline plugin data */
static RwUInt32 lastSeenSectRightsPluginId;  /* world sector pipeline plugin */
static RwUInt32 lastSeenSectExtraData;       /* world sector pipeline plugin data */

/* Takes the next size bytes of a world's allocation */
static inline RwUInt8 *BinaryWorldMalloc(RwUInt8 **memory, RwUInt32 size) {
    RwUInt8 *taken = *memory;

    *memory = taken + size;
    return taken;
}

/* world rights stream read */
RwStream *_rpReadWorldRights(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                             RwInt32 size) {
    if (RwStreamReadInt32(stream, (RwInt32 *)&lastSeenWorldRightsPluginId, sizeof(RwInt32)) ==
        NULL) {
        return NULL;
    }
    if (length == 8 &&
        RwStreamReadInt32(stream, (RwInt32 *)&lastSeenWorldExtraData, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    return stream;
}

/* world rights stream write */
RwStream *_rpWriteWorldRights(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                              RwInt32 size) {
    const RpWorld *world = object;

    if (RwStreamWriteInt32(stream, (RwInt32 *)&world->pipeline->pluginId, sizeof(RwInt32)) ==
        NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(stream, (RwInt32 *)&world->pipeline->pluginData, sizeof(RwInt32)) !=
        NULL) {
        return stream;
    }
    return NULL;
}

/* world rights stream size: only for a pipeline that a plugin owns */
RwInt32 _rpSizeWorldRights(const void *object, RwInt32 offset, RwInt32 size) {
    const RpWorld *world = object;

    if (world->pipeline != NULL && world->pipeline->pluginId != 0) {
        return 8;
    }
    return 0;
}

/* world sector rights stream read */
RwStream *_rpReadSectRights(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                            RwInt32 size) {
    if (RwStreamReadInt32(stream, (RwInt32 *)&lastSeenSectRightsPluginId, sizeof(RwInt32)) ==
        NULL) {
        return NULL;
    }
    if (length == 8 &&
        RwStreamReadInt32(stream, (RwInt32 *)&lastSeenSectExtraData, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    return stream;
}

/* world sector rights stream write */
RwStream *_rpWriteSectRights(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                             RwInt32 size) {
    const RpWorldSector *sector = object;

    if (RwStreamWriteInt32(stream, (RwInt32 *)&sector->pipeline->pluginId, sizeof(RwInt32)) ==
        NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(stream, (RwInt32 *)&sector->pipeline->pluginData, sizeof(RwInt32)) !=
        NULL) {
        return stream;
    }
    return NULL;
}

/* world sector rights stream size */
RwInt32 _rpSizeSectRights(const void *object, RwInt32 offset, RwInt32 size) {
    const RpWorldSector *sector = object;

    if (sector->pipeline != NULL && sector->pipeline->pluginId != 0) {
        return 8;
    }
    return 0;
}

/* Reads a world sector: its header, then (unless the world is native) its vertices, normals,
 * prelit colours, texture coordinates and triangles, then its plugin data. The sector and its
 * arrays are taken from *memory. */
static RpWorldSector *WorldSectorStreamRead(RwStream *stream, RwUInt8 **memory, RpWorld *world,
                                            RwInt32 format) {
    RwUInt32 version;
    RpWorldChunkInfoSector header;
    RpWorldSector *sector;
    RwBool status = TRUE;
    RwInt32 i;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, NULL, &version)) {
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    if (RwStreamRead(stream, &header, sizeof(header)) != sizeof(header)) {
        return NULL;
    }
    RwMemNative32(&header, sizeof(header));

    sector = (RpWorldSector *)BinaryWorldMalloc(memory, sectorTKList.sizeOfStruct);
    if (sector == NULL) {
        RPWORLDERROR((E_RW_NOMEM, sectorTKList.sizeOfStruct));
        return NULL;
    }

    sector->type = rpWORLDSECTORTYPE;
    sector->tightBoundingBox.inf = header.inf;
    sector->tightBoundingBox.sup = header.sup;
    sector->matListWindowBase = header.matListWindowBase;
    sector->numTriangles = header.numTriangles;
    sector->numVertices = header.numVertices;
    sector->triangles = NULL;
    sector->vertices = NULL;
    sector->preLitLum = NULL;
    sector->normals = NULL;
    memset(sector->texCoords, 0, sizeof(sector->texCoords));
    sector->pipeline = NULL;
    sector->repEntry = NULL;
    sector->mesh = NULL;
    rwLinkListInitialize(&sector->collAtomicsInWorldSector);
    rwLinkListInitialize(&sector->lightsInWorldSector);

    if (!(world->flags & rpWORLDNATIVE)) {
        if (header.numVertices != 0) {
            RwUInt32 vertexSize = header.numVertices * sizeof(RwV3d);

            sector->vertices = (RwV3d *)BinaryWorldMalloc(memory, vertexSize);
            if (sector->vertices == NULL) {
                RPWORLDERROR((E_RW_NOMEM, vertexSize));
                status = FALSE;
            }
            if (status &&
                RwStreamReadReal(stream, (RwReal *)sector->vertices, vertexSize) == NULL) {
                status = FALSE;
            }

            if (status && (format & rpWORLDNORMALS)) {
                RwUInt32 normalSize = header.numVertices * sizeof(RpVertexNormal);

                sector->normals = (RpVertexNormal *)BinaryWorldMalloc(memory, normalSize);
                if (sector->normals == NULL) {
                    RPWORLDERROR((E_RW_NOMEM, normalSize));
                    status = FALSE;
                }
                if (status && normalSize != RwStreamRead(stream, sector->normals, normalSize)) {
                    status = FALSE;
                }
            }

            if (status && (format & rpWORLDPRELIT)) {
                RwUInt32 preLitSize = header.numVertices * sizeof(RwRGBA);

                sector->preLitLum = (RwRGBA *)BinaryWorldMalloc(memory, preLitSize);
                if (sector->preLitLum == NULL) {
                    RPWORLDERROR((E_RW_NOMEM, preLitSize));
                    status = FALSE;
                }
                if (status && RwStreamRead(stream, sector->preLitLum, preLitSize) == 0) {
                    status = FALSE;
                }
            }

            if (status && world->numTexCoordSets > 0) {
                RwInt32 texCoordSize = sector->numVertices * sizeof(RwTexCoords);

                for (i = 0; i < world->numTexCoordSets; i++) {
                    sector->texCoords[i] = (RwTexCoords *)BinaryWorldMalloc(memory, texCoordSize);
                    if (status && sector->texCoords[i] == NULL) {
                        RPWORLDERROR((E_RW_NOMEM, texCoordSize));
                        status = FALSE;
                        break;
                    }
                    if (status && RwStreamReadReal(stream, (RwReal *)sector->texCoords[i],
                                                   texCoordSize) == NULL) {
                        status = FALSE;
                        break;
                    }
                }
            }
        }

        if (status && header.numTriangles != 0) {
            RwUInt32 triangleSize = header.numTriangles * sizeof(RpTriangle);

            sector->triangles = (RpTriangle *)BinaryWorldMalloc(memory, triangleSize);
            if (sector->triangles == NULL) {
                RPWORLDERROR((E_RW_NOMEM, triangleSize));
                status = FALSE;
            }
            if (status &&
                RwStreamReadInt16(stream, (RwInt16 *)sector->triangles, triangleSize) == NULL) {
                status = FALSE;
            }

            /* older streams store the material index before the vertex indices */
            if (status && version < rwSTREAMTRIANGLEVERSION) {
                for (i = 0; i < header.numTriangles; i++) {
                    OldTriangle triangle;

                    triangle.read = sector->triangles[i];
                    sector->triangles[i].vertIndex[0] = triangle.old.vertIndex[0];
                    sector->triangles[i].vertIndex[1] = triangle.old.vertIndex[1];
                    sector->triangles[i].vertIndex[2] = triangle.old.vertIndex[2];
                    sector->triangles[i].matIndex = triangle.old.matIndex;
                }
            }
        }
    }

    if (status) {
        _rwPluginRegistryInitObject(&sectorTKList, sector);
        lastSeenSectRightsPluginId = 0;
        lastSeenSectExtraData = 0;
        if (status && _rwPluginRegistryReadDataChunks(&sectorTKList, stream, sector) == NULL) {
            status = FALSE;
        }
        if (status && lastSeenSectRightsPluginId != 0) {
            _rwPluginRegistryInvokeRights(&sectorTKList, lastSeenSectRightsPluginId, sector,
                                          lastSeenSectExtraData);
        }
    }

    if (!status) {
        if (world->object.privateFlags & rpWORLDSINGLEMALLOC) {
            _rpWorldSectorDeinstanceAll((RpSector *)sector);
        } else {
            _rpWorldSectorDestroyRecurse((RpSector *)sector);
        }
        return NULL;
    }
    return sector;
}

/* Reads a plane sector and the subtrees on each side of it */
static RpPlaneSector *PlaneSectorStreamRead(RwStream *stream, RwUInt8 **memory, RpWorld *world,
                                            RwInt32 format) {
    RwUInt32 length;
    RwUInt32 version;
    RpSector *subTree;
    RpPlaneSectorChunkInfo header;
    RpPlaneSector *plane;
    RwBool status = TRUE;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &length, &version)) {
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    memset(&header, 0, sizeof(header));
    if (length != RwStreamRead(stream, &header, length)) {
        return NULL;
    }
    RwMemNative32(&header, sizeof(header));

    plane = (RpPlaneSector *)BinaryWorldMalloc(memory, sizeof(RpPlaneSector));
    if (plane == NULL) {
        RPWORLDERROR((E_RW_NOMEM, sizeof(RpPlaneSector)));
        return NULL;
    }

    plane->type = header.type;
    plane->value = header.value;
    if (format & rpWORLDSECTORSOVERLAP) {
        plane->leftValue = header.leftValue;
        plane->rightValue = header.rightValue;
    } else {
        plane->leftValue = header.value;
        plane->rightValue = header.value;
    }

    if (header.leftIsWorldSector) {
        if (!RwStreamFindChunk(stream, rwID_ATOMICSECT, NULL, &version)) {
            status = FALSE;
        }
        if (status && (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION)) {
            RPWORLDERROR((E_RW_BADVERSION));
            status = FALSE;
        }
        if (status) {
            subTree = (RpSector *)WorldSectorStreamRead(stream, memory, world, format);
            plane->leftSubTree = subTree;
            if (subTree == NULL) {
                status = FALSE;
            }
        }
    } else {
        if (!RwStreamFindChunk(stream, rwID_PLANESECT, NULL, &version)) {
            status = FALSE;
        }
        if (status && (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION)) {
            RPWORLDERROR((E_RW_BADVERSION));
            status = FALSE;
        }
        if (status) {
            subTree = (RpSector *)PlaneSectorStreamRead(stream, memory, world, format);
            plane->leftSubTree = subTree;
            if (subTree == NULL) {
                status = FALSE;
            }
        }
    }

    if (status) {
        if (header.rightIsWorldSector) {
            if (!RwStreamFindChunk(stream, rwID_ATOMICSECT, NULL, &version)) {
                status = FALSE;
            }
            if (status && (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION)) {
                RPWORLDERROR((E_RW_BADVERSION));
                status = FALSE;
            }
            if (status) {
                subTree = (RpSector *)WorldSectorStreamRead(stream, memory, world, format);
                plane->rightSubTree = subTree;
                if (subTree == NULL) {
                    status = FALSE;
                }
            }
        } else {
            if (!RwStreamFindChunk(stream, rwID_PLANESECT, NULL, &version)) {
                status = FALSE;
            }
            if (status && (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION)) {
                RPWORLDERROR((E_RW_BADVERSION));
                status = FALSE;
            }
            if (status) {
                subTree = (RpSector *)PlaneSectorStreamRead(stream, memory, world, format);
                plane->rightSubTree = subTree;
                if (subTree == NULL) {
                    status = FALSE;
                }
            }
        }
    }

    if (!status) {
        if (plane->leftSubTree != NULL) {
            if (world->object.privateFlags & rpWORLDSINGLEMALLOC) {
                _rpWorldSectorDeinstanceAll(plane->leftSubTree);
            } else {
                _rpWorldSectorDestroyRecurse(plane->leftSubTree);
            }
            plane->leftSubTree = NULL;
        }
        return NULL;
    }
    return plane;
}

/* Reads a world: the header sizes one allocation for the world, its sectors and their arrays */
RpWorld *RpWorldStreamRead(RwStream *stream) {
    RwUInt8 *memory;
    RwUInt32 length;
    RwUInt32 version;
    RwUInt32 numTexCoordSets;
    RpSector *rootSector;
    RwInt32 texCoordSetBits;
    RpWorldChunkInfo header;
    RpWorld *world;
    RwUInt32 size;
    RwUInt32 chunkVersion;
    RwUInt32 format;
    RpMaterial *material;
    RwInt32 i;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &length, &version)) {
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    memset(&header, 0, sizeof(header));
    if (length != RwStreamRead(stream, &header, length)) {
        return NULL;
    }
    /* old streams with collision sectors are not read */
    if (header.colSectorSize > 0) {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    RwMemNative32(&header, sizeof(header));

    size = worldTKList.sizeOfStruct;
    size += header.numPlaneSectors * sizeof(RpPlaneSector);
    size += header.numWorldSectors * sectorTKList.sizeOfStruct;
    format = header.format;
    texCoordSetBits = header.format & 0xFF0000;
    if (texCoordSetBits != 0) {
        numTexCoordSets = texCoordSetBits >> 16;
    } else if (header.format & rpWORLDTEXTURED2) {
        numTexCoordSets = 2;
    } else {
        numTexCoordSets = (header.format & rpWORLDTEXTURED) ? 1 : 0;
    }
    if (!(format & rpWORLDNATIVE)) {
        size += header.numVertices * sizeof(RwV3d);
        if (format & rpWORLDNORMALS) {
            size += header.numVertices * sizeof(RpVertexNormal);
        }
        if (format & rpWORLDPRELIT) {
            size += header.numVertices * sizeof(RwRGBA);
        }
        if (numTexCoordSets != 0) {
            size += numTexCoordSets * header.numVertices * sizeof(RwTexCoords);
        }
        size += header.numTriangles * sizeof(RpTriangle);
    }

    world = RwMalloc(size, rwMEMHINTDUR_EVENT | rwID_WORLD);
    if (world == NULL) {
        RPWORLDERROR((E_RW_NOMEM, size));
        return NULL;
    }
    memset(world, 0, size);
    memory = (RwUInt8 *)world + worldTKList.sizeOfStruct;

    RWOBJECTINITIALIZE(&world->object, rpWORLD, 0);
    world->object.privateFlags = rpWORLDSINGLEMALLOC;
    _rpWorldRegisterWorld(world, size);

    world->flags = format;
    world->renderOrder = rpWORLDRENDERBACK2FRONT;
    world->worldOrigin.x = -1.0f * header.invWorldOrigin.x;
    world->worldOrigin.y = -1.0f * header.invWorldOrigin.y;
    world->worldOrigin.z = -1.0f * header.invWorldOrigin.z;
    world->numTexCoordSets = numTexCoordSets;
    world->rootSector = NULL;
    world->pipeline = NULL;
    rwLinkListInitialize(&world->clumpList);
    rwLinkListInitialize(&world->lightList);
    rwLinkListInitialize(&world->directionalLightList);

    if (!RwStreamFindChunk(stream, rwID_MATLIST, NULL, &chunkVersion)) {
        RpWorldDestroy(world);
        return NULL;
    }
    if (chunkVersion < rwLIBRARYBASEVERSION || chunkVersion > RW_STREAM_VERSION) {
        RPWORLDERROR((E_RW_BADVERSION));
        RpWorldDestroy(world);
        return NULL;
    }
    if (_rpMaterialListStreamRead(stream, &world->matList) == NULL) {
        RpWorldDestroy(world);
        return NULL;
    }

    if (header.rootIsWorldSector) {
        if (!RwStreamFindChunk(stream, rwID_ATOMICSECT, NULL, &chunkVersion)) {
            RpWorldDestroy(world);
            return NULL;
        }
        if (chunkVersion < rwLIBRARYBASEVERSION || chunkVersion > RW_STREAM_VERSION) {
            RPWORLDERROR((E_RW_BADVERSION));
            RpWorldDestroy(world);
            return NULL;
        }
        rootSector = (RpSector *)WorldSectorStreamRead(stream, &memory, world, format);
        world->rootSector = rootSector;
        if (rootSector == NULL) {
            RpWorldDestroy(world);
            return NULL;
        }
    } else {
        if (!RwStreamFindChunk(stream, rwID_PLANESECT, NULL, &chunkVersion)) {
            RpWorldDestroy(world);
            return NULL;
        }
        if (chunkVersion < rwLIBRARYBASEVERSION || chunkVersion > RW_STREAM_VERSION) {
            RPWORLDERROR((E_RW_BADVERSION));
            RpWorldDestroy(world);
            return NULL;
        }
        rootSector = (RpSector *)PlaneSectorStreamRead(stream, &memory, world, format);
        world->rootSector = rootSector;
        if (rootSector == NULL) {
            RpWorldDestroy(world);
            return NULL;
        }
    }

    world->numClumpsInWorld = 0;
    world->currentClumpLink = &world->clumpList.link;
    world->boundingBox = header.boundingBox;
    _rpWorldSetupSectorBoundingBoxes(world);
    RpWorldSetSectorRenderCallBack(world, NULL);

    /* set each textured material's texture again */
    for (i = 0; i < world->matList.numMaterials; i++) {
        material = world->matList.materials[i];
        if (material->texture != NULL) {
            RpMaterialSetTexture(material, material->texture);
        }
    }

    _rwPluginRegistryInitObject(&worldTKList, world);
    lastSeenWorldRightsPluginId = 0;
    lastSeenWorldExtraData = 0;
    if (_rwPluginRegistryReadDataChunks(&worldTKList, stream, world) == NULL) {
        RpWorldDestroy(world);
        return NULL;
    }
    if (lastSeenWorldRightsPluginId != 0) {
        _rwPluginRegistryInvokeRights(&worldTKList, lastSeenWorldRightsPluginId, world,
                                      lastSeenWorldExtraData);
    }
    if (RpWorldUnlock(world) == NULL) {
        RpWorldDestroy(world);
        return NULL;
    }
    return world;
}

/* engine plugin destructor */
void *_rpBinaryWorldClose(void *instance, RwInt32 offset, RwInt32 size) {
    binWorldModule.numInstances--;
    return instance;
}

/* engine plugin constructor */
void *_rpBinaryWorldOpen(void *instance, RwInt32 offset, RwInt32 size) {
    binWorldModule.numInstances++;
    return instance;
}
