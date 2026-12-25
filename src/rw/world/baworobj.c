/* RenderWare world objects: the world object module and its tie free lists, the world plugin
 * data of cameras, atomics, clumps and lights, tying atomics and lights to the world sectors they
 * touch, finding the sectors in a camera's view frustum, the binary mesh and native data stream
 * plugins, and adding objects to and removing them from worlds. */
#include "rw/rpworld.h"
#include <stddef.h>
#include "layout_check.h"

/* errors */
#define E_RW_ERROR16 0x80000016      /* an engine error code; its name is unknown */
#define E_RP_WORLD_CLUMPNOTINWORLD 4 /* the world plugin's error code (inferred) */

/* how many sectors a camera's frustum sector list grows by */
#define rpFRUSTUMSECTORGRANULARITY 50

/* light types with a position (rpLIGHTPOINT and up) */
#define rpLIGHTPOSITIONINGSTART 0x80

/* The world data of a camera */
typedef struct RpWorldCameraExt {
    /* 0x00 */ RpWorldSector **frustumSectors; /* the sectors in its view frustum */
    /* 0x04 */ RwInt32 space;                  /* of the frustum sector list */
    /* 0x08 */ RwInt32 position;               /* the number of sectors in it */
    /* 0x0C */ RpWorld *world;
    /* 0x10 */ RwCameraBeginUpdateFunc oldBeginUpdate;
    /* 0x14 */ RwCameraEndUpdateFunc oldEndUpdate;
    /* 0x18 */ RwObjectHasFrameSyncFunction oldSync;
} RpWorldCameraExt;
CHECK_SIZEOF(RpWorldCameraExt, 0x1C);

/* The world data of an atomic */
typedef struct RpWorldAtomicExt {
    /* 0x0 */ RpWorld *world;
    /* 0x4 */ RwObjectHasFrameSyncFunction oldSync;
} RpWorldAtomicExt;
CHECK_SIZEOF(RpWorldAtomicExt, 0x8);

/* The world data of a clump */
typedef struct RpWorldClumpExt {
    /* 0x0 */ RpWorld *world;
    /* the module's field_0x8 when the clump is created or added */
    /* 0x4 */ RwUInt32 clumpsInFrustumID;
} RpWorldClumpExt;
CHECK_SIZEOF(RpWorldClumpExt, 0x8);

/* The world data of a light */
typedef struct RpWorldLightExt {
    /* 0x0 */ RpWorld *world;
    /* 0x4 */ RwObjectHasFrameSyncFunction oldSync;
} RpWorldLightExt;
CHECK_SIZEOF(RpWorldLightExt, 0x8);

/* The world object module's globals in the engine (0xC bytes) */
typedef struct WorldObjGlobals {
    /* 0x0 */ RwFreeList *tieFreeList;
    /* 0x4 */ RwFreeList *lightTieFreeList;
    /* 0x8 */ RwInt32 field_0x8;
} WorldObjGlobals;
CHECK_SIZEOF(WorldObjGlobals, 0xC);

#define WORLDOBJGLOBAL(var)                                                                        \
    (RWPLUGINOFFSET(WorldObjGlobals, RwEngineInstance, worldObjModule.globalsOffset)->var)

#define CAMERAEXT(camera) RWPLUGINOFFSET(RpWorldCameraExt, camera, cameraExtOffset)
#define ATOMICEXT(atomic) RWPLUGINOFFSET(RpWorldAtomicExt, atomic, atomicExtOffset)
#define CLUMPEXT(clump) RWPLUGINOFFSET(RpWorldClumpExt, clump, clumpExtOffset)
#define LIGHTEXT(light) RWPLUGINOFFSET(RpWorldLightExt, light, lightExtOffset)

/* The tie of a link in a light's sector list */
#define LIGHTTIEFROMLINK(link)                                                                     \
    ((RpLightTie *)((RwUInt8 *)(link) - offsetof(RpLightTie, WorldSectorInLight)))

/* Unlinks a tie from its sector and atomic and frees it */
#define TIEDESTROY(tie)                                                                            \
    do {                                                                                           \
        rwLinkListRemoveLLLink(&(tie)->lWorldSectorInAtomic);                                      \
        rwLinkListRemoveLLLink(&(tie)->lAtomicInWorldSector);                                      \
        RwFreeListFree(WORLDOBJGLOBAL(tieFreeList), (tie));                                        \
    } while (0)

/* Unlinks a light tie from its sector and light and frees it */
#define LIGHTTIEDESTROY(tie)                                                                       \
    do {                                                                                           \
        rwLinkListRemoveLLLink(&(tie)->WorldSectorInLight);                                        \
        rwLinkListRemoveLLLink(&(tie)->lightInWorldSector);                                        \
        RwFreeListFree(WORLDOBJGLOBAL(lightTieFreeList), (tie));                                   \
    } while (0)

static RwInt32 cameraExtOffset = 0; /* camera plugin offset */
static RwInt32 atomicExtOffset = 0; /* atomic plugin offset */
static RwInt32 clumpExtOffset = 0;  /* clump plugin offset */
static RwInt32 lightExtOffset = 0;  /* light plugin offset */

