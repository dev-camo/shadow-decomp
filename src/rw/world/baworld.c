/* RenderWare worlds: the world module, its list of worlds, rendering world sectors with their
 * atomics, sector bounding boxes, building and destroying sector meshes and sector trees, creating
 * and destroying worlds, iteration, plugin registration and attaching the world plugins. A debug
 * build of another GameCube game with this version of the library has these functions, except for
 * fn_8046066C, in baworld.c. */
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
    (RWPLUGINOFFSET(WorldGlobals, RwEngineInstance, lbl_805F1500.globalsOffset)->var)

RwPluginRegistry lbl_8056D898 = {sizeof(RpWorld), sizeof(RpWorld), 0, 0, NULL, NULL};

static RwFreeList lbl_805E1618; /* the world list free list */

static RwModuleInfo lbl_805F1500;

/* A world sector callback that stops at the sector searched for */
static RpWorldSector *fn_8045F374(RpWorldSector *sector, void *data) {
    rpWorldFindSectorData *findSectorData = data;

    if (findSectorData->sector == sector) {
        findSectorData->foundSector = TRUE;
        return NULL;
    }
    return sector;
}

/* Renders each atomic of a world sector that is visible and not yet rendered this frame.
 * The compiler expanded this function in fn_8045F390. A debug build of another GameCube game with
 * this version of the library has it as a function of its own, with this name and this
 * parameter. */
static inline void WorldSectorRenderAtomics(RpWorldSector *worldSector) {
    RwLLLink *cur = worldSector->collAtomicsInWorldSector.link.next;
    RwLLLink *end = &worldSector->collAtomicsInWorldSector.link;

    while (cur != end) {
        RpTie *tie = (RpTie *)cur;
        RpAtomic *atomic = tie->apAtom;

        if ((atomic->object.flags & rpATOMICRENDER) &&
            atomic->renderFrame != RwEngineInstance->renderFrame) {
            const RwSphere *atomicBoundingSphere = fn_804566D0(atomic);

            if (RwCameraFrustumTestSphere(RwEngineInstance->curCamera, atomicBoundingSphere)) {
                atomic->renderCallBack(atomic);
            }
            atomic->renderFrame = RwEngineInstance->renderFrame;
        }
        cur = cur->next;
    }
}

static RpWorldSector *fn_8045F390(RpWorldSector *sector) {
    if (fn_8045F2C8(sector) != NULL) {
        WorldSectorRenderAtomics(sector);
    }
    return sector;
}

/* Builds a world sector's mesh from its triangles, numbering the textures, rasters and
 * pipelines of their materials */
static RpWorld *fn_8045F458(RpWorld *world, RpBuildMesh *buildMesh, RpWorldSector *worldSector,
                            RpMaterial **matBase) {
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

            fn_8045C340(buildMesh, material, tri->vertIndex[0], tri->vertIndex[1],
                        tri->vertIndex[2], tri->matIndex, texIndex, rasIndex, pipIndex);
        }
        RwFree(textureArray);
        RwFree(rasterArray);
        RwFree(pipelineArray);
    }

    if (world->flags & rpWORLDTRISTRIP) {
        mesh = fn_8045F1FC(buildMesh, rpGEOMETRYTRISTRIP);
    } else {
        mesh = fn_8045F1FC(buildMesh, 0);
    }
    if (mesh != NULL) {
        worldSector->mesh = mesh;
    } else {
        fn_8045C26C(buildMesh);
        return NULL;
    }
    return world;
}

/* Destroys a sector tree whose sectors are part of the world's allocation */
void fn_8045F6E0(RpSector *sector) {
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
            fn_80460DF0(tie);
        }
        cur = worldSector->lightsInWorldSector.link.next;
        end = &worldSector->lightsInWorldSector.link;
        while (cur != end) {
            lightTie = (RpLightTie *)cur;
            cur = cur->next;
            fn_80460D80(lightTie);
        }
        _rwPluginRegistryDeInitObject(&lbl_8056D880, worldSector);
        if (worldSector->mesh != NULL) {
            fn_8045C2D4(worldSector->mesh);
            worldSector->mesh = NULL;
        }
        break;
    case rpSECTORTYPEEMPTY:
        break;
    default:
        planeSector = (RpPlaneSector *)sector;

        if (planeSector->leftSubTree != NULL) {
            fn_8045F6E0(planeSector->leftSubTree);
        }
        if (planeSector->rightSubTree != NULL) {
            fn_8045F6E0(planeSector->rightSubTree);
        }
        break;
    }
}

