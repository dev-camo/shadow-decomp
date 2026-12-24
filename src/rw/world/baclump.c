/* RenderWare clumps and atomics: the atomic rights stream extension, the atomic's bounding spheres,
 * the clump module's free lists, the clump plugin data of cameras and lights, creating,
 * destroying and cloning atomics and clumps, and reading them from a stream. */
#include "rw/rpworld.h"
#include <string.h>
#include "layout_check.h"

/* errors */
#define E_RW_ATOMICNOFRAME 0x5 /* cloning an atomic without a frame (inferred) */

/* The stream header of a clump (0xC bytes) */
typedef struct RpClumpChunkInfo {
    /* 0x0 */ RwInt32 numAtomics;
    /* 0x4 */ RwInt32 numLights;
    /* 0x8 */ RwInt32 numCameras;
} RpClumpChunkInfo;
CHECK_SIZEOF(RpClumpChunkInfo, 0xC);

/* The stream header of an atomic (0x10 bytes) */
typedef struct rpAtomicBinary {
    /* 0x0 */ RwInt32 frameIndex;
    /* 0x4 */ RwInt32 geomIndex;
    /* 0x8 */ RwInt32 flags;
    /* 0xC */ RwInt32 unused;
} rpAtomicBinary;
CHECK_SIZEOF(rpAtomicBinary, 0x10);

/* The clump module's globals in the engine (inferred) */
typedef struct ClumpGlobals {
    /* 0x0 */ RwFreeList *atomicFreeList;
    /* 0x4 */ RwFreeList *clumpFreeList;
} ClumpGlobals;
CHECK_SIZEOF(ClumpGlobals, 0x8);

#define CLUMPGLOBALS() RWPLUGINOFFSET(ClumpGlobals, RwEngineInstance, clumpModule.globalsOffset)
#define CLUMPGLOBAL(var) (CLUMPGLOBALS()->var)

static RwPluginRegistry atomicTKList = {sizeof(RpAtomic), sizeof(RpAtomic), 0, 0, NULL, NULL};
static RwPluginRegistry clumpTKList = {sizeof(RpClump), sizeof(RpClump), 0, 0, NULL, NULL};

static RwFreeList _rpAtomicFreeList;
static RwFreeList _rpClumpFreeList;

static RwInt32 _rpAtomicFreeListBlockSize = 128;    /* atomic free list entries per block */
static RwInt32 _rpAtomicFreeListPreallocBlocks = 1; /* atomic free list blocks to preallocate */
static RwInt32 _rpClumpFreeListBlockSize = 128;     /* clump free list entries per block */
static RwInt32 _rpClumpFreeListPreallocBlocks = 1;  /* clump free list blocks to preallocate */

/* declared in reverse address order (the compiler places them in .sbss last first) */
static RwModuleInfo clumpModule;
/* atomic pipeline plugin, from the last atomic stream's rights */
static RwUInt32 lastSeenRightsPluginId;
static RwUInt32 lastSeenExtraData;      /* atomic pipeline plugin data */
static RwInt32 _rpClumpLightExtOffset;  /* light plugin offset of the clump data */
static RwInt32 _rpClumpCameraExtOffset; /* camera plugin offset of the clump data */

#define CLUMPLIGHTEXT(light) RWPLUGINOFFSET(RpClumpCameraExt, light, _rpClumpLightExtOffset)
#define CLUMPCAMERAEXT(camera) RWPLUGINOFFSET(RpClumpCameraExt, camera, _rpClumpCameraExtOffset)

/* the light or camera of a clump list link */
#define CLUMPLIGHTFROMLINK(link)                                                                   \
    ((RpLight *)((RwUInt8 *)(link) - offsetof(RpClumpCameraExt, inClumpLink) -                     \
                 _rpClumpLightExtOffset))
#define CLUMPCAMERAFROMLINK(link)                                                                  \
    ((RwCamera *)((RwUInt8 *)(link) - offsetof(RpClumpCameraExt, inClumpLink) -                    \
                  _rpClumpCameraExtOffset))

/* the atomic of a clump list link */
#define CLUMPATOMICFROMLINK(link)                                                                  \
    ((RpAtomic *)((RwUInt8 *)(link) - offsetof(RpAtomic, inClumpLink)))

RpClump *RpClumpRemoveLight(RpClump *clump, RpLight *light);
RpClump *RpClumpRemoveCamera(RpClump *clump, RwCamera *camera);

/* free list callbacks that destroy the clumps and atomics still in use when the module closes */
static void ClumpTidyDestroyClump(void *clump, void *data) {
    RpClumpDestroy(clump);
}

static void ClumpTidyDestroyAtomic(void *atomic, void *data) {
    RpAtomicDestroy(atomic);
}

