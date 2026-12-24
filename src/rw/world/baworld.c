/* RenderWare worlds: the world module, its list of worlds, rendering world sectors with their
 * atomics, sector bounding boxes, building and destroying sector meshes and sector trees, creating
 * and destroying worlds, iteration, plugin registration and attaching the world plugins. A debug
 * build of another GameCube game with this version of the library has these functions, except for
 * RpWorldForAllMaterials, in baworld.c. */
#include "rw/rpworld.h"
#include <stddef.h>
#include <string.h>
#include "layout_check.h"

/* a sector type that is freed without being deinitialised (inferred) */
#define rpSECTORTYPEEMPTY (-2)

/* An entry in the world module's list of worlds: a world and the size of its allocation */
typedef struct RpListedWorld {
    /* 0x0 */ RpWorld *world;
    /* 0x4 */ RwUInt32 memorySize;
    /* 0x8 */ RwLLLink nextEl;
} RpListedWorld;
CHECK_SIZEOF(RpListedWorld, 0x10);

/* A search of a world for one of its sectors */
typedef struct rpWorldFindSectorData {
    /* 0x0 */ const RpWorldSector *sector;
    /* 0x4 */ RwBool foundSector;
} rpWorldFindSectorData;
CHECK_SIZEOF(rpWorldFindSectorData, 0x8);

/* The world module's globals in the engine (0xC bytes) */
typedef struct WorldGlobals {
    /* 0x0 */ RwFreeList *worldListFreeList;
    /* 0x4 */ RwLinkList worldList;
} WorldGlobals;
CHECK_SIZEOF(WorldGlobals, 0xC);

/* The world list entry of a link */
#define LISTEDWORLD(link) ((RpListedWorld *)((RwUInt8 *)(link) - offsetof(RpListedWorld, nextEl)))

#define WORLDGLOBAL(var)                                                                           \
    (RWPLUGINOFFSET(WorldGlobals, RwEngineInstance, worldModule.globalsOffset)->var)

RwPluginRegistry worldTKList = {sizeof(RpWorld), sizeof(RpWorld), 0, 0, NULL, NULL};

static RwFreeList _rpWorldListFreeList;

static RwModuleInfo worldModule;

/* A world sector callback that stops at the sector searched for */
static RpWorldSector *WorldFindSector(RpWorldSector *sector, void *data) {
    rpWorldFindSectorData *findSectorData = data;

    if (findSectorData->sector == sector) {
        findSectorData->foundSector = TRUE;
        return NULL;
    }
    return sector;
}

/* Renders each atomic of a world sector that is visible and not yet rendered this frame.
 * The compiler expanded this function in WorldSectorRender. A debug build of another GameCube game
 * with this version of the library has it as a function of its own, with this name and this
 * parameter. */
static inline void WorldSectorRenderAtomics(RpWorldSector *worldSector) {
    RwLLLink *cur = worldSector->collAtomicsInWorldSector.link.next;
    RwLLLink *end = &worldSector->collAtomicsInWorldSector.link;

    while (cur != end) {
        RpTie *tie = (RpTie *)cur;
        RpAtomic *atomic = tie->apAtom;

        if ((atomic->object.object.flags & rpATOMICRENDER) &&
            atomic->renderFrame != RwEngineInstance->renderFrame) {
            const RwSphere *atomicBoundingSphere = RpAtomicGetWorldBoundingSphere(atomic);

            if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, atomicBoundingSphere)) {
                atomic->renderCallBack(atomic);
            }
            atomic->renderFrame = RwEngineInstance->renderFrame;
        }
        cur = cur->next;
    }
}

static RpWorldSector *WorldSectorRender(RpWorldSector *sector) {
    if (RpWorldSectorRender(sector) != NULL) {
        WorldSectorRenderAtomics(sector);
    }
    return sector;
}

/* Builds a world sector's mesh from its triangles, numbering the textures, rasters and
 * pipelines of their materials */
