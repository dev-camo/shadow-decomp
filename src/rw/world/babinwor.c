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
static inline RwUInt8 *BinaryWorldMalloc(RwUInt8 **binaryWorldMallocAddr, RwUInt32 size) {
    RwUInt8 *pMemory = *binaryWorldMallocAddr;

    *binaryWorldMallocAddr = pMemory + size;
    return pMemory;
}

/* world rights stream read */
RwStream *_rpReadWorldRights(RwStream *s, RwInt32 len, void *object, RwInt32 offset, RwInt32 size) {
    if (RwStreamReadInt32(s, (RwInt32 *)&lastSeenWorldRightsPluginId, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (len == 8 &&
        RwStreamReadInt32(s, (RwInt32 *)&lastSeenWorldExtraData, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    return s;
}

/* world rights stream write */
RwStream *_rpWriteWorldRights(RwStream *s, RwInt32 length, const void *obj, RwInt32 offset,
                              RwInt32 size) {
    const RpWorld *wrl = obj;

    if (RwStreamWriteInt32(s, (RwInt32 *)&wrl->pipeline->pluginId, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(s, (RwInt32 *)&wrl->pipeline->pluginData, sizeof(RwInt32)) != NULL) {
        return s;
    }
    return NULL;
}

/* world rights stream size: only for a pipeline that a plugin owns */
RwInt32 _rpSizeWorldRights(const void *obj, RwInt32 offset, RwInt32 size) {
    const RpWorld *wrl = obj;

    if (wrl->pipeline != NULL && wrl->pipeline->pluginId != 0) {
        return 8;
    }
    return 0;
}

/* world sector rights stream read */
RwStream *_rpReadSectRights(RwStream *s, RwInt32 len, void *object, RwInt32 offset, RwInt32 size) {
    if (RwStreamReadInt32(s, (RwInt32 *)&lastSeenSectRightsPluginId, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (len == 8 &&
        RwStreamReadInt32(s, (RwInt32 *)&lastSeenSectExtraData, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    return s;
}

/* world sector rights stream write */
RwStream *_rpWriteSectRights(RwStream *s, RwInt32 length, const void *obj, RwInt32 offset,
                             RwInt32 size) {
    const RpWorldSector *sect = obj;

    if (RwStreamWriteInt32(s, (RwInt32 *)&sect->pipeline->pluginId, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(s, (RwInt32 *)&sect->pipeline->pluginData, sizeof(RwInt32)) != NULL) {
        return s;
    }
    return NULL;
}

/* world sector rights stream size */
RwInt32 _rpSizeSectRights(const void *obj, RwInt32 offset, RwInt32 size) {
    const RpWorldSector *sect = obj;

    if (sect->pipeline != NULL && sect->pipeline->pluginId != 0) {
        return 8;
    }
    return 0;
}

/* Reads a world sector: its header, then (unless the world is native) its vertices, normals,
 * prelit colours, texture coordinates and triangles, then its plugin data. The sector and its
 * arrays are taken from *binaryWorldMallocAddr. */
static RpWorldSector *WorldSectorStreamRead(RwStream *stream, RwUInt8 **binaryWorldMallocAddr,
                                            RpWorld *world, RwInt32 flags) {
    RwUInt32 version;
    RpWorldChunkInfoSector as;
    RpWorldSector *worldSector;
    RwBool result = TRUE;
    RwInt32 i;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, NULL, &version)) {
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    if (RwStreamRead(stream, &as, sizeof(as)) != sizeof(as)) {
        return NULL;
    }
    RwMemNative32(&as, sizeof(as));

    worldSector =
        (RpWorldSector *)BinaryWorldMalloc(binaryWorldMallocAddr, sectorTKList.sizeOfStruct);
    if (worldSector == NULL) {
        RPWORLDERROR((E_RW_NOMEM, sectorTKList.sizeOfStruct));
        return NULL;
    }

    worldSector->type = rpWORLDSECTORTYPE;
    worldSector->tightBoundingBox.inf = as.inf;
    worldSector->tightBoundingBox.sup = as.sup;
    worldSector->matListWindowBase = as.matListWindowBase;
    worldSector->numTriangles = as.numTriangles;
    worldSector->numVertices = as.numVertices;
    worldSector->triangles = NULL;
    worldSector->vertices = NULL;
    worldSector->preLitLum = NULL;
    worldSector->normals = NULL;
    memset(worldSector->texCoords, 0, sizeof(worldSector->texCoords));
    worldSector->pipeline = NULL;
    worldSector->repEntry = NULL;
    worldSector->mesh = NULL;
    rwLinkListInitialize(&worldSector->collAtomicsInWorldSector);
    rwLinkListInitialize(&worldSector->lightsInWorldSector);

    if (!(world->flags & rpWORLDNATIVE)) {
        if (as.numVertices != 0) {
            RwUInt32 vertexSize = as.numVertices * sizeof(RwV3d);

            worldSector->vertices = (RwV3d *)BinaryWorldMalloc(binaryWorldMallocAddr, vertexSize);
            if (worldSector->vertices == NULL) {
                RPWORLDERROR((E_RW_NOMEM, vertexSize));
                result = FALSE;
            }
            if (result &&
                RwStreamReadReal(stream, (RwReal *)worldSector->vertices, vertexSize) == NULL) {
                result = FALSE;
            }

            if (result && (flags & rpWORLDNORMALS)) {
                RwUInt32 normalSize = as.numVertices * sizeof(RpVertexNormal);

                worldSector->normals =
                    (RpVertexNormal *)BinaryWorldMalloc(binaryWorldMallocAddr, normalSize);
                if (worldSector->normals == NULL) {
                    RPWORLDERROR((E_RW_NOMEM, normalSize));
                    result = FALSE;
                }
                if (result &&
                    normalSize != RwStreamRead(stream, worldSector->normals, normalSize)) {
                    result = FALSE;
                }
            }

            if (result && (flags & rpWORLDPRELIT)) {
                RwUInt32 preLitLumSize = as.numVertices * sizeof(RwRGBA);

                worldSector->preLitLum =
                    (RwRGBA *)BinaryWorldMalloc(binaryWorldMallocAddr, preLitLumSize);
                if (worldSector->preLitLum == NULL) {
                    RPWORLDERROR((E_RW_NOMEM, preLitLumSize));
                    result = FALSE;
                }
                if (result && RwStreamRead(stream, worldSector->preLitLum, preLitLumSize) == 0) {
                    result = FALSE;
                }
            }

            if (result && world->numTexCoordSets > 0) {
                RwInt32 texCoordSize = worldSector->numVertices * sizeof(RwTexCoords);

                for (i = 0; i < world->numTexCoordSets; i++) {
                    worldSector->texCoords[i] =
                        (RwTexCoords *)BinaryWorldMalloc(binaryWorldMallocAddr, texCoordSize);
                    if (result && worldSector->texCoords[i] == NULL) {
                        RPWORLDERROR((E_RW_NOMEM, texCoordSize));
                        result = FALSE;
                        break;
                    }
                    if (result && RwStreamReadReal(stream, (RwReal *)worldSector->texCoords[i],
                                                   texCoordSize) == NULL) {
                        result = FALSE;
                        break;
                    }
                }
            }
        }

        if (result && as.numTriangles != 0) {
            RwUInt32 triangleSize = as.numTriangles * sizeof(RpTriangle);

            worldSector->triangles =
                (RpTriangle *)BinaryWorldMalloc(binaryWorldMallocAddr, triangleSize);
            if (worldSector->triangles == NULL) {
                RPWORLDERROR((E_RW_NOMEM, triangleSize));
                result = FALSE;
            }
            if (result && RwStreamReadInt16(stream, (RwInt16 *)worldSector->triangles,
                                            triangleSize) == NULL) {
                result = FALSE;
            }

            /* older streams store the material index before the vertex indices */
            if (result && version < rwSTREAMTRIANGLEVERSION) {
                for (i = 0; i < as.numTriangles; i++) {
                    OldTriangle poly;

                    poly.read = worldSector->triangles[i];
                    worldSector->triangles[i].vertIndex[0] = poly.old.vertIndex[0];
                    worldSector->triangles[i].vertIndex[1] = poly.old.vertIndex[1];
                    worldSector->triangles[i].vertIndex[2] = poly.old.vertIndex[2];
                    worldSector->triangles[i].matIndex = poly.old.matIndex;
                }
            }
        }
    }

    if (result) {
        _rwPluginRegistryInitObject(&sectorTKList, worldSector);
        lastSeenSectRightsPluginId = 0;
        lastSeenSectExtraData = 0;
        if (result && _rwPluginRegistryReadDataChunks(&sectorTKList, stream, worldSector) == NULL) {
            result = FALSE;
        }
        if (result && lastSeenSectRightsPluginId != 0) {
            _rwPluginRegistryInvokeRights(&sectorTKList, lastSeenSectRightsPluginId, worldSector,
                                          lastSeenSectExtraData);
        }
    }

    if (!result) {
        if (world->object.privateFlags & rpWORLDSINGLEMALLOC) {
            _rpWorldSectorDeinstanceAll((RpSector *)worldSector);
        } else {
            _rpWorldSectorDestroyRecurse((RpSector *)worldSector);
        }
        return NULL;
    }
    return worldSector;
}

/* Reads a plane sector and the subtrees on each side of it */
static RpPlaneSector *PlaneSectorStreamRead(RwStream *stream, RwUInt8 **binaryWorldMallocAddr,
                                            RpWorld *world, RwInt32 flags) {
    RwUInt32 size;
    RwUInt32 version;
    RpSector *subTree;
    RpPlaneSectorChunkInfo ps;
    RpPlaneSector *planeSector;
    RwBool result = TRUE;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    memset(&ps, 0, sizeof(ps));
    if (size != RwStreamRead(stream, &ps, size)) {
        return NULL;
    }
    RwMemNative32(&ps, sizeof(ps));

    planeSector = (RpPlaneSector *)BinaryWorldMalloc(binaryWorldMallocAddr, sizeof(RpPlaneSector));
    if (planeSector == NULL) {
        RPWORLDERROR((E_RW_NOMEM, sizeof(RpPlaneSector)));
        return NULL;
    }

    planeSector->type = ps.type;
    planeSector->value = ps.value;
    if (flags & rpWORLDSECTORSOVERLAP) {
        planeSector->leftValue = ps.leftValue;
        planeSector->rightValue = ps.rightValue;
    } else {
        planeSector->leftValue = ps.value;
        planeSector->rightValue = ps.value;
    }

    if (ps.leftIsWorldSector) {
        if (!RwStreamFindChunk(stream, rwID_ATOMICSECT, NULL, &version)) {
            result = FALSE;
        }
        if (result && (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION)) {
            RPWORLDERROR((E_RW_BADVERSION));
            result = FALSE;
        }
        if (result) {
            subTree =
                (RpSector *)WorldSectorStreamRead(stream, binaryWorldMallocAddr, world, flags);
            planeSector->leftSubTree = subTree;
            if (subTree == NULL) {
                result = FALSE;
            }
        }
    } else {
        if (!RwStreamFindChunk(stream, rwID_PLANESECT, NULL, &version)) {
            result = FALSE;
        }
        if (result && (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION)) {
            RPWORLDERROR((E_RW_BADVERSION));
            result = FALSE;
        }
        if (result) {
            subTree =
                (RpSector *)PlaneSectorStreamRead(stream, binaryWorldMallocAddr, world, flags);
            planeSector->leftSubTree = subTree;
            if (subTree == NULL) {
                result = FALSE;
            }
        }
    }

    if (result) {
        if (ps.rightIsWorldSector) {
            if (!RwStreamFindChunk(stream, rwID_ATOMICSECT, NULL, &version)) {
                result = FALSE;
            }
            if (result && (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION)) {
                RPWORLDERROR((E_RW_BADVERSION));
                result = FALSE;
            }
            if (result) {
                subTree =
                    (RpSector *)WorldSectorStreamRead(stream, binaryWorldMallocAddr, world, flags);
                planeSector->rightSubTree = subTree;
                if (subTree == NULL) {
                    result = FALSE;
                }
            }
        } else {
            if (!RwStreamFindChunk(stream, rwID_PLANESECT, NULL, &version)) {
                result = FALSE;
            }
            if (result && (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION)) {
                RPWORLDERROR((E_RW_BADVERSION));
                result = FALSE;
            }
            if (result) {
                subTree =
                    (RpSector *)PlaneSectorStreamRead(stream, binaryWorldMallocAddr, world, flags);
                planeSector->rightSubTree = subTree;
                if (subTree == NULL) {
                    result = FALSE;
                }
            }
        }
    }

    if (!result) {
        if (planeSector->leftSubTree != NULL) {
            if (world->object.privateFlags & rpWORLDSINGLEMALLOC) {
                _rpWorldSectorDeinstanceAll(planeSector->leftSubTree);
            } else {
                _rpWorldSectorDestroyRecurse(planeSector->leftSubTree);
            }
            planeSector->leftSubTree = NULL;
        }
        return NULL;
    }
    return planeSector;
}

/* Reads a world: the header sizes one allocation for the world, its sectors and their arrays */
RpWorld *RpWorldStreamRead(RwStream *stream) {
    RwUInt8 *binaryWorldMallocAddr;
    RwUInt32 length;
    RwUInt32 version;
    RwUInt32 numTexCoordSets;
    RpSector *rootSector;
    RwInt32 texCoordSetBits;
    RpWorldChunkInfo w;
    RpWorld *world;
    RwUInt32 size;
    RwUInt32 worldVersion;
    RwUInt32 format;
    RpMaterial *mat;
    RwInt32 i;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &length, &version)) {
        return NULL;
    }
    if (version < rwLIBRARYBASEVERSION || version > RW_STREAM_VERSION) {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    memset(&w, 0, sizeof(w));
    if (length != RwStreamRead(stream, &w, length)) {
        return NULL;
    }
    /* old streams with collision sectors are not read */
    if (w.colSectorSize > 0) {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    RwMemNative32(&w, sizeof(w));

    size = worldTKList.sizeOfStruct;
    size += w.numPlaneSectors * sizeof(RpPlaneSector);
    size += w.numWorldSectors * sectorTKList.sizeOfStruct;
    format = w.format;
    texCoordSetBits = w.format & 0xFF0000;
    if (texCoordSetBits != 0) {
        numTexCoordSets = texCoordSetBits >> 16;
    } else if (w.format & rpWORLDTEXTURED2) {
        numTexCoordSets = 2;
    } else {
        numTexCoordSets = (w.format & rpWORLDTEXTURED) ? 1 : 0;
    }
    if (!(format & rpWORLDNATIVE)) {
        size += w.numVertices * sizeof(RwV3d);
        if (format & rpWORLDNORMALS) {
            size += w.numVertices * sizeof(RpVertexNormal);
        }
        if (format & rpWORLDPRELIT) {
            size += w.numVertices * sizeof(RwRGBA);
        }
        if (numTexCoordSets != 0) {
            size += numTexCoordSets * w.numVertices * sizeof(RwTexCoords);
        }
        size += w.numTriangles * sizeof(RpTriangle);
    }

    world = RwMalloc(size, rwMEMHINTDUR_EVENT | rwID_WORLD);
    if (world == NULL) {
        RPWORLDERROR((E_RW_NOMEM, size));
        return NULL;
    }
    memset(world, 0, size);
    binaryWorldMallocAddr = (RwUInt8 *)world + worldTKList.sizeOfStruct;

    RWOBJECTINITIALIZE(&world->object, rpWORLD, 0);
    world->object.privateFlags = rpWORLDSINGLEMALLOC;
    _rpWorldRegisterWorld(world, size);

    world->flags = format;
    world->renderOrder = rpWORLDRENDERBACK2FRONT;
    world->worldOrigin.x = -1.0f * w.invWorldOrigin.x;
    world->worldOrigin.y = -1.0f * w.invWorldOrigin.y;
    world->worldOrigin.z = -1.0f * w.invWorldOrigin.z;
    world->numTexCoordSets = numTexCoordSets;
    world->rootSector = NULL;
    world->pipeline = NULL;
    rwLinkListInitialize(&world->clumpList);
    rwLinkListInitialize(&world->lightList);
    rwLinkListInitialize(&world->directionalLightList);

    if (!RwStreamFindChunk(stream, rwID_MATLIST, NULL, &worldVersion)) {
        RpWorldDestroy(world);
        return NULL;
    }
    if (worldVersion < rwLIBRARYBASEVERSION || worldVersion > RW_STREAM_VERSION) {
        RPWORLDERROR((E_RW_BADVERSION));
        RpWorldDestroy(world);
        return NULL;
    }
    if (_rpMaterialListStreamRead(stream, &world->matList) == NULL) {
        RpWorldDestroy(world);
        return NULL;
    }

    if (w.rootIsWorldSector) {
        if (!RwStreamFindChunk(stream, rwID_ATOMICSECT, NULL, &worldVersion)) {
            RpWorldDestroy(world);
            return NULL;
        }
        if (worldVersion < rwLIBRARYBASEVERSION || worldVersion > RW_STREAM_VERSION) {
            RPWORLDERROR((E_RW_BADVERSION));
            RpWorldDestroy(world);
            return NULL;
        }
        rootSector =
            (RpSector *)WorldSectorStreamRead(stream, &binaryWorldMallocAddr, world, format);
        world->rootSector = rootSector;
        if (rootSector == NULL) {
            RpWorldDestroy(world);
            return NULL;
        }
    } else {
        if (!RwStreamFindChunk(stream, rwID_PLANESECT, NULL, &worldVersion)) {
            RpWorldDestroy(world);
            return NULL;
        }
        if (worldVersion < rwLIBRARYBASEVERSION || worldVersion > RW_STREAM_VERSION) {
            RPWORLDERROR((E_RW_BADVERSION));
            RpWorldDestroy(world);
            return NULL;
        }
        rootSector =
            (RpSector *)PlaneSectorStreamRead(stream, &binaryWorldMallocAddr, world, format);
        world->rootSector = rootSector;
        if (rootSector == NULL) {
            RpWorldDestroy(world);
            return NULL;
        }
    }

    world->numClumpsInWorld = 0;
    world->currentClumpLink = &world->clumpList.link;
    world->boundingBox = w.boundingBox;
    _rpWorldSetupSectorBoundingBoxes(world);
    RpWorldSetSectorRenderCallBack(world, NULL);

    /* set each textured material's texture again */
    for (i = 0; i < world->matList.numMaterials; i++) {
        mat = world->matList.materials[i];
        if (mat->texture != NULL) {
            RpMaterialSetTexture(mat, mat->texture);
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