/* Destroys a sector tree whose sectors and their data are separate allocations */
void fn_8045F7D0(RpSector *sector) {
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
            fn_80460DF0(tie);
        }
        cur = worldSector->lightsInWorldSector.link.next;
        end = &worldSector->lightsInWorldSector.link;
        while (cur != end) {
            lightTie = (RpLightTie *)cur;
            cur = cur->next;
            fn_80460D80(lightTie);
        }
        _rwPluginRegistryDeInitObject(&lbl_8056D880, worldSector);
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
            fn_8045C2D4(worldSector->mesh);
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
            fn_8045F7D0(planeSector->leftSubTree);
        }
        planeSector->leftSubTree = NULL;
        if (planeSector->rightSubTree != NULL) {
            fn_8045F7D0(planeSector->rightSubTree);
        }
        planeSector->rightSubTree = NULL;
        RwFree(planeSector);
        break;
    }
}

/* engine plugin destructor */
static void *fn_8045F9E8(void *instance, RwInt32 offset, RwInt32 size) {
    if (WORLDGLOBAL(worldListFreeList) != NULL) {
        RwFreeListDestroy(WORLDGLOBAL(worldListFreeList));
        WORLDGLOBAL(worldListFreeList) = NULL;
    }
    fn_80462770();
    lbl_805F1500.numInstances--;
    return instance;
}

/* engine plugin constructor: the pipelines, the world list and its free list */
static void *fn_8045FA50(void *instance, RwInt32 offset, RwInt32 size) {
    lbl_805F1500.globalsOffset = offset;
    if (!fn_80462798()) {
        return NULL;
    }
    WORLDGLOBAL(worldListFreeList) = RwFreeListCreateAndPreallocateSpace(
        sizeof(RpListedWorld), 8, 4, 1, &lbl_805E1618, rwMEMHINTDUR_GLOBAL | rwID_WORLD);
    if (WORLDGLOBAL(worldListFreeList) == NULL) {
        return NULL;
    }
    rwLinkListInitialize(&WORLDGLOBAL(worldList));
    lbl_805F1500.numInstances++;
    return instance;
}

/* The default sector render callback: runs the sector's pipeline, or the world's, or the default
 * one */