static RpWorld *WorldBuildMeshAtomicSector(RpWorld *world, RpBuildMesh *buildMesh,
                                           RpWorldSector *worldSector, RpMaterial **matBase) {
    RpMeshHeader *mesh;
    RwInt32 i;
    RwTexture **textureArray;
    RwRaster **rasterArray;
    RxPipeline **pipelineArray;
    RwUInt16 numTex = 0;
    RwUInt16 numRas = 0;
    RwUInt16 numPip = 0;
    RwUInt32 numMaterials = world->matList.numMaterials;

    if (numMaterials != 0) {
        textureArray =
            RwMalloc(numMaterials * sizeof(RwTexture *), rwMEMHINTDUR_FUNCTION | rwID_TEXTURE);
        rasterArray =
            RwMalloc(numMaterials * sizeof(RwRaster *), rwMEMHINTDUR_FUNCTION | rwID_WORLDMODULE);
        pipelineArray =
            RwMalloc(numMaterials * sizeof(RxPipeline *), rwMEMHINTDUR_FUNCTION | rwID_WORLDMODULE);

        for (i = 0; i < worldSector->numTriangles; i++) {
            RpTriangle *tri = &worldSector->triangles[i];
            RpMaterial *material = matBase[tri->matIndex];
            RwUInt16 texIndex;
            RwUInt16 rasIndex;
            RwUInt16 pipIndex;
            RxPipeline *pipeline;
            RwTexture *texture = material->texture;
            RwRaster *raster = NULL;

            for (texIndex = 0; texIndex < numTex; texIndex++) {
                if (textureArray[texIndex] == texture) {
                    break;
                }
            }
            if (texIndex == numTex) {
                textureArray[texIndex] = texture;
                numTex++;
            }

            if (texture != NULL) {
                raster = texture->raster;
            }
            for (rasIndex = 0; rasIndex < numRas; rasIndex++) {
                if (rasterArray[rasIndex] == raster) {
                    break;
                }
            }
            if (rasIndex == numRas) {
                rasterArray[rasIndex] = raster;
                numRas++;
            }

            pipeline = material->pipeline;
            for (pipIndex = 0; pipIndex < numPip; pipIndex++) {
                if (pipelineArray[pipIndex] == pipeline) {
                    break;
                }
            }
            if (pipIndex == numPip) {
                pipelineArray[pipIndex] = pipeline;
                numPip++;
            }

            _rpBuildMeshAddTriangle(buildMesh, material, tri->vertIndex[0], tri->vertIndex[1],
                                    tri->vertIndex[2], tri->matIndex, texIndex, rasIndex, pipIndex);
        }
        RwFree(textureArray);
        RwFree(rasterArray);
        RwFree(pipelineArray);
    }

    if (world->flags & rpWORLDTRISTRIP) {
        mesh = _rpMeshOptimise(buildMesh, rpGEOMETRYTRISTRIP);
    } else {
        mesh = _rpMeshOptimise(buildMesh, 0);
    }
    if (mesh != NULL) {
        worldSector->mesh = mesh;
    } else {
        _rpBuildMeshDestroy(buildMesh);
        return NULL;
    }
    return world;
}