static RwModuleInfo worldObjModule;

static RwFreeList _rpTieFreeList;
static RwFreeList _rpLightTieFreeList;

static RwInt32 _rpTieFreeListBlockSize = 256;     /* tie free list entries per block */
static RwInt32 _rpTieFreeListPreallocBlocks = 1;  /* tie free list blocks to preallocate */
static RwInt32 _rpLightTieFreeListBlockSize = 32; /* light tie free list entries per block */
/* light tie free list blocks to preallocate */
static RwInt32 _rpLightTieFreeListPreallocBlocks = 1;

/* engine plugin constructor: the tie free lists */
static void *WorldObjectOpen(void *instance, RwInt32 offset, RwInt32 size) {
    worldObjModule.globalsOffset = offset;
    WORLDOBJGLOBAL(tieFreeList) = RwFreeListCreateAndPreallocateSpace(
        sizeof(RpTie), _rpTieFreeListBlockSize, 4, _rpTieFreeListPreallocBlocks, &_rpTieFreeList,
        rwMEMHINTDUR_GLOBAL | rwID_WORLDMODULE);
    if (WORLDOBJGLOBAL(tieFreeList) == NULL) {
        return NULL;
    }
    WORLDOBJGLOBAL(lightTieFreeList) = RwFreeListCreateAndPreallocateSpace(
        sizeof(RpLightTie), _rpLightTieFreeListBlockSize, 4, _rpLightTieFreeListPreallocBlocks,
        &_rpLightTieFreeList, rwMEMHINTDUR_GLOBAL | rwID_WORLDMODULE);
    if (WORLDOBJGLOBAL(lightTieFreeList) == NULL) {
        RwFreeListDestroy(WORLDOBJGLOBAL(tieFreeList));
        WORLDOBJGLOBAL(tieFreeList) = NULL;
        return NULL;
    }
    RwEngineInstance->renderFrame = 1;
    WORLDOBJGLOBAL(field_0x8) = 0;
    worldObjModule.numInstances++;
    return instance;
}

/* engine plugin destructor */
static void *WorldObjectClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (WORLDOBJGLOBAL(lightTieFreeList) != NULL) {
        RwFreeListDestroy(WORLDOBJGLOBAL(lightTieFreeList));
        WORLDOBJGLOBAL(lightTieFreeList) = NULL;
    }
    if (WORLDOBJGLOBAL(tieFreeList) != NULL) {
        RwFreeListDestroy(WORLDOBJGLOBAL(tieFreeList));
        WORLDOBJGLOBAL(tieFreeList) = NULL;
    }
    worldObjModule.numInstances--;
    return instance;
}

/* Frees a camera's list of the sectors in its view frustum */
static RwBool SectorsInFrustumDeinitialise(RpWorldCameraExt *cameraExt) {
    if (cameraExt->frustumSectors != NULL) {
        RwFree(cameraExt->frustumSectors);
    }
    cameraExt->frustumSectors = NULL;
    cameraExt->space = 0;
    cameraExt->position = 0;
    return TRUE;
}

/* Makes room for more sectors in a camera's frustum sector list */
static RwBool SectorsInFrustumAddSpace(RpWorldCameraExt *cameraExt, RwInt32 nNum) {
    RpWorldSector **newFrustumSectors;
    RwInt32 memSize = (cameraExt->space + nNum) * sizeof(RpWorldSector *);

    if (cameraExt->frustumSectors != NULL) {
        newFrustumSectors =
            RwRealloc(cameraExt->frustumSectors, memSize,
                      rwMEMHINTDUR_EVENT | rwID_WORLDMODULE | rwMEMHINTFLAG_RESIZABLE);
    } else {
        newFrustumSectors =
            RwMalloc(memSize, rwMEMHINTDUR_EVENT | rwID_WORLDMODULE | rwMEMHINTFLAG_RESIZABLE);
    }
    if (newFrustumSectors != NULL) {
        cameraExt->frustumSectors = newFrustumSectors;
        cameraExt->space += nNum;
        return TRUE;
    }
    RPWORLDERROR((E_RW_NOMEM, memSize));
    return FALSE;
}

/* A camera's begin update: makes its world current and starts a render frame */
static RwCamera *WorldCameraBeginUpdate(RwCamera *camera) {
    RpWorldCameraExt *cameraExt = CAMERAEXT(camera);

    RwEngineInstance->curWorld = cameraExt->world;
    RwEngineInstance->renderFrame++;
    return cameraExt->oldBeginUpdate(camera);
}

/* A camera's end update */
static RwCamera *WorldCameraEndUpdate(RwCamera *camera) {
    RpWorldCameraExt *cameraExt = CAMERAEXT(camera);

    RwEngineInstance->curWorld = NULL;
    return cameraExt->oldEndUpdate(camera);
}

static RpWorld *WorldSyncCamera(RpWorld *world, RwCamera *camera);