RpWorldSector *fn_8045FB10(RpWorldSector *sector) {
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
RpWorld *fn_8045FBA4(RpWorld *world) {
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
void fn_8045FCFC(RpWorld *world, RwUInt32 memorySize) {
    RpListedWorld *listedWorld =
        RwFreeListAlloc(WORLDGLOBAL(worldListFreeList), rwMEMHINTDUR_GLOBAL | rwID_WORLDMODULE);

    if (listedWorld != NULL) {
        listedWorld->world = world;
        listedWorld->memorySize = memorySize;
        rwLinkListAddLLLink(&WORLDGLOBAL(worldList), &listedWorld->nextEl);
    }
}

/* Takes a world off the world list.
 * The compiler expanded this function and the next one in fn_8045FFA0. A debug build of another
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
                fn_8045C2D4(worldSector->mesh);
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
RpWorld *fn_8045FDB0(RpWorld *world) {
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
                RpBuildMesh *buildMesh = fn_8045C144(worldSector->numTriangles);

                if (buildMesh != NULL) {
                    world = fn_8045F458(world, buildMesh, worldSector, matBase);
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
RpWorld *fn_8045FEA0(const RpWorldSector *sector) {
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
            fn_804606F0(listedWorld->world, fn_8045F374, &findSectorData);
            if (findSectorData.foundSector) {
                return listedWorld->world;
            }
        }
        cur = cur->next;
    }
    return NULL;
}

/* Renders the world sectors in the current camera's view frustum */
RpWorld *fn_8045FF5C(RpWorld *world) {
    RwCamera *camera = RwEngineInstance->curCamera;

    /* the sector render function ignores the callback data */
    fn_804624E8(camera, (RpWorldSectorCallBack)fn_8045F390, world);
    return world;
}

/* Destroys a world: its list entry, sector meshes, materials, sectors and plugin data */
RwBool fn_8045FFA0(RpWorld *world) {
    _rpWorldUnregisterWorld(world);
    RpWorldLock(world);
    fn_8045B6F0(&world->matList);
    if (world->object.privateFlags & rpWORLDSINGLEMALLOC) {
        if (world->rootSector != NULL) {
            fn_8045F6E0(world->rootSector);
        }
        _rwPluginRegistryDeInitObject(&lbl_8056D898, world);
        RwFree(world);
    } else {
        if (world->rootSector != NULL) {
            fn_8045F7D0(world->rootSector);
        }
        _rwPluginRegistryDeInitObject(&lbl_8056D898, world);
        RwFree(world);
    }
    return TRUE;
}

/* Sets the world sector render callback, or the default one for NULL */
RpWorld *fn_80460120(RpWorld *world, RpWorldSectorCallBackRender fpCallBack) {
    if (fpCallBack == NULL) {
        fpCallBack = fn_8045FB10;
    }
    world->renderCallBack = fpCallBack;
    return world;
}

/* Creates an empty world with one world sector filling its box */
RpWorld *fn_80460138(RwBBox *boundingBox) {
    RpWorld *world = RwMalloc(lbl_8056D898.sizeOfStruct, rwMEMHINTDUR_EVENT | rwID_WORLD);
    RpWorldSector *worldSector;

    if (world == NULL) {
        RPWORLDERROR((E_RW_NOMEM, lbl_8056D898.sizeOfStruct));
        return NULL;
    }
    RWOBJECTINITIALIZE(&world->object, rpWORLD, 0);
    fn_8045B788(&world->matList);
    world->renderOrder = rpWORLDRENDERBACK2FRONT;
    world->flags = 0;

    worldSector = RwMalloc(lbl_8056D880.sizeOfStruct, rwMEMHINTDUR_EVENT | rwID_WORLD);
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
    world->renderCallBack = fn_8045FB10;
    world->pipeline = NULL;

    fn_8045FCFC(world, lbl_8056D898.sizeOfStruct);
    _rwPluginRegistryInitObject(&lbl_8056D898, world);
    _rwPluginRegistryInitObject(&lbl_8056D880, worldSector);
    if (fn_8045FDB0(world) == NULL) {
        fn_8045FFA0(world);
        return NULL;
    }
    return world;
}

/* Calls back for each material of a world until the callback returns NULL */
RpWorld *fn_8046066C(RpWorld *world, RpMaterialCallBack callBack, void *data) {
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
RpWorld *fn_804606F0(RpWorld *world, RpWorldSectorCallBack fpCallBack, void *pData) {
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
RwInt32 fn_80460790(RwInt32 size, RwUInt32 pluginID, RwPluginObjectConstructor constructCB,
                    RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB) {
    RwInt32 plug =
        _rwPluginRegistryAddPlugin(&lbl_8056D898, size, pluginID, constructCB, destructCB, copyCB);

    return plug;
}

RwInt32 fn_804607D0(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                    RwPluginDataChunkWriteCallBack writeCB,
                    RwPluginDataChunkGetSizeCallBack getSizeCB) {
    RwInt32 plug =
        _rwPluginRegistryAddPluginStream(&lbl_8056D898, pluginID, readCB, writeCB, getSizeCB);

    return plug;
}

/* Attaches the world plugins to the engine: TRUE on success */
RwBool fn_8046080C(void) {
    RwInt32 state =
        RwEngineRegisterPlugin(sizeof(RwFreeList *), rwID_MATERIALMODULE, fn_8045B048, fn_8045B0D8);

    state |=
        RwEngineRegisterPlugin(sizeof(RpMeshGlobals), rwID_MESHMODULE, fn_8045BFBC, fn_8045BF64);
    state |= RwEngineRegisterPlugin(sizeof(void *), rwID_GEOMETRYMODULE, fn_80458CF8, fn_80458D10);
    state |= RwEngineRegisterPlugin(8, rwID_CLUMPMODULE, fn_80456A50, fn_80456994);
    state |= RwEngineRegisterPlugin(sizeof(void *), rwID_LIGHTMODULE, fn_8045AE98, fn_8045AE20);
    state |= RwEngineRegisterPlugin(0, rwID_SECTORMODULE, fn_8045F2A0, fn_8045F2B4);
    state |=
        RwEngineRegisterPlugin(sizeof(WorldGlobals), rwID_WORLDMODULE, fn_8045FA50, fn_8045F9E8);
    state |= RwEngineRegisterPlugin(0, rwID_BINWORLDMODULE, fn_80455CF8, fn_80455CE4);
    if (state < 0) {
        return FALSE;
    }
    if (!fn_80461E20()) {
        return FALSE;
    }
    if (!fn_80456B48()) {
        return FALSE;
    }
    if (fn_8046318C()) {
        return TRUE;
    }
    return FALSE;
}