/* Destroys a sector tree whose sectors are part of the world's allocation */
void _rpWorldSectorDeinstanceAll(RpSector *sector) {
    RpWorldSector *worldSector;
    RwLLLink *cur;
    RwLLLink *end;
    RpTie *tie;
    RpLightTie *lightTie;
    RpPlaneSector *planeSector;

    switch (sector->type) {
    case rpWORLDSECTORTYPE:
        worldSector = (RpWorldSector *)sector;

        /* releases the sector's instance data, ties and plugin data */
        if (worldSector->repEntry != NULL) {
            RwResourcesFreeResEntry(worldSector->repEntry);
        }
        cur = worldSector->collAtomicsInWorldSector.link.next;
        end = &worldSector->collAtomicsInWorldSector.link;
        while (cur != end) {
            tie = (RpTie *)cur;
            cur = cur->next;
            _rpTieDestroy(tie);
        }
        cur = worldSector->lightsInWorldSector.link.next;
        end = &worldSector->lightsInWorldSector.link;
        while (cur != end) {
            lightTie = (RpLightTie *)cur;
            cur = cur->next;
            _rpLightTieDestroy(lightTie);
        }
        _rwPluginRegistryDeInitObject(&sectorTKList, worldSector);
        if (worldSector->mesh != NULL) {
            _rpMeshDestroy(worldSector->mesh);
            worldSector->mesh = NULL;
        }
        break;
    case rpSECTORTYPEEMPTY:
        break;
    default:
        planeSector = (RpPlaneSector *)sector;

        if (planeSector->leftSubTree != NULL) {
            _rpWorldSectorDeinstanceAll(planeSector->leftSubTree);
        }
        if (planeSector->rightSubTree != NULL) {
            _rpWorldSectorDeinstanceAll(planeSector->rightSubTree);
        }
        break;
    }
}

/* Destroys a sector tree whose sectors and their data are separate allocations */
void _rpWorldSectorDestroyRecurse(RpSector *sector) {
    RpWorldSector *worldSector;
    RwLLLink *cur;
    RwLLLink *end;
    RpTie *tie;
    RpLightTie *lightTie;
    RwInt32 i;
    RpPlaneSector *planeSector;

    switch (sector->type) {
    case rpWORLDSECTORTYPE:
        worldSector = (RpWorldSector *)sector;

        /* releases the sector's instance data, ties and plugin data */
        if (worldSector->repEntry != NULL) {
            RwResourcesFreeResEntry(worldSector->repEntry);
        }
        cur = worldSector->collAtomicsInWorldSector.link.next;
        end = &worldSector->collAtomicsInWorldSector.link;
        while (cur != end) {
            tie = (RpTie *)cur;
            cur = cur->next;
            _rpTieDestroy(tie);
        }
        cur = worldSector->lightsInWorldSector.link.next;
        end = &worldSector->lightsInWorldSector.link;
        while (cur != end) {
            lightTie = (RpLightTie *)cur;
            cur = cur->next;
            _rpLightTieDestroy(lightTie);
        }
        _rwPluginRegistryDeInitObject(&sectorTKList, worldSector);
        if (worldSector->vertices != NULL) {
            RwFree(worldSector->vertices);
            worldSector->vertices = NULL;
        }
        if (worldSector->normals != NULL) {
            RwFree(worldSector->normals);
            worldSector->normals = NULL;
        }
        if (worldSector->preLitLum != NULL) {
            RwFree(worldSector->preLitLum);
            worldSector->preLitLum = NULL;
        }
        if (worldSector->triangles != NULL) {
            RwFree(worldSector->triangles);
            worldSector->triangles = NULL;
        }
        for (i = 0; i < 8; i++) {
            if (worldSector->texCoords[i] != NULL) {
                RwFree(worldSector->texCoords[i]);
                worldSector->texCoords[i] = NULL;
            }
        }
        if (worldSector->mesh != NULL) {
            _rpMeshDestroy(worldSector->mesh);
            worldSector->mesh = NULL;
        }
        RwFree(worldSector);
        break;
    case rpSECTORTYPEEMPTY:
        RwFree(sector);
        break;
    default:
        planeSector = (RpPlaneSector *)sector;

        if (planeSector->leftSubTree != NULL) {
            _rpWorldSectorDestroyRecurse(planeSector->leftSubTree);
        }
        planeSector->leftSubTree = NULL;
        if (planeSector->rightSubTree != NULL) {
            _rpWorldSectorDestroyRecurse(planeSector->rightSubTree);
        }
        planeSector->rightSubTree = NULL;
        RwFree(planeSector);
        break;
    }
}