/* A camera's frame sync: finds the sectors in its view frustum */
static RwObjectHasFrame *WorldCameraSync(RwObjectHasFrame *object) {
    RpWorldCameraExt *cameraExt = CAMERAEXT(object);

    if (cameraExt->oldSync(object) != NULL) {
        RwCamera *camera = (RwCamera *)object;
        RpWorld *world = cameraExt->world;

        if (world != NULL) {
            RwBool (*HintRenderF2BFunc)(void *out, void *inOut, RwInt32 numIn) =
                RwEngineInstance->stdFunc[rwSTANDARDHINTRENDERF2B];

            WorldSyncCamera(world, camera);
            HintRenderF2BFunc(NULL, NULL, world->renderOrder == rpWORLDRENDERFRONT2BACK);
        }
        return object;
    }
    return NULL;
}

/* camera plugin constructor: hooks the camera's updates and sync */
static void *WorldInitCameraExt(void *object, RwInt32 offset, RwInt32 size) {
    RpWorldCameraExt *cameraExt = CAMERAEXT(object);
    RwCamera *camera = object;

    cameraExt->frustumSectors = NULL;
    cameraExt->space = 0;
    cameraExt->position = 0;
    cameraExt->oldBeginUpdate = camera->beginUpdate;
    cameraExt->oldEndUpdate = camera->endUpdate;
    cameraExt->oldSync = camera->object.sync;
    camera->object.sync = WorldCameraSync;
    camera->beginUpdate = WorldCameraBeginUpdate;
    camera->endUpdate = WorldCameraEndUpdate;
    cameraExt->world = NULL;
    return object;
}

/* camera plugin copy: the copy joins the original's world */
static void *WorldCopyCameraExt(void *dstObject, const void *srcObject, RwInt32 offset,
                                RwInt32 size) {
    RpWorldCameraExt *dstCameraExt = CAMERAEXT(dstObject);
    const RpWorldCameraExt *srcCameraExt = CAMERAEXT(srcObject);

    dstCameraExt->frustumSectors = NULL;
    dstCameraExt->space = 0;
    dstCameraExt->position = 0;
    if (srcCameraExt->world != NULL) {
        RpWorldAddCamera(srcCameraExt->world, dstObject);
    }
    return dstObject;
}

/* camera plugin destructor: restores the camera's updates and sync */
static void *WorldDeInitCameraExt(void *object, RwInt32 offset, RwInt32 size) {
    RpWorldCameraExt *cameraExt = CAMERAEXT(object);
    RwCamera *camera = object;

    SectorsInFrustumDeinitialise(cameraExt);
    camera->beginUpdate = cameraExt->oldBeginUpdate;
    camera->endUpdate = cameraExt->oldEndUpdate;
    camera->object.sync = cameraExt->oldSync;
    return object;
}

RwBool _rpLightTieDestroy(RpLightTie *tie) {
    LIGHTTIEDESTROY(tie);
    return TRUE;
}

RwBool _rpTieDestroy(RpTie *tie) {
    if (tie->apAtom != NULL && tie->worldSector != NULL) {
        TIEDESTROY(tie);
    }
    return TRUE;
}

/* Removes an atomic's ties to world sectors */
static void AtomicDestroyTies(RpAtomic *atomic) {
    RwLLLink *cur = atomic->llWorldSectorsInAtomic.link.next;
    RwLLLink *end = &atomic->llWorldSectorsInAtomic.link;

    while (cur != end) {
        RpTie *tie = TIEFROMATOMICLINK(cur);

        cur = cur->next;
        if (tie->apAtom != NULL && tie->worldSector != NULL) {
            TIEDESTROY(tie);
        }
    }
}

/* Ties an atomic to each world sector its bounding sphere's box meets */
static void WorldAttachAtomicSphere(RpWorld *world, RpAtomic *atomic) {
    RpSector *spSect;
    RpSector *spaStack[rpWORLDMAXBSPDEPTH];
    RwInt32 nStack = 0;
    RwV3d inf;
    RwV3d sup;
    const RwSphere *worldSphere = RpAtomicGetWorldBoundingSphere(atomic);

    inf = worldSphere->center;
    sup = worldSphere->center;
    inf.x -= worldSphere->radius;
    inf.y -= worldSphere->radius;
    inf.z -= worldSphere->radius;
    sup.x += worldSphere->radius;
    sup.y += worldSphere->radius;
    sup.z += worldSphere->radius;
    spSect = world->rootSector;

    do {
        if (spSect->type < 0) {
            RpTie *tie =
                RwFreeListAlloc(WORLDOBJGLOBAL(tieFreeList), rwMEMHINTDUR_EVENT | rwID_WORLDMODULE);

            tie->worldSector = (RpWorldSector *)spSect;
            tie->apAtom = atomic;
            rwLinkListAddLLLink(&((RpWorldSector *)spSect)->collAtomicsInWorldSector,
                                &tie->lAtomicInWorldSector);
            rwLinkListAddLLLink(&atomic->llWorldSectorsInAtomic, &tie->lWorldSectorInAtomic);
            spSect = spaStack[nStack--];
        } else {
            RpPlaneSector *pspPlane = (RpPlaneSector *)spSect;

            if (GETCOORD(inf, pspPlane->type) < pspPlane->leftValue) {
                spSect = pspPlane->leftSubTree;
                if (pspPlane->rightValue < GETCOORD(sup, pspPlane->type)) {
                    spaStack[++nStack] = pspPlane->rightSubTree;
                }
            } else if (pspPlane->rightValue < GETCOORD(sup, pspPlane->type)) {
                spSect = pspPlane->rightSubTree;
            } else {
                spSect = spaStack[nStack--];
            }
        }
    } while (nStack >= 0);
}