/* atomic rights stream read */
RwStream *_rpReadAtomicRights(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                              RwInt32 size) {
    if (RwStreamReadInt32(stream, (RwInt32 *)&lastSeenRightsPluginId, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (length == 8 &&
        RwStreamReadInt32(stream, (RwInt32 *)&lastSeenExtraData, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    return stream;
}

/* atomic rights stream write */
RwStream *_rpWriteAtomicRights(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                               RwInt32 size) {
    const RpAtomic *atomic = object;

    if (RwStreamWriteInt32(stream, (RwInt32 *)&atomic->pipeline->pluginId, sizeof(RwInt32)) ==
        NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(stream, (RwInt32 *)&atomic->pipeline->pluginData, sizeof(RwInt32)) !=
        NULL) {
        return stream;
    }
    return NULL;
}

/* atomic rights stream size: only for a pipeline that a plugin owns */
RwInt32 _rpSizeAtomicRights(const void *object, RwInt32 offset, RwInt32 size) {
    const RpAtomic *atomic = object;

    if (atomic->pipeline != NULL && atomic->pipeline->pluginId != 0) {
        return 8;
    }
    return 0;
}

/* the atomic's frame sync: brings its bounding sphere up to date and marks its world bounding
 * sphere out of date */
static void *AtomicSync(void *object) {
    RpAtomic *atomic = object;

    if (atomic->interpolator.flags & rpINTERPOLATORDIRTYSPHERE) {
        _rpAtomicResyncInterpolatedSphere(atomic);
    }
    atomic->object.object.privateFlags |= rpATOMICSPHEREDIRTY;
    return atomic;
}

/* Renders an atomic with its pipeline, or the default atomic pipeline */
RpAtomic *AtomicDefaultRenderCallBack(RpAtomic *atomic) {
    RxPipeline *pipeline = atomic->pipeline;

    if (pipeline == NULL) {
        pipeline = RXPIPELINEGLOBAL(currentAtomicPipeline);
    }
    if (RxPipelineExecute(pipeline, atomic, TRUE) != NULL) {
        return atomic;
    }
    return NULL;
}

/* Destroys the geometries of a geometry list and frees it */
static inline void GeometryListDeinitialize(rpGeometryList *geomList) {
    RwInt32 i;

    for (i = 0; i < geomList->numGeoms; i++) {
        RpGeometryDestroy(geomList->geometries[i]);
    }
    if (geomList->geometries != NULL) {
        RwFree(geomList->geometries);
        geomList->geometries = NULL;
    }
}

/* Reads the geometries of a clump stream */
static rpGeometryList *GeometryListStreamRead(RwStream *stream, rpGeometryList *geomList) {
    RwInt32 numGeoms;
    RwUInt32 length;
    RwUInt32 version;
    RpGeometry *geometry;
    RwInt32 i;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &length, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        if (RwStreamRead(stream, &numGeoms, sizeof(RwInt32)) != sizeof(RwInt32)) {
            return NULL;
        }
        RwMemNative32(&numGeoms, sizeof(RwInt32));

        geomList->numGeoms = 0;
        if (numGeoms > 0) {
            geomList->geometries =
                RwMalloc(numGeoms * sizeof(RpGeometry *), rwMEMHINTDUR_EVENT | rwID_GEOMETRY);
            if (geomList->geometries == NULL) {
                RPWORLDERROR((E_RW_NOMEM, numGeoms * sizeof(RpGeometry *)));
                return NULL;
            }
        } else {
            geomList->geometries = NULL;
        }

        for (i = 0; i < numGeoms; i++) {
            if (!RwStreamFindChunk(stream, rwID_GEOMETRY, NULL, &version)) {
                GeometryListDeinitialize(geomList);
                return NULL;
            }
            if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
                geometry = RpGeometryStreamRead(stream);
                geomList->geometries[i] = geometry;
                if (geometry == NULL) {
                    GeometryListDeinitialize(geomList);
                    return NULL;
                }
                geomList->numGeoms++;
            } else {
                GeometryListDeinitialize(geomList);
                return NULL;
            }
        }
    } else {
        RPWORLDERROR((E_RW_BADVERSION));
        return NULL;
    }
    return geomList;
}

/* camera plugin constructor: not in a clump */
static void *ClumpInitCameraExt(void *object, RwInt32 offset, RwInt32 size) {
    RpClumpCameraExt *extension = CLUMPCAMERAEXT(object);

    extension->inClumpLink.prev = NULL;
    extension->inClumpLink.next = NULL;
    extension->clump = NULL;
    return object;
}

/* camera plugin destructor */
static void *ClumpDeInitCameraExt(void *object, RwInt32 offset, RwInt32 size) {
    return object;
}

/* light plugin constructor: not in a clump */
static void *ClumpInitLightExt(void *object, RwInt32 offset, RwInt32 size) {
    RpClumpCameraExt *extension = CLUMPLIGHTEXT(object);

    extension->inClumpLink.prev = NULL;
    extension->inClumpLink.next = NULL;
    extension->clump = NULL;
    return object;
}

/* light plugin destructor */
static void *ClumpDeInitLightExt(void *object, RwInt32 offset, RwInt32 size) {
    return object;
}

/* the default clump callback */
static RpClump *ClumpCallBack(RpClump *clump, void *data) {
    return clump;
}

/* Reads an atomic: its header, its frame and geometry from the clump's lists (or its own
 * geometry), then its plugin data and rights */
static RpAtomic *ClumpAtomicStreamRead(RwStream *stream, rwFrameList *frameList,
                                       rpGeometryList *geomList) {
    RwUInt32 length;
    RwUInt32 version;
    RwBool status;
    rpAtomicBinary header;
    RpAtomic *atomic;
    RpGeometry *geometry;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &length, &version)) {
        RPWORLDERROR((E_RW_READ));
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        memset(&header, 0, sizeof(header));
        status = RwStreamRead(stream, &header, length) == length;
        if (!status) {
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        RwMemNative32(&header, sizeof(header));

        atomic = RpAtomicCreate();
        if (atomic == NULL) {
            return NULL;
        }
        atomic->object.object.flags = header.flags;
        if (frameList->numFrames != 0) {
            RpAtomicSetFrame(atomic, frameList->frames[header.frameIndex]);
        }

        if (geomList->numGeoms != 0) {
            RpAtomicSetGeometry(atomic, geomList->geometries[header.geomIndex], 0);
        } else {
            if (!RwStreamFindChunk(stream, rwID_GEOMETRY, NULL, &version)) {
                RpAtomicDestroy(atomic);
                RPWORLDERROR((E_RW_READ));
                return NULL;
            }
            if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
                geometry = RpGeometryStreamRead(stream);
                if (geometry == NULL) {
                    RpAtomicDestroy(atomic);
                    RPWORLDERROR((E_RW_READ));
                    return NULL;
                }
            } else {
                RpAtomicDestroy(atomic);
                RPWORLDERROR((E_RW_BADVERSION));
                return NULL;
            }
            /* the atomic keeps its own reference to the geometry */
            RpAtomicSetGeometry(atomic, geometry, 0);
            RpGeometryDestroy(geometry);
        }

        lastSeenRightsPluginId = 0;
        lastSeenExtraData = 0;
        status = _rwPluginRegistryReadDataChunks(&atomicTKList, stream, atomic) != NULL;
        if (!status) {
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        if (lastSeenRightsPluginId != 0) {
            _rwPluginRegistryInvokeRights(&atomicTKList, lastSeenRightsPluginId, atomic,
                                          lastSeenExtraData);
        }
        return atomic;
    }
    RPWORLDERROR((E_RW_BADVERSION));
    return NULL;
}

/* Brings an atomic's bounding sphere up to date with its morph targets: interpolated between two,
 * one, or the first */
void _rpAtomicResyncInterpolatedSphere(RpAtomic *atomic) {
    RpGeometry *geometry = atomic->geometry;
    RpInterpolator *interpolator;
    RpMorphTarget *start;
    RpMorphTarget *end;
    RwReal scale;

    if (geometry == NULL) {
        return;
    }
    interpolator = &atomic->interpolator;
    if (interpolator->startMorphTarget == interpolator->endMorphTarget ||
        interpolator->startMorphTarget >= geometry->numMorphTargets ||
        interpolator->endMorphTarget >= geometry->numMorphTargets) {
        if (interpolator->startMorphTarget >= geometry->numMorphTargets ||
            interpolator->endMorphTarget >= geometry->numMorphTargets) {
            atomic->boundingSphere = geometry->morphTarget[0].boundingSphere;
        } else {
            atomic->boundingSphere =
                geometry->morphTarget[interpolator->startMorphTarget].boundingSphere;
        }
    } else {
        start = &geometry->morphTarget[interpolator->startMorphTarget];
        end = &geometry->morphTarget[interpolator->endMorphTarget];
        scale = interpolator->recipTime * interpolator->position;
        atomic->boundingSphere.radius =
            start->boundingSphere.radius +
            scale * (end->boundingSphere.radius - start->boundingSphere.radius);
        atomic->boundingSphere.center.x =
            end->boundingSphere.center.x - start->boundingSphere.center.x;
        atomic->boundingSphere.center.y =
            end->boundingSphere.center.y - start->boundingSphere.center.y;
        atomic->boundingSphere.center.z =
            end->boundingSphere.center.z - start->boundingSphere.center.z;
        atomic->boundingSphere.center.x = atomic->boundingSphere.center.x * scale;
        atomic->boundingSphere.center.y = atomic->boundingSphere.center.y * scale;
        atomic->boundingSphere.center.z = atomic->boundingSphere.center.z * scale;
        atomic->boundingSphere.center.x =
            atomic->boundingSphere.center.x + start->boundingSphere.center.x;
        atomic->boundingSphere.center.y =
            atomic->boundingSphere.center.y + start->boundingSphere.center.y;
        atomic->boundingSphere.center.z =
            atomic->boundingSphere.center.z + start->boundingSphere.center.z;
    }
    interpolator->flags &= ~rpINTERPOLATORDIRTYSPHERE;
    atomic->object.object.privateFlags |= rpATOMICSPHEREDIRTY;
}

/* The largest of three values */
#define RwRealMax2(a, b) ((a) >= (b) ? (a) : (b))
#define RwRealMax3(a, b, c) RwRealMax2(a, RwRealMax2(b, c))

/* Brings an atomic's world bounding sphere up to date with its frame and returns it */
RwSphere *RpAtomicGetWorldBoundingSphere(RpAtomic *atomic) {
    RwFrame *frame = atomic->object.object.parent;
    RwMatrix *ltm;
    RwReal rightLength2;
    RwReal upLength2;
    RwReal atLength2;

    if (atomic->interpolator.flags & rpINTERPOLATORDIRTYSPHERE) {
        _rpAtomicResyncInterpolatedSphere(atomic);
    }
    if (RwFrameDirty(frame) || (atomic->object.object.privateFlags & rpATOMICSPHEREDIRTY)) {
        ltm = RwFrameGetLTM(frame);
        RwV3dTransformPoint(&atomic->worldBoundingSphere.center, &atomic->boundingSphere.center,
                            ltm);
        if ((ltm->flags & rwMATRIXTYPEORTHONORMAL) != rwMATRIXTYPEORTHONORMAL) {
            /* a scaled frame scales the radius by its longest axis */
            rightLength2 = ltm->right.x * ltm->right.x + ltm->right.y * ltm->right.y +
                           ltm->right.z * ltm->right.z;
            upLength2 = ltm->up.x * ltm->up.x + ltm->up.y * ltm->up.y + ltm->up.z * ltm->up.z;
            atLength2 = ltm->at.x * ltm->at.x + ltm->at.y * ltm->at.y + ltm->at.z * ltm->at.z;
            atomic->worldBoundingSphere.radius =
                atomic->boundingSphere.radius *
                _rwSqrt(RwRealMax3(rightLength2, upLength2, atLength2));
        } else {
            atomic->worldBoundingSphere.radius = atomic->boundingSphere.radius;
        }
        atomic->object.object.privateFlags &= ~rpATOMICSPHEREDIRTY;
    }
    return &atomic->worldBoundingSphere;
}

/* engine plugin destructor: destroys the clumps and atomics still in use, then the free lists */
void *_rpClumpClose(void *instance, RwInt32 offset, RwInt32 size) {
    RwFreeListForAllUsed(CLUMPGLOBAL(clumpFreeList), ClumpTidyDestroyClump, NULL);
    RwFreeListForAllUsed(CLUMPGLOBAL(atomicFreeList), ClumpTidyDestroyAtomic, NULL);
    RwFreeListDestroy(CLUMPGLOBAL(atomicFreeList));
    RwFreeListDestroy(CLUMPGLOBAL(clumpFreeList));
    CLUMPGLOBAL(atomicFreeList) = NULL;
    CLUMPGLOBAL(clumpFreeList) = NULL;
    clumpModule.numInstances--;
    return instance;
}

/* engine plugin constructor: the atomic and clump free lists */
void *_rpClumpOpen(void *instance, RwInt32 offset, RwInt32 size) {
    ClumpGlobals *globals;

    clumpModule.globalsOffset = offset;
    /* the memory hints are swapped in the original: the atomic free list carries the clump ID and
     * the clump free list the atomic ID */
    CLUMPGLOBAL(atomicFreeList) = RwFreeListCreateAndPreallocateSpace(
        atomicTKList.sizeOfStruct, _rpAtomicFreeListBlockSize, 4, _rpAtomicFreeListPreallocBlocks,
        &_rpAtomicFreeList, rwMEMHINTDUR_GLOBAL | rwID_CLUMP);
    if (CLUMPGLOBAL(atomicFreeList) != NULL) {
        CLUMPGLOBAL(clumpFreeList) = RwFreeListCreateAndPreallocateSpace(
            clumpTKList.sizeOfStruct, _rpClumpFreeListBlockSize, 4, _rpClumpFreeListPreallocBlocks,
            &_rpClumpFreeList, rwMEMHINTDUR_GLOBAL | rwID_ATOMIC);
        globals = CLUMPGLOBALS();
        if (globals->clumpFreeList != NULL) {
            clumpModule.numInstances++;
            return instance;
        }
        RwFreeListDestroy(globals->atomicFreeList);
        CLUMPGLOBAL(atomicFreeList) = NULL;
    }
    return NULL;
}

/* Registers the clump plugin data of cameras and lights */
RwBool _rpClumpRegisterExtensions(void) {
    _rpClumpCameraExtOffset = RwCameraRegisterPlugin(
        sizeof(RpClumpCameraExt), rwID_CLUMP, ClumpInitCameraExt, ClumpDeInitCameraExt, NULL);
    if (_rpClumpCameraExtOffset < 0) {
        return FALSE;
    }
    _rpClumpLightExtOffset = RpLightRegisterPlugin(sizeof(RpClumpCameraExt), rwID_CLUMP,
                                                   ClumpInitLightExt, ClumpDeInitLightExt, NULL);
    if (_rpClumpLightExtOffset < 0) {
        return FALSE;
    }
    return TRUE;
}

/* Renders a clump's atomics that are flagged for rendering */
RpClump *RpClumpRender(RpClump *clump) {
    RpClump *result = clump;
    RwLLLink *cur = clump->atomicList.link.next;
    RwLLLink *end = &clump->atomicList.link;
    RpAtomic *atomic;

    while (cur != end) {
        atomic = CLUMPATOMICFROMLINK(cur);
        if (atomic->object.object.flags & rpATOMICRENDER) {
            RwFrameGetLTM(atomic->object.object.parent);
            if (atomic->renderCallBack(atomic) == NULL) {
                result = NULL;
            }
        }
        cur = cur->next;
    }
    return result;
}

/* Calls a function for each atomic of a clump until it returns NULL */
RpClump *RpClumpForAllAtomics(RpClump *clump, RpAtomicCallBack callBack, void *data) {
    RwLLLink *cur;
    RwLLLink *end;
    RwLLLink *next;

    cur = clump->atomicList.link.next;
    end = &clump->atomicList.link;

    while (cur != end) {
        RpAtomic *atomic = CLUMPATOMICFROMLINK(cur);

        next = cur->next;
        if (callBack(atomic, data) == NULL) {
            return clump;
        }
        cur = next;
    }
    return clump;
}

/* Calls a function for each camera of a clump until it returns NULL */
RpClump *RpClumpForAllCameras(RpClump *clump, RwCameraCallBack callBack, void *data) {
    RwLLLink *cur;
    RwLLLink *end;
    RwLLLink *next;

    cur = clump->cameraList.link.next;
    end = &clump->cameraList.link;

    while (cur != end) {
        RwCamera *camera = CLUMPCAMERAFROMLINK(cur);

        next = cur->next;
        if (callBack(camera, data) == NULL) {
            return clump;
        }
        cur = next;
    }
    return clump;
}

/* Calls a function for each light of a clump until it returns NULL */
RpClump *RpClumpForAllLights(RpClump *clump, RpLightCallBack callBack, void *data) {
    RwLLLink *cur;
    RwLLLink *end;
    RwLLLink *next;

    cur = clump->lightList.link.next;
    end = &clump->lightList.link;

    while (cur != end) {
        RpLight *light = CLUMPLIGHTFROMLINK(cur);

        next = cur->next;
        if (callBack(light, data) == NULL) {
            return clump;
        }
        cur = next;
    }
    return clump;
}

RpAtomic *RpAtomicCreate(void) {
    RpAtomic *atomic =
        RwFreeListAlloc(CLUMPGLOBAL(atomicFreeList), rwMEMHINTDUR_EVENT | rwID_ATOMIC);

    if (atomic == NULL) {
        return NULL;
    }

    RWOBJECTINITIALIZE(&atomic->object.object, rpATOMIC, 0);
    atomic->object.sync = AtomicSync;
    atomic->repEntry = NULL;
    atomic->object.object.flags = rpATOMICCOLLISIONTEST | rpATOMICRENDER;
    atomic->object.object.privateFlags = rpATOMICSPHEREDIRTY;
    RpAtomicSetFrame(atomic, NULL);

    atomic->geometry = NULL;
    atomic->boundingSphere.radius = 0.0f;
    atomic->boundingSphere.center.x = 0.0f;
    atomic->boundingSphere.center.y = 0.0f;
    atomic->boundingSphere.center.z = 0.0f;
    atomic->worldBoundingSphere.radius = 0.0f;
    atomic->worldBoundingSphere.center.x = 0.0f;
    atomic->worldBoundingSphere.center.y = 0.0f;
    atomic->worldBoundingSphere.center.z = 0.0f;
    RpAtomicSetRenderCallBack(atomic, AtomicDefaultRenderCallBack);

    atomic->interpolator.startMorphTarget = 0;
    atomic->interpolator.endMorphTarget = 0;
    atomic->interpolator.time = 1.0f;
    atomic->interpolator.recipTime = 1.0f;
    atomic->interpolator.position = 0.0f;
    atomic->interpolator.flags = rpINTERPOLATORDIRTYINSTANCE | rpINTERPOLATORDIRTYSPHERE;
    atomic->inClumpLink.prev = NULL;
    atomic->inClumpLink.next = NULL;
    atomic->clump = NULL;
    atomic->pipeline = NULL;
    rwLinkListInitialize(&atomic->llWorldSectorsInAtomic);

    _rwPluginRegistryInitObject(&atomicTKList, atomic);
    return atomic;
}

RpAtomic *RpAtomicSetGeometry(RpAtomic *atomic, RpGeometry *geometry, RwUInt32 flags) {
    if (geometry != atomic->geometry) {
        RwFrame *frame;

        if (geometry != NULL) {
            RpGeometryAddRef(geometry);
        }
        if (atomic->geometry != NULL) {
            RpGeometryDestroy(atomic->geometry);
        }
        atomic->geometry = geometry;
        if (!(flags & rpATOMICSAMEBOUNDINGSPHERE)) {
            if (geometry != NULL) {
                atomic->boundingSphere = geometry->morphTarget[0].boundingSphere;
            }
            frame = atomic->object.object.parent;
            if (frame != NULL && RpAtomicGetWorld(atomic)) {
                RwFrameUpdateObjects(frame);
            }
        }
    }
    return atomic;
}

RwBool RpAtomicDestroy(RpAtomic *atomic) {
    _rwPluginRegistryDeInitObject(&atomicTKList, atomic);
    if (atomic->repEntry != NULL) {
        RwResourcesFreeResEntry(atomic->repEntry);
    }
    RpAtomicSetGeometry(atomic, NULL, 0);
    _rwObjectHasFrameReleaseFrame(atomic);
    RwFreeListFree(CLUMPGLOBAL(atomicFreeList), atomic);
    return TRUE;
}

/* Clones an atomic: its object flags, geometry, bounding sphere, render callback, pipeline,
 * interpolator and plugin data, without a frame */
static inline RpAtomic *RpAtomicClone(RpAtomic *atomic) {
    RpAtomic *newAtomic = RpAtomicCreate();

    if (newAtomic == NULL) {
        return NULL;
    }
    RWOBJECTCOPY(&newAtomic->object.object, &atomic->object.object);
    /* stored again, as in the original */
    newAtomic->object.object.flags = atomic->object.object.flags;
    RpAtomicSetFrame(newAtomic, NULL);
    RpAtomicSetGeometry(newAtomic, atomic->geometry, 0);
    newAtomic->boundingSphere = atomic->boundingSphere;
    newAtomic->renderCallBack = atomic->renderCallBack;
    newAtomic->pipeline = atomic->pipeline;
    newAtomic->interpolator = atomic->interpolator;
    _rwPluginRegistryCopyObject(&atomicTKList, newAtomic, atomic);
    return newAtomic;
}

/* The state of a clump clone (inferred) */
typedef struct ClumpCloneData {
    RpClump *clump;
    RpClump *newClump;
    RwBool cloned;
} ClumpCloneData;
CHECK_SIZEOF(ClumpCloneData, 0xC);

/* Clones an atomic of the clump onto the clone of its frame; NULL stops the cloning. As in the
 * original, an atomic without a frame stops it without marking the clone failed.
 * Matching workaround: declared inline. As a plain static function it links to the same DOL
 * bytes, because its unused out-of-line copy is dropped at link; inline only keeps that copy out
 * of the per-object comparison. Revisit when that comparison ignores unreferenced local
 * functions. */
static inline RpAtomic *ClumpCloneAtomic(RpAtomic *atomic, void *data) {
    ClumpCloneData *cloneData = data;
    RpAtomic *newAtomic = RpAtomicClone(atomic);
    RwFrame *frame;

    if (newAtomic == NULL) {
        cloneData->cloned = FALSE;
        return NULL;
    }
    frame = atomic->object.object.parent;
    if (frame != NULL) {
        /* the clone of the atomic's frame, which the cloned hierarchy keeps in its root */
        RpAtomicSetFrame(newAtomic, frame->root);
    } else {
        RpAtomicDestroy(newAtomic);
        RPWORLDERROR((E_RW_ATOMICNOFRAME));
        return NULL;
    }
    RpClumpAddAtomic(cloneData->newClump, newAtomic);
    return atomic;
}

/* Clones a clump: its frame hierarchy, then each atomic on the matching cloned frame */
RpClump *RpClumpClone(RpClump *clump) {
    ClumpCloneData cloneData;

    cloneData.clump = clump;
    cloneData.newClump = RpClumpCreate();
    if (cloneData.newClump == NULL) {
        return NULL;
    }
    cloneData.newClump->object.parent = _rwFrameCloneAndLinkClones(cloneData.clump->object.parent);
    if (cloneData.newClump->object.parent == NULL) {
        RpClumpDestroy(cloneData.newClump);
        return NULL;
    }

    cloneData.cloned = TRUE;
    RpClumpForAllAtomics(cloneData.clump, ClumpCloneAtomic, &cloneData);

    _rwFramePurgeClone(cloneData.clump->object.parent);
    if (!cloneData.cloned) {
        RpClumpDestroy(cloneData.newClump);
        return NULL;
    }
    cloneData.newClump->callback = cloneData.clump->callback;
    _rwPluginRegistryCopyObject(&clumpTKList, cloneData.newClump, cloneData.clump);
    return cloneData.newClump;
}

RpClump *RpClumpCreate(void) {
    RpClump *clump = RwFreeListAlloc(CLUMPGLOBAL(clumpFreeList), rwMEMHINTDUR_EVENT | rwID_CLUMP);

    if (clump == NULL) {
        return clump;
    }
    RWOBJECTINITIALIZE(&clump->object, rpCLUMP, 0);
    clump->object.parent = NULL; /* stored again, as in the original */
    rwLinkListInitialize(&clump->atomicList);
    rwLinkListInitialize(&clump->lightList);
    rwLinkListInitialize(&clump->cameraList);
    clump->inWorldLink.prev = NULL;
    clump->inWorldLink.next = NULL;
    clump->callback = ClumpCallBack;
    _rwPluginRegistryInitObject(&clumpTKList, clump);
    return clump;
}

/* clump destroy callbacks for its atomics, lights and cameras.
 * Matching workaround: declared inline for the reason given at ClumpCloneAtomic, with the same
 * revisit trigger. */
static inline RpAtomic *DestroyClumpAtomic(RpAtomic *atomic, void *data) {
    RpAtomicDestroy(atomic);
    return atomic;
}

static inline RpLight *DestroyClumpLight(RpLight *light, void *data) {
    RpClumpRemoveLight(CLUMPLIGHTEXT(light)->clump, light);
    RpLightDestroy(light);
    return light;
}

static inline RwCamera *DestroyClumpCamera(RwCamera *camera, void *data) {
    RpClumpRemoveCamera(CLUMPCAMERAEXT(camera)->clump, camera);
    RwCameraDestroy(camera);
    return camera;
}

/* Destroys a clump with its atomics, lights, cameras and frame hierarchy */
RwBool RpClumpDestroy(RpClump *clump) {
    _rwPluginRegistryDeInitObject(&clumpTKList, clump);
    RpClumpForAllAtomics(clump, DestroyClumpAtomic, NULL);
    RpClumpForAllLights(clump, DestroyClumpLight, NULL);
    RpClumpForAllCameras(clump, DestroyClumpCamera, NULL);

    if (clump->object.parent != NULL) {
        RwFrameDestroyHierarchy(clump->object.parent);
    }
    RwFreeListFree(CLUMPGLOBAL(clumpFreeList), clump);
    return TRUE;
}

RpClump *RpClumpAddAtomic(RpClump *clump, RpAtomic *atomic) {
    rwLinkListAddLLLink(&clump->atomicList, &atomic->inClumpLink);
    atomic->clump = clump;
    return clump;
}

/* Takes a light out of its clump */
RpClump *RpClumpRemoveLight(RpClump *clump, RpLight *light) {
    RpClumpCameraExt *extension = CLUMPLIGHTEXT(light);

    rwLinkListRemoveLLLink(&extension->inClumpLink);
    extension->inClumpLink.prev = NULL;
    extension->inClumpLink.next = NULL;
    extension->clump = NULL;
    return clump;
}

/* Takes a camera out of its clump */
RpClump *RpClumpRemoveCamera(RpClump *clump, RwCamera *camera) {
    RpClumpCameraExt *extension = CLUMPCAMERAEXT(camera);

    rwLinkListRemoveLLLink(&extension->inClumpLink);
    extension->inClumpLink.prev = NULL;
    extension->inClumpLink.next = NULL;
    extension->clump = NULL;
    return clump;
}

/* Reads a clump: its header, frame list and geometry list, then its atomics, lights (each on a
 * frame from the list) and cameras, then its plugin data */
RpClump *RpClumpStreamRead(RwStream *stream) {
    RwUInt32 length;
    RwUInt32 version;
    RwUInt32 chunkVersion;
    RwInt32 lightFrameIndex;
    RwInt32 cameraFrameIndex;
    RpClumpChunkInfo header;
    RpClump *clump;
    RpAtomic *atomic;
    RpLight *light;
    RwCamera *camera;
    RpClumpCameraExt *extension;
    RwBool status;
    RwInt32 i;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &length, &version)) {
        RPWORLDERROR((E_RW_READ));
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        rwFrameList frameList;
        rpGeometryList geomList;

        status = RwStreamRead(stream, &header, sizeof(header)) == sizeof(header);
        if (!status) {
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        RwMemNative32(&header, sizeof(header));

        clump = RpClumpCreate();
        if (clump == NULL) {
            return NULL;
        }

        if (!RwStreamFindChunk(stream, rwID_FRAMELIST, NULL, &chunkVersion)) {
            RpClumpDestroy(clump);
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        status = _rwFrameListStreamRead(stream, &frameList) != NULL;
        if (!status) {
            RpClumpDestroy(clump);
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        clump->object.parent = frameList.frames[0];

        if (!RwStreamFindChunk(stream, rwID_GEOMETRYLIST, NULL, &chunkVersion)) {
            _rwFrameListDeinitialize(&frameList);
            RpClumpDestroy(clump);
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        status = GeometryListStreamRead(stream, &geomList) != NULL;
        if (!status) {
            _rwFrameListDeinitialize(&frameList);
            RpClumpDestroy(clump);
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }

        for (i = 0; i < header.numAtomics; i++) {
            status = RwStreamFindChunk(stream, rwID_ATOMIC, NULL, &version);
            if (status) {
                atomic = ClumpAtomicStreamRead(stream, &frameList, &geomList);
                status = atomic != NULL;
            }
            if (!status) {
                GeometryListDeinitialize(&geomList);
                _rwFrameListDeinitialize(&frameList);
                RpClumpDestroy(clump);
                RPWORLDERROR((E_RW_READ));
                return NULL;
            }
            rwLinkListAddLLLink(&clump->atomicList, &atomic->inClumpLink);
            atomic->clump = clump;
        }

        for (i = 0; i < header.numLights; i++) {
            status = FALSE;
            if (RwStreamFindChunk(stream, rwID_STRUCT, NULL, NULL) &&
                RwStreamReadInt32(stream, &lightFrameIndex, sizeof(RwInt32)) != NULL) {
                status = TRUE;
            }
            if (status) {
                status = RwStreamFindChunk(stream, rwID_LIGHT, NULL, NULL);
            }
            if (status) {
                light = RpLightStreamRead(stream);
                status = light != NULL;
            }
            if (!status) {
                GeometryListDeinitialize(&geomList);
                _rwFrameListDeinitialize(&frameList);
                RpClumpDestroy(clump);
                RPWORLDERROR((E_RW_READ));
                return NULL;
            }
            _rwObjectHasFrameSetFrame(light, frameList.frames[lightFrameIndex]);
            extension = CLUMPLIGHTEXT(light);
            rwLinkListAddLLLink(&clump->lightList, &extension->inClumpLink);
            extension->clump = clump;
        }

        for (i = 0; i < header.numCameras; i++) {
            status = FALSE;
            if (RwStreamFindChunk(stream, rwID_STRUCT, NULL, NULL) &&
                RwStreamReadInt32(stream, &cameraFrameIndex, sizeof(RwInt32)) != NULL) {
                status = TRUE;
            }
            if (status) {
                status = RwStreamFindChunk(stream, rwID_CAMERA, NULL, NULL);
            }
            if (status) {
                camera = RwCameraStreamRead(stream);
                status = camera != NULL;
            }
            if (!status) {
                GeometryListDeinitialize(&geomList);
                _rwFrameListDeinitialize(&frameList);
                RpClumpDestroy(clump);
                RPWORLDERROR((E_RW_READ));
                return NULL;
            }
            _rwObjectHasFrameSetFrame(camera, frameList.frames[cameraFrameIndex]);
            extension = CLUMPCAMERAEXT(camera);
            rwLinkListAddLLLink(&clump->cameraList, &extension->inClumpLink);
            extension->clump = clump;
        }

        GeometryListDeinitialize(&geomList);
        _rwFrameListDeinitialize(&frameList);
        status = _rwPluginRegistryReadDataChunks(&clumpTKList, stream, clump) != NULL;
        if (!status) {
            RpClumpDestroy(clump);
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        return clump;
    }
    RPWORLDERROR((E_RW_BADVERSION));
    return NULL;
}

/* plugin registration with atomics and clumps */
RwInt32 RpAtomicRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                               RwPluginObjectConstructor constructor,
                               RwPluginObjectDestructor destructor, RwPluginObjectCopy copy) {
    return _rwPluginRegistryAddPlugin(&atomicTKList, size, pluginID, constructor, destructor, copy);
}

RwInt32 RpClumpRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                              RwPluginObjectConstructor constructor,
                              RwPluginObjectDestructor destructor, RwPluginObjectCopy copy) {
    return _rwPluginRegistryAddPlugin(&clumpTKList, size, pluginID, constructor, destructor, copy);
}

RwInt32 RpAtomicRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack read,
                                     RwPluginDataChunkWriteCallBack write,
                                     RwPluginDataChunkGetSizeCallBack getSize) {
    return _rwPluginRegistryAddPluginStream(&atomicTKList, pluginID, read, write, getSize);
}

RwInt32 RpAtomicSetStreamAlwaysCallBack(RwUInt32 pluginID,
                                        RwBool (*callBack)(void *object, RwInt32 offset,
                                                           RwInt32 size)) {
    return _rwPluginRegistryAddPlgnStrmlwysCB(&atomicTKList, pluginID, callBack);
}

RwInt32 RpAtomicSetStreamRightsCallBack(RwUInt32 pluginID,
                                        RwBool (*callBack)(void *object, RwInt32 offset,
                                                           RwInt32 size, RwUInt32 extraData)) {
    return _rwPluginRegistryAddPlgnStrmRightsCB(&atomicTKList, pluginID, callBack);
}

RwInt32 RpAtomicGetPluginOffset(RwUInt32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(&atomicTKList, pluginID);
}

RpAtomic *RpAtomicSetFrame(RpAtomic *atomic, RwFrame *frame) {
    _rwObjectHasFrameSetFrame(atomic, frame);
    atomic->object.object.privateFlags |= rpATOMICSPHEREDIRTY;
    return atomic;
}