/* engine plugin destructor */
static void *WorldClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (WORLDGLOBAL(worldListFreeList) != NULL) {
        RwFreeListDestroy(WORLDGLOBAL(worldListFreeList));
        WORLDGLOBAL(worldListFreeList) = NULL;
    }
    _rpWorldPipelineClose();
    worldModule.numInstances--;
    return instance;
}

/* engine plugin constructor: the pipelines, the world list and its free list */
static void *WorldOpen(void *instance, RwInt32 offset, RwInt32 size) {
    worldModule.globalsOffset = offset;
    if (!_rpWorldPipelineOpen()) {
        return NULL;
    }
    WORLDGLOBAL(worldListFreeList) = RwFreeListCreateAndPreallocateSpace(
        sizeof(RpListedWorld), 8, 4, 1, &_rpWorldListFreeList, rwMEMHINTDUR_GLOBAL | rwID_WORLD);
    if (WORLDGLOBAL(worldListFreeList) == NULL) {
        return NULL;
    }
    rwLinkListInitialize(&WORLDGLOBAL(worldList));
    worldModule.numInstances++;
    return instance;
}

/* The default sector render callback: runs the sector's pipeline, or the world's, or the default
 * one */
RpWorldSector *_rpSectorDefaultRenderCallBack(RpWorldSector *sector) {
    RxPipeline *pipeline;

    if (sector->numTriangles == 0) {
        return sector;
    }
    if (sector->pipeline != NULL) {
        pipeline = sector->pipeline;
    } else if (((RpWorld *)RwEngineInstance->curWorld)->pipeline != NULL) {
        pipeline = ((RpWorld *)RwEngineInstance->curWorld)->pipeline;
    } else {
        pipeline = RXPIPELINEGLOBAL(currentWorldSectorPipeline);
    }
    if (RxPipelineExecute(pipeline, sector, TRUE) != NULL) {
        return sector;
    }
    return NULL;
}

/* Sets each world sector's box from the world's box and the planes above it; returns the world */
RpWorld *_rpWorldSetupSectorBoundingBoxes(RpWorld *world) {
    RwInt32 nStack = 0;
    RpSector *sector = world->rootSector;
    RpSector *sectorStack[rpWORLDMAXBSPDEPTH];
    RwBBox bbox = world->boundingBox;
    RwBBox bboxStack[rpWORLDMAXBSPDEPTH];

    while (nStack >= 0) {
        if (sector->type < 0) {
            RpWorldSector *worldSector = (RpWorldSector *)sector;

            worldSector->boundingBox = bbox;
            sector = sectorStack[nStack];
            bbox = bboxStack[nStack];
            nStack--;
        } else {
            RpPlaneSector *plane = (RpPlaneSector *)sector;

            nStack++;
            sectorStack[nStack] = plane->rightSubTree;
            bboxStack[nStack] = bbox;
            GETCOORD(bboxStack[nStack].inf, plane->type) = plane->rightValue;
            GETCOORD(bbox.sup, plane->type) = plane->leftValue;
            sector = plane->leftSubTree;
        }
    }
    return world;
}

/* Adds a world to the world list with the size of its allocation */
void _rpWorldRegisterWorld(RpWorld *world, RwUInt32 memorySize) {
    RpListedWorld *listedWorld =
        RwFreeListAlloc(WORLDGLOBAL(worldListFreeList), rwMEMHINTDUR_GLOBAL | rwID_WORLDMODULE);

    if (listedWorld != NULL) {
        listedWorld->world = world;
        listedWorld->memorySize = memorySize;
        rwLinkListAddLLLink(&WORLDGLOBAL(worldList), &listedWorld->nextEl);
    }
}

/* Takes a world off the world list.
 * The compiler expanded this function and the next one in RpWorldDestroy. A debug build of another
 * GameCube game with this version of the library has both as functions of their own, with these
 * names and parameters. They are not static there; this game has no copy of them. */