/* An atomic's frame sync: reties it to the sectors it meets */
static RwObjectHasFrame *WorldAtomicSync(RwObjectHasFrame *type) {
    RpAtomic *atomic = (RpAtomic *)type;
    RpWorldAtomicExt *atomicExt = ATOMICEXT(atomic);

    if (atomicExt->oldSync(type) != NULL) {
        RpWorld *world = atomicExt->world;

        if (world != NULL) {
            AtomicDestroyTies(atomic);
            WorldAttachAtomicSphere(world, atomic);
        }
        return type;
    }
    return NULL;
}

/* atomic plugin constructor: hooks the atomic's sync */
static void *WorldInitAtomicExt(void *object, RwInt32 offset, RwInt32 size) {
    RpWorldAtomicExt *atomicExt = ATOMICEXT(object);
    RpAtomic *atomic = object;

    atomicExt->world = NULL;
    atomic->renderFrame = RwEngineInstance->renderFrame - 1;
    atomicExt->oldSync = atomic->object.sync;
    atomic->object.sync = WorldAtomicSync;
    return object;
}

/* atomic plugin copy: nothing to copy */
static void *WorldCopyAtomicExt(void *dstObject, const void *srcObject, RwInt32 offset,
                                RwInt32 size) {
    return dstObject;
}

/* atomic plugin destructor: unties the atomic and restores its sync */
static void *WorldDeInitAtomicExt(void *object, RwInt32 offset, RwInt32 size) {
    RpWorldAtomicExt *atomicExt = ATOMICEXT(object);
    RpAtomic *atomic = object;

    AtomicDestroyTies(atomic);
    atomic->object.sync = atomicExt->oldSync;
    return object;
}

/* clump plugin constructor */
static void *WorldInitClumpExt(void *object, RwInt32 offset, RwInt32 size) {
    RpWorldClumpExt *clumpExt = CLUMPEXT(object);

    clumpExt->world = NULL;
    clumpExt->clumpsInFrustumID = WORLDOBJGLOBAL(field_0x8);
    return object;
}

/* clump plugin copy: the copy joins the original's world */
static void *WorldCopyClumpExt(void *dstObject, const void *srcObject, RwInt32 offset,
                               RwInt32 size) {
    const RpWorldClumpExt *srcClumpExt = CLUMPEXT(srcObject);

    if (srcClumpExt->world != NULL) {
        RpWorldAddClump(srcClumpExt->world, dstObject);
    }
    return dstObject;
}

/* clump plugin destructor: nothing to release */
static void *WorldDeInitClumpExt(void *object, RwInt32 offset, RwInt32 size) {
    return object;
}

/* Removes a light's ties to world sectors */
static void LightDestroyTies(RpLight *light) {
    RwLLLink *cur = light->WorldSectorsInLight.link.next;
    RwLLLink *end = &light->WorldSectorsInLight.link;

    while (cur != end) {
        RpLightTie *tie = LIGHTTIEFROMLINK(cur);

        cur = cur->next;
        LIGHTTIEDESTROY(tie);
    }
}

/* A light's frame sync: reties a positioned light to the sectors its sphere's box meets */
static RwObjectHasFrame *WorldLightSync(RwObjectHasFrame *object) {
    RpLight *light = (RpLight *)object;
    RpWorldLightExt *lightExt = LIGHTEXT(light);

    if (lightExt->oldSync(object) != NULL) {
        RpWorld *world;
        RwFrame *lightFrame;
        RpLightType type = RpLightGetType(light);

        if (type < rpLIGHTPOSITIONINGSTART) {
            return object;
        }
        world = lightExt->world;
        lightFrame = light->object.object.parent;
        if (world != NULL && lightFrame != NULL) {
            RpSector *sect;
            RpSector *spaStack[rpWORLDMAXBSPDEPTH];
            RwInt32 nStack = 0;
            RwV3d inf;
            RwV3d sup;
            RwReal radius = light->radius;

            LightDestroyTies(light);
            sup = inf = RwFrameGetLTM(lightFrame)->pos;
            sup.x += radius;
            sup.y += radius;
            sup.z += radius;
            inf.x -= radius;
            inf.y -= radius;
            inf.z -= radius;
            sect = world->rootSector;

            do {
                if (sect->type < 0) {
                    RpLightTie *tie = RwFreeListAlloc(WORLDOBJGLOBAL(lightTieFreeList),
                                                      rwMEMHINTDUR_EVENT | rwID_WORLDMODULE);

                    tie->sect = (RpWorldSector *)sect;
                    tie->light = light;
                    rwLinkListAddLLLink(&((RpWorldSector *)sect)->lightsInWorldSector,
                                        &tie->lightInWorldSector);
                    rwLinkListAddLLLink(&light->WorldSectorsInLight, &tie->WorldSectorInLight);
                    sect = spaStack[nStack--];
                } else {
                    RpPlaneSector *pspPlane = (RpPlaneSector *)sect;

                    if (GETCOORD(inf, pspPlane->type) < pspPlane->leftValue) {
                        sect = pspPlane->leftSubTree;
                        if (pspPlane->rightValue < GETCOORD(sup, pspPlane->type)) {
                            spaStack[++nStack] = pspPlane->rightSubTree;
                        }
                    } else if (pspPlane->rightValue < GETCOORD(sup, pspPlane->type)) {
                        sect = pspPlane->rightSubTree;
                    } else {
                        sect = spaStack[nStack--];
                    }
                }
            } while (nStack >= 0);
        }
    } else {
        RPWORLDERROR((E_RW_ERROR16));
    }
    return object;
}

/* light plugin constructor: hooks the light's sync */
static void *WorldInitLightExt(void *object, RwInt32 offset, RwInt32 size) {
    RpLight *light = object;
    RpWorldLightExt *lightExt = LIGHTEXT(light);

    lightExt->world = NULL;
    lightExt->oldSync = light->object.sync;
    light->object.sync = WorldLightSync;
    return object;
}

/* light plugin copy: the copy joins the original's world */
static void *WorldCopyLightExt(void *dstObject, const void *srcObject, RwInt32 offset,
                               RwInt32 size) {
    const RpWorldLightExt *srcLightExt = LIGHTEXT(srcObject);

    if (srcLightExt->world != NULL) {
        RpWorldAddLight(srcLightExt->world, dstObject);
    }
    return dstObject;
}

/* light plugin destructor: unties the light */
static void *WorldDeInitLightExt(void *object, RwInt32 offset, RwInt32 size) {
    RpLight *light = object;

    LightDestroyTies(light);
    return object;
}

/* Collects the world sectors in a camera's view frustum, nearer or farther first by the world's
 * render order */
static RpWorld *WorldSyncCamera(RpWorld *world, RwCamera *camera) {
    RpSector *spaStack[rpWORLDMAXBSPDEPTH];
    RpSector *spSect;
    RwV3d vViewPoint;
    RwV3d inf;
    RwV3d sup;
    const RwFrustumPlane *plpPlanes;
    RpWorldCameraExt *cameraExt;
    RwBool goBackToFront;
    RwInt32 nStack = 0;
    RwInt32 position = 0;

    cameraExt = CAMERAEXT(camera);
    vViewPoint = RwFrameGetLTM(RwCameraGetFrame(camera))->pos;
    inf = camera->frustumBoundBox.inf;
    sup = camera->frustumBoundBox.sup;
    plpPlanes = camera->frustumPlanes;
    goBackToFront = world->renderOrder == rpWORLDRENDERBACK2FRONT;

    spSect = cameraExt->world->rootSector;
    do {
        RwInt32 isAtomic = spSect->type;

        if (isAtomic < 0) {
            RwBool outside;
            RwInt32 i;
            RpWorldSector *worldSector = (RpWorldSector *)spSect;
            /* The box's two corners, indexed by each plane's closestX/Y/Z */
            const RwV3d *const base = (const RwV3d *)&worldSector->boundingBox;

            for (i = 0; i < 6; i++) {
                RwV3d vCorner;
                RwSplitBits sbSide;

                vCorner.x = base[plpPlanes[i].closestX].x;
                vCorner.y = base[plpPlanes[i].closestY].y;
                vCorner.z = base[plpPlanes[i].closestZ].z;
                sbSide.nReal = RwV3dDotProduct(&vCorner, &plpPlanes[i].plane.normal) -
                               plpPlanes[i].plane.distance;

                outside = sbSide.nInt > 0;
                if (outside) {
                    break;
                }
            }
            if (!outside) {
                if (position >= cameraExt->space) {
                    if (!SectorsInFrustumAddSpace(cameraExt, rpFRUSTUMSECTORGRANULARITY)) {
                        cameraExt->position = position;
                        return world;
                    }
                }
                cameraExt->frustumSectors[position++] = worldSector;
            }
            spSect = spaStack[nStack--];
        } else {
            RpPlaneSector *pspPlane = (RpPlaneSector *)spSect;
            RwSplitBits sbLeft;
            RwSplitBits sbRight;

            sbLeft.nReal = GETCOORD(inf, isAtomic) - pspPlane->leftValue;
            sbRight.nReal = pspPlane->rightValue - GETCOORD(sup, isAtomic);

            if (sbLeft.nInt < 0 && sbRight.nInt < 0) {
                /* the frustum meets both sides: the camera's side first, or last */
                RwBool viewPointIsHigher = GETCOORD(vViewPoint, isAtomic) > pspPlane->value;

                if ((goBackToFront && viewPointIsHigher) ||
                    (!goBackToFront && !viewPointIsHigher)) {
                    spSect = pspPlane->leftSubTree;
                    spaStack[++nStack] = pspPlane->rightSubTree;
                } else {
                    spSect = pspPlane->rightSubTree;
                    spaStack[++nStack] = pspPlane->leftSubTree;
                }
            } else {
                /* the frustum is on one side */
                spSect = sbLeft.nInt < 0 ? pspPlane->leftSubTree : pspPlane->rightSubTree;
            }
        }
    } while (nStack >= 0);
    cameraExt->position = position;
    return world;
}