static inline void _rpWorldUnregisterWorld(RpWorld *world) {
    RwLLLink *cur = WORLDGLOBAL(worldList).link.next;
    RwLLLink *end = &WORLDGLOBAL(worldList).link;

    while (cur != end) {
        RpListedWorld *listedWorld = LISTEDWORLD(cur);

        if (listedWorld->world == world) {
            rwLinkListRemoveLLLink(&listedWorld->nextEl);
            RwFreeListFree(WORLDGLOBAL(worldListFreeList), listedWorld);
            break;
        }
        cur = cur->next;
    }
}

/* Destroys the mesh of each world sector */
static inline RpWorld *RpWorldLock(RpWorld *world) {
    RpSector *sector = world->rootSector;
    RpSector *sectorStack[rpWORLDMAXBSPDEPTH];
    RwInt32 stack = 0;

    if (sector == NULL) {
        return NULL;
    }
    do {
        if (sector->type < 0) {
            RpWorldSector *worldSector = (RpWorldSector *)sector;

            if (worldSector->mesh != NULL) {
                _rpMeshDestroy(worldSector->mesh);
                worldSector->mesh = NULL;
            }
            sector = sectorStack[stack--];
        } else {
            RpPlaneSector *planeSector = (RpPlaneSector *)sector;

            stack++;
            sectorStack[stack] = planeSector->rightSubTree;
            sector = planeSector->leftSubTree;
        }
    } while (stack >= 0);
    return world;
}

/* Builds the mesh of each world sector that has none */
RpWorld *RpWorldUnlock(RpWorld *world) {
    RpSector *sector = world->rootSector;
    RpSector *sectorStack[rpWORLDMAXBSPDEPTH];
    RwInt32 stack = 0;

    if (sector == NULL) {
        return NULL;
    }
    do {
        if (sector->type < 0) {
            RpWorldSector *worldSector = (RpWorldSector *)sector;
            RpMaterial **matBase = world->matList.materials + worldSector->matListWindowBase;

            if (worldSector->mesh == NULL) {
                RpBuildMesh *buildMesh = _rpBuildMeshCreate(worldSector->numTriangles);

                if (buildMesh != NULL) {
                    world = WorldBuildMeshAtomicSector(world, buildMesh, worldSector, matBase);
                    if (world == NULL) {
                        return NULL;
                    }
                } else {
                    return NULL;
                }
            }
            sector = sectorStack[stack--];
        } else {
            RpPlaneSector *planeSector = (RpPlaneSector *)sector;

            stack++;
            sector = planeSector->leftSubTree;
            sectorStack[stack] = planeSector->rightSubTree;
        }
    } while (stack >= 0);
    return world;
}

/* The world that a world sector belongs to, or NULL */
RpWorld *RpWorldSectorGetWorld(const RpWorldSector *sector) {
    RwLLLink *cur = WORLDGLOBAL(worldList).link.next;
    RwLLLink *end = &WORLDGLOBAL(worldList).link;

    while (cur != end) {
        const RpListedWorld *listedWorld = LISTEDWORLD(cur);

        if (listedWorld->world->object.privateFlags & rpWORLDSINGLEMALLOC) {
            /* the sectors are part of the world's allocation */
            if ((const void *)sector >= (void *)listedWorld->world) {
                void *endOfWorld = (RwUInt8 *)listedWorld->world + listedWorld->memorySize;

                if ((const void *)sector < endOfWorld) {
                    return listedWorld->world;
                }
            }
        } else {
            rpWorldFindSectorData findSectorData;

            findSectorData.sector = sector;
            findSectorData.foundSector = FALSE;
            RpWorldForAllWorldSectors(listedWorld->world, WorldFindSector, &findSectorData);
            if (findSectorData.foundSector) {
                return listedWorld->world;
            }
        }
        cur = cur->next;
    }
    return NULL;
}

/* Renders the world sectors in the current camera's view frustum */
RpWorld *RpWorldRender(RpWorld *world) {
    RwCamera *camera = RwEngineInstance->curCamera;

    /* the sector render function ignores the callback data */
    RwCameraForAllSectorsInFrustum(camera, (RpWorldSectorCallBack)WorldSectorRender, world);
    return world;
}

/* Destroys a world: its list entry, sector meshes, materials, sectors and plugin data */
RwBool RpWorldDestroy(RpWorld *world) {
    _rpWorldUnregisterWorld(world);
    RpWorldLock(world);
    _rpMaterialListDeinitialize(&world->matList);
    if (world->object.privateFlags & rpWORLDSINGLEMALLOC) {
        if (world->rootSector != NULL) {
            _rpWorldSectorDeinstanceAll(world->rootSector);
        }
        _rwPluginRegistryDeInitObject(&worldTKList, world);
        RwFree(world);
    } else {
        if (world->rootSector != NULL) {
            _rpWorldSectorDestroyRecurse(world->rootSector);
        }
        _rwPluginRegistryDeInitObject(&worldTKList, world);
        RwFree(world);
    }
    return TRUE;
}

/* Sets the world sector render callback, or the default one for NULL */
RpWorld *RpWorldSetSectorRenderCallBack(RpWorld *world, RpWorldSectorCallBackRender fpCallBack) {
    if (fpCallBack == NULL) {
        fpCallBack = _rpSectorDefaultRenderCallBack;
    }
    world->renderCallBack = fpCallBack;
    return world;
}

/* Creates an empty world with one world sector filling its box */
RpWorld *RpWorldCreate(RwBBox *boundingBox) {
    RpWorld *world = RwMalloc(worldTKList.sizeOfStruct, rwMEMHINTDUR_EVENT | rwID_WORLD);
    RpWorldSector *worldSector;

    if (world == NULL) {
        RPWORLDERROR((E_RW_NOMEM, worldTKList.sizeOfStruct));
        return NULL;
    }
    RWOBJECTINITIALIZE(&world->object, rpWORLD, 0);
    _rpMaterialListInitialize(&world->matList);
    world->renderOrder = rpWORLDRENDERBACK2FRONT;
    world->flags = 0;

    worldSector = RwMalloc(sectorTKList.sizeOfStruct, rwMEMHINTDUR_EVENT | rwID_WORLD);
    if (worldSector == NULL) {
        /* the original reports the size of a pointer */
        RPWORLDERROR((E_RW_NOMEM, sizeof(RpWorldSector *)));
        RwFree(world);
        return NULL;
    }
    worldSector->type = rpWORLDSECTORTYPE;
    worldSector->repEntry = NULL;
    worldSector->mesh = NULL;
    rwLinkListInitialize(&worldSector->collAtomicsInWorldSector);
    rwLinkListInitialize(&worldSector->lightsInWorldSector);
    worldSector->numVertices = 0;
    worldSector->numTriangles = 0;
    worldSector->vertices = NULL;
    worldSector->triangles = NULL;
    worldSector->normals = NULL;
    memset(worldSector->texCoords, 0, sizeof(worldSector->texCoords));
    worldSector->preLitLum = NULL;
    worldSector->boundingBox.inf = boundingBox->inf;
    worldSector->boundingBox.sup = boundingBox->sup;
    worldSector->tightBoundingBox.inf = boundingBox->inf;
    worldSector->tightBoundingBox.sup = boundingBox->sup;
    worldSector->pipeline = NULL;

    world->rootSector = (RpSector *)worldSector;
    world->numTexCoordSets = 0;
    world->worldOrigin.x = world->worldOrigin.y = world->worldOrigin.z = 0.0f;
    world->boundingBox.inf = boundingBox->inf;
    world->boundingBox.sup = boundingBox->sup;
    rwLinkListInitialize(&world->clumpList);
    world->numClumpsInWorld = 0;
    world->currentClumpLink = &world->clumpList.link;
    rwLinkListInitialize(&world->lightList);
    rwLinkListInitialize(&world->directionalLightList);
    world->renderCallBack = _rpSectorDefaultRenderCallBack;
    world->pipeline = NULL;

    _rpWorldRegisterWorld(world, worldTKList.sizeOfStruct);
    _rwPluginRegistryInitObject(&worldTKList, world);
    _rwPluginRegistryInitObject(&sectorTKList, worldSector);
    if (RpWorldUnlock(world) == NULL) {
        RpWorldDestroy(world);
        return NULL;
    }
    return world;
}