/* Clump object callbacks that add an object to a world, or remove it from one */
static RpAtomic *WorldAddClumpAtomic(RpAtomic *atomic, void *data) {
    RpWorldAddAtomic(data, atomic);
    return atomic;
}

static RpAtomic *WorldRemoveClumpAtomic(RpAtomic *atomic, void *data) {
    RpWorld *const world = (RpWorld *)data;
    RpWorldAtomicExt *atomicExt = ATOMICEXT(atomic);

    if (atomicExt != NULL && world == atomicExt->world) {
        RpWorldRemoveAtomic(world, atomic);
    }
    return atomic;
}

static RpLight *WorldAddClumpLight(RpLight *light, void *data) {
    RpWorldAddLight(data, light);
    return light;
}

static RpLight *WorldRemoveClumpLight(RpLight *light, void *data) {
    RpWorld *const world = (RpWorld *)data;
    RpWorldLightExt *lightExt = LIGHTEXT(light);

    if (lightExt != NULL && world == lightExt->world) {
        RpWorldRemoveLight(world, light);
    }
    return light;
}

static RwCamera *WorldAddClumpCamera(RwCamera *camera, void *data) {
    RpWorldAddCamera(data, camera);
    return camera;
}

static RwCamera *WorldRemoveClumpCamera(RwCamera *camera, void *data) {
    RpWorld *const world = (RpWorld *)data;
    RpWorldCameraExt *cameraExt = CAMERAEXT(camera);

    if (cameraExt != NULL && world == cameraExt->world) {
        RpWorldRemoveCamera(world, camera);
    }
    return camera;
}

/* binary mesh stream plugin of geometries */
static RwStream *writeGeometryMesh(RwStream *stream, RwInt32 length, const void *object,
                                   RwInt32 offset, RwInt32 size) {
    const RpGeometry *geometry = object;

    return _rpMeshWrite(geometry->mesh, geometry, stream, &geometry->matList);
}

static RwStream *readGeometryMesh(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                                  RwInt32 size) {
    RpGeometry *geometry = object;

    geometry->mesh = _rpMeshRead(stream, geometry, &geometry->matList);
    if (geometry->mesh != NULL) {
        return stream;
    }
    return NULL;
}

static RwInt32 sizeGeometryMesh(const void *object, RwInt32 offset, RwInt32 size) {
    const RpGeometry *geometry = object;

    return _rpMeshSize(geometry->mesh, geometry);
}

/* native data stream plugin of geometries */
static RwStream *writeGeometryNative(RwStream *stream, RwInt32 length, const void *object,
                                     RwInt32 offset, RwInt32 size) {
    const RpGeometry *geometry = (const RpGeometry *)object;

    return _rpGeometryNativeWrite(stream, geometry);
}

static RwStream *readGeometryNative(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                                    RwInt32 size) {
    RpGeometry *geometry = (RpGeometry *)object;

    if (_rpGeometryNativeRead(stream, geometry) != NULL) {
        return stream;
    }
    return NULL;
}

static RwInt32 sizeGeometryNative(const void *object, RwInt32 offset, RwInt32 size) {
    const RpGeometry *geometry = (const RpGeometry *)object;

    return _rpGeometryNativeSize(geometry);
}

/* native data stream plugin of world sectors */
static RwStream *writeWorldSectorNative(RwStream *stream, RwInt32 length, const void *object,
                                        RwInt32 offset, RwInt32 size) {
    const RpWorldSector *sector = (const RpWorldSector *)object;

    return _rpWorldSectorNativeWrite(stream, sector);
}

static RwStream *readWorldSectorNative(RwStream *stream, RwInt32 length, void *object,
                                       RwInt32 offset, RwInt32 size) {
    RpWorldSector *sector = (RpWorldSector *)object;

    if (_rpWorldSectorNativeRead(stream, sector) != NULL) {
        return stream;
    }
    return NULL;
}

static RwInt32 sizeWorldSectorNative(const void *object, RwInt32 offset, RwInt32 size) {
    const RpWorldSector *sector = (const RpWorldSector *)object;

    return _rpWorldSectorNativeSize(sector);
}

/* binary mesh stream plugin of world sectors */
static RwStream *writeSectorMesh(RwStream *stream, RwInt32 length, const void *object,
                                 RwInt32 offset, RwInt32 size) {
    const RpWorldSector *sector = object;
    RpWorld *world = RpWorldSectorGetWorld(sector);

    return _rpMeshWrite(sector->mesh, world, stream, &world->matList);
}

static RwStream *readSectorMesh(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                                RwInt32 size) {
    RpWorldSector *sector = object;
    RpWorld *world = RpWorldSectorGetWorld(sector);

    sector->mesh = _rpMeshRead(stream, world, &world->matList);
    if (sector->mesh != NULL) {
        return stream;
    }
    return NULL;
}