/* Calls back for each material of a world until the callback returns NULL */
RpWorld *RpWorldForAllMaterials(RpWorld *world, RpMaterialCallBack callBack, void *data) {
    RwInt32 numMaterials = world->matList.numMaterials;
    RwInt32 i;

    for (i = 0; i < numMaterials; i++) {
        if (callBack(world->matList.materials[i], data) == NULL) {
            return world;
        }
    }
    return world;
}

/* Calls back for each world sector until the callback returns NULL */
RpWorld *RpWorldForAllWorldSectors(RpWorld *world, RpWorldSectorCallBack fpCallBack, void *pData) {
    RpSector *spSect = world->rootSector;
    RpSector *spaStack[rpWORLDMAXBSPDEPTH];
    RwInt32 nStack = 0;

    do {
        if (spSect->type < 0) {
            if (fpCallBack((RpWorldSector *)spSect, pData) == NULL) {
                return world;
            }
            spSect = spaStack[nStack--];
        } else {
            RpPlaneSector *pspPlane = (RpPlaneSector *)spSect;

            nStack++;
            spaStack[nStack] = pspPlane->rightSubTree;
            spSect = pspPlane->leftSubTree;
        }
    } while (nStack >= 0);
    return world;
}

/* plugin registration with worlds */
RwInt32 RpWorldRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                              RwPluginObjectConstructor constructCB,
                              RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB) {
    RwInt32 plug =
        _rwPluginRegistryAddPlugin(&worldTKList, size, pluginID, constructCB, destructCB, copyCB);

    return plug;
}

RwInt32 RpWorldRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                    RwPluginDataChunkWriteCallBack writeCB,
                                    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    RwInt32 plug =
        _rwPluginRegistryAddPluginStream(&worldTKList, pluginID, readCB, writeCB, getSizeCB);

    return plug;
}

/* Attaches the world plugins to the engine: TRUE on success */
RwBool RpWorldPluginAttach(void) {
    RwInt32 state = RwEngineRegisterPlugin(sizeof(RwFreeList *), rwID_MATERIALMODULE,
                                           _rpMaterialOpen, _rpMaterialClose);

    state |=
        RwEngineRegisterPlugin(sizeof(RpMeshGlobals), rwID_MESHMODULE, _rpMeshOpen, _rpMeshClose);
    state |= RwEngineRegisterPlugin(sizeof(void *), rwID_GEOMETRYMODULE, _rpGeometryOpen,
                                    _rpGeometryClose);
    state |= RwEngineRegisterPlugin(8, rwID_CLUMPMODULE, _rpClumpOpen, _rpClumpClose);
    state |= RwEngineRegisterPlugin(sizeof(void *), rwID_LIGHTMODULE, _rpLightOpen, _rpLightClose);
    state |= RwEngineRegisterPlugin(0, rwID_SECTORMODULE, _rpSectorOpen, _rpSectorClose);
    state |= RwEngineRegisterPlugin(sizeof(WorldGlobals), rwID_WORLDMODULE, WorldOpen, WorldClose);
    state |=
        RwEngineRegisterPlugin(0, rwID_BINWORLDMODULE, _rpBinaryWorldOpen, _rpBinaryWorldClose);
    if (state < 0) {
        return FALSE;
    }
    if (!_rpWorldObjRegisterExtensions()) {
        return FALSE;
    }
    if (!_rpClumpRegisterExtensions()) {
        return FALSE;
    }
    if (_rxWorldDevicePluginAttach()) {
        return TRUE;
    }
    return FALSE;
}