static RwInt32 sizeSectorMesh(const void *object, RwInt32 offset, RwInt32 size) {
    const RpWorldSector *sector = object;

    return _rpMeshSize(sector->mesh, RpWorldSectorGetWorld(sector));
}

/* Attaches the world object plugins to the engine and objects: TRUE on success */
RwBool _rpWorldObjRegisterExtensions(void) {
    RwInt32 status = RwEngineRegisterPlugin(sizeof(WorldObjGlobals), rwID_WORLDOBJMODULE,
                                            WorldObjectOpen, WorldObjectClose);

    cameraExtOffset =
        RwCameraRegisterPlugin(sizeof(RpWorldCameraExt), rwID_WORLDOBJMODULE, WorldInitCameraExt,
                               WorldDeInitCameraExt, WorldCopyCameraExt);
    status |= cameraExtOffset;
    atomicExtOffset =
        RpAtomicRegisterPlugin(sizeof(RpWorldAtomicExt), rwID_WORLDOBJMODULE, WorldInitAtomicExt,
                               WorldDeInitAtomicExt, WorldCopyAtomicExt);
    status |= atomicExtOffset;
    clumpExtOffset =
        RpClumpRegisterPlugin(sizeof(RpWorldClumpExt), rwID_WORLDOBJMODULE, WorldInitClumpExt,
                              WorldDeInitClumpExt, WorldCopyClumpExt);
    status |= clumpExtOffset;
    lightExtOffset =
        RpLightRegisterPlugin(sizeof(RpWorldLightExt), rwID_WORLDOBJMODULE, WorldInitLightExt,
                              WorldDeInitLightExt, WorldCopyLightExt);
    status |= lightExtOffset;
    status |= RpGeometryRegisterPlugin(0, rwID_BINMESHPLUGIN, NULL, NULL, NULL);
    status |= RpWorldSectorRegisterPlugin(0, rwID_BINMESHPLUGIN, NULL, NULL, NULL);
    status |= RpGeometryRegisterPluginStream(rwID_BINMESHPLUGIN, readGeometryMesh,
                                             writeGeometryMesh, sizeGeometryMesh);
    status |= RpWorldSectorRegisterPluginStream(rwID_BINMESHPLUGIN, readSectorMesh, writeSectorMesh,
                                                sizeSectorMesh);
    status |= RpGeometryRegisterPlugin(0, rwID_NATIVEDATAPLUGIN, NULL, NULL, NULL);
    status |= RpWorldSectorRegisterPlugin(0, rwID_NATIVEDATAPLUGIN, NULL, NULL, NULL);
    status |= RpGeometryRegisterPluginStream(rwID_NATIVEDATAPLUGIN, readGeometryNative,
                                             writeGeometryNative, sizeGeometryNative);
    status |= RpWorldSectorRegisterPluginStream(rwID_NATIVEDATAPLUGIN, readWorldSectorNative,
                                                writeWorldSectorNative, sizeWorldSectorNative);
    status |= RpAtomicRegisterPlugin(0, rwID_RIGHTTORENDER, NULL, NULL, NULL);
    status |= RpAtomicRegisterPluginStream(rwID_RIGHTTORENDER, _rpReadAtomicRights,
                                           _rpWriteAtomicRights, _rpSizeAtomicRights);
    status |= RpWorldRegisterPlugin(0, rwID_RIGHTTORENDER, NULL, NULL, NULL);
    status |= RpWorldRegisterPluginStream(rwID_RIGHTTORENDER, _rpReadWorldRights,
                                          _rpWriteWorldRights, _rpSizeWorldRights);
    status |= RpWorldSectorRegisterPlugin(0, rwID_RIGHTTORENDER, NULL, NULL, NULL);
    status |= RpWorldSectorRegisterPluginStream(rwID_RIGHTTORENDER, _rpReadSectRights,
                                                _rpWriteSectRights, _rpSizeSectRights);
    status |= RpMaterialRegisterPlugin(0, rwID_RIGHTTORENDER, NULL, NULL, NULL);
    status |= RpMaterialRegisterPluginStream(rwID_RIGHTTORENDER, _rpReadMaterialRights,
                                             _rpWriteMaterialRights, _rpSizeMaterialRights);
    if (status < 0) {
        return FALSE;
    }
    return _rpWorldPipeAttach() != FALSE;
}

/* Adds a camera to a world */
RpWorld *RpWorldAddCamera(RpWorld *world, RwCamera *camera) {
    RwFrame *frame = RwCameraGetFrame(camera);
    RpWorldCameraExt *cameraExt = CAMERAEXT(camera);

    if (frame != NULL) {
        RwFrameUpdateObjects(frame);
    }
    cameraExt->world = world;
    return world;
}

/* Removes a camera from its world */
RpWorld *RpWorldRemoveCamera(RpWorld *world, RwCamera *camera) {
    RpWorldCameraExt *cameraExt = CAMERAEXT(camera);

    if (cameraExt->world != NULL) {
        cameraExt->world = NULL;
        cameraExt->position = 0;
        return world;
    }
    return NULL;
}

/* The world a camera is in */
RpWorld *RwCameraGetWorld(const RwCamera *camera) {
    const RpWorldCameraExt *cameraExt = CAMERAEXT(camera);

    return cameraExt->world;
}

/* Adds an atomic to a world */
RpWorld *RpWorldAddAtomic(RpWorld *world, RpAtomic *atomic) {
    RwFrame *frame = atomic->object.object.parent;
    RpWorldAtomicExt *atomicExt = ATOMICEXT(atomic);

    if (frame != NULL) {
        RwFrameUpdateObjects(frame);
    }
    atomicExt->world = world;
    return world;
}

/* Removes an atomic from its world */
RpWorld *RpWorldRemoveAtomic(RpWorld *world, RpAtomic *atomic) {
    RpWorldAtomicExt *atomicExt = ATOMICEXT(atomic);

    if (atomic->repEntry != NULL) {
        RwResourcesFreeResEntry(atomic->repEntry);
    }
    AtomicDestroyTies(atomic);
    atomicExt->world = NULL;
    return world;
}

/* The world an atomic is in */
RpWorld *RpAtomicGetWorld(const RpAtomic *atomic) {
    const RpWorldAtomicExt *atomicExt = ATOMICEXT(atomic);

    return atomicExt->world;
}

/* Adds a clump and its atomics, lights and cameras to a world */
RpWorld *RpWorldAddClump(RpWorld *world, RpClump *clump) {
    RpWorldClumpExt *clumpExt = CLUMPEXT(clump);
    RwFrame *clumpFrame = RpClumpGetFrame(clump);

    rwLinkListAddLLLink(&world->clumpList, &clump->inWorldLink);
    world->numClumpsInWorld++;
    clumpExt->world = world;
    RpClumpForAllAtomics(clump, WorldAddClumpAtomic, world);
    RpClumpForAllLights(clump, WorldAddClumpLight, world);
    RpClumpForAllCameras(clump, WorldAddClumpCamera, world);
    if (clumpFrame != NULL) {
        RwMatrixOptimize(&clumpFrame->modelling, NULL);
        RwFrameUpdateObjects(clumpFrame);
    }
    clumpExt->clumpsInFrustumID = WORLDOBJGLOBAL(field_0x8);
    return world;
}

/* Removes a clump and its atomics, lights and cameras from its world */
RpWorld *RpWorldRemoveClump(RpWorld *world, RpClump *clump) {
    RpWorldClumpExt *clumpExt = CLUMPEXT(clump);

    if (clumpExt->world != NULL) {
        clumpExt->world->numClumpsInWorld--;
        if (&clump->inWorldLink == clumpExt->world->currentClumpLink) {
            clumpExt->world->currentClumpLink = clump->inWorldLink.next;
        }
        rwLinkListRemoveLLLink(&clump->inWorldLink);
        RpClumpForAllAtomics(clump, WorldRemoveClumpAtomic, world);
        RpClumpForAllLights(clump, WorldRemoveClumpLight, world);
        RpClumpForAllCameras(clump, WorldRemoveClumpCamera, world);
        clumpExt->world = NULL;
        return world;
    }
    RPWORLDERROR((E_RP_WORLD_CLUMPNOTINWORLD));
    return NULL;
}

/* Calls back for each world sector in a camera's view frustum until the callback returns NULL */
RwCamera *RwCameraForAllSectorsInFrustum(RwCamera *camera, RpWorldSectorCallBack callback,
                                         void *data) {
    RpWorldCameraExt *cameraExt = CAMERAEXT(camera);
    RpWorldSector **frustumSectors = cameraExt->frustumSectors;
    RwInt32 i = cameraExt->position;

    while (i != 0) {
        if (callback(*frustumSectors, data) == NULL) {
            return camera;
        }
        frustumSectors++;
        i--;
    }
    return camera;
}

/* The world a clump is in */
RpWorld *RpClumpGetWorld(const RpClump *clump) {
    return CLUMPEXT(clump)->world;
}

/* Adds a light to a world: directional lights to one list, positioned ones to the other */
RpWorld *RpWorldAddLight(RpWorld *world, RpLight *light) {
    RpWorldLightExt *lightExt = LIGHTEXT(light);

    lightExt->world = world;
    if (light->object.object.subType < rpLIGHTPOSITIONINGSTART) {
        rwLinkListAddLLLink(&world->directionalLightList, &light->inWorld);
    } else {
        RwFrame *frame = RpLightGetFrame(light);

        if (frame != NULL) {
            RwFrameUpdateObjects(frame);
        }
        rwLinkListAddLLLink(&world->lightList, &light->inWorld);
    }
    return world;
}

/* Removes a light from its world */
RpWorld *RpWorldRemoveLight(RpWorld *world, RpLight *light) {
    RpWorldLightExt *lightExt = LIGHTEXT(light);

    lightExt->world = NULL;
    LightDestroyTies(light);
    rwLinkListRemoveLLLink(&light->inWorld);
    return world;
}

/* The world a light is in */
RpWorld *RpLightGetWorld(const RpLight *light) {
    return LIGHTEXT(light)->world;
}
