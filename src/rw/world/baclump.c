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
static void ClumpTidyDestroyClump(void *object, void *data) {
    RpClumpDestroy(object);
}

static void ClumpTidyDestroyAtomic(void *object, void *data) {
    RpAtomicDestroy(object);
}

/* atomic rights stream read */
RwStream *_rpReadAtomicRights(RwStream *s, RwInt32 len, void *object, RwInt32 offset,
                              RwInt32 size) {
    if (RwStreamReadInt32(s, (RwInt32 *)&lastSeenRightsPluginId, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (len == 8 && RwStreamReadInt32(s, (RwInt32 *)&lastSeenExtraData, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    return s;
}

/* atomic rights stream write */
RwStream *_rpWriteAtomicRights(RwStream *s, RwInt32 length, const void *obj, RwInt32 offset,
                               RwInt32 size) {
    const RpAtomic *at = obj;

    if (RwStreamWriteInt32(s, (RwInt32 *)&at->pipeline->pluginId, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(s, (RwInt32 *)&at->pipeline->pluginData, sizeof(RwInt32)) != NULL) {
        return s;
    }
    return NULL;
}

/* atomic rights stream size: only for a pipeline that a plugin owns */
RwInt32 _rpSizeAtomicRights(const void *obj, RwInt32 offset, RwInt32 size) {
    const RpAtomic *at = obj;

    if (at->pipeline != NULL && at->pipeline->pluginId != 0) {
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
    RwInt32 gl;
    RwUInt32 size;
    RwUInt32 version;
    RpGeometry *geometry;
    RwInt32 i;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        if (RwStreamRead(stream, &gl, sizeof(RwInt32)) != sizeof(RwInt32)) {
            return NULL;
        }
        RwMemNative32(&gl, sizeof(RwInt32));

        geomList->numGeoms = 0;
        if (gl > 0) {
            geomList->geometries =
                RwMalloc(gl * sizeof(RpGeometry *), rwMEMHINTDUR_EVENT | rwID_GEOMETRY);
            if (geomList->geometries == NULL) {
                RPWORLDERROR((E_RW_NOMEM, gl * sizeof(RpGeometry *)));
                return NULL;
            }
        } else {
            geomList->geometries = NULL;
        }

        for (i = 0; i < gl; i++) {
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
    RpClumpCameraExt *cameraExt = CLUMPCAMERAEXT(object);

    cameraExt->inClumpLink.prev = NULL;
    cameraExt->inClumpLink.next = NULL;
    cameraExt->clump = NULL;
    return object;
}

/* camera plugin destructor */
static void *ClumpDeInitCameraExt(void *object, RwInt32 offset, RwInt32 size) {
    return object;
}

/* light plugin constructor: not in a clump */
static void *ClumpInitLightExt(void *object, RwInt32 offset, RwInt32 size) {
    RpClumpCameraExt *lightExt = CLUMPLIGHTEXT(object);

    lightExt->inClumpLink.prev = NULL;
    lightExt->inClumpLink.next = NULL;
    lightExt->clump = NULL;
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
static RpAtomic *ClumpAtomicStreamRead(RwStream *stream, rwFrameList *fl, rpGeometryList *gl) {
    RwUInt32 size;
    RwUInt32 version;
    RwBool status;
    rpAtomicBinary a;
    RpAtomic *atom;
    RpGeometry *geom;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        RPWORLDERROR((E_RW_READ));
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        memset(&a, 0, sizeof(a));
        status = RwStreamRead(stream, &a, size) == size;
        if (!status) {
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        RwMemNative32(&a, sizeof(a));

        atom = RpAtomicCreate();
        if (atom == NULL) {
            return NULL;
        }
        atom->object.object.flags = a.flags;
        if (fl->numFrames != 0) {
            RpAtomicSetFrame(atom, fl->frames[a.frameIndex]);
        }

        if (gl->numGeoms != 0) {
            RpAtomicSetGeometry(atom, gl->geometries[a.geomIndex], 0);
        } else {
            if (!RwStreamFindChunk(stream, rwID_GEOMETRY, NULL, &version)) {
                RpAtomicDestroy(atom);
                RPWORLDERROR((E_RW_READ));
                return NULL;
            }
            if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
                geom = RpGeometryStreamRead(stream);
                if (geom == NULL) {
                    RpAtomicDestroy(atom);
                    RPWORLDERROR((E_RW_READ));
                    return NULL;
                }
            } else {
                RpAtomicDestroy(atom);
                RPWORLDERROR((E_RW_BADVERSION));
                return NULL;
            }
            /* the atomic keeps its own reference to the geometry */
            RpAtomicSetGeometry(atom, geom, 0);
            RpGeometryDestroy(geom);
        }

        lastSeenRightsPluginId = 0;
        lastSeenExtraData = 0;
        status = _rwPluginRegistryReadDataChunks(&atomicTKList, stream, atom) != NULL;
        if (!status) {
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        if (lastSeenRightsPluginId != 0) {
            _rwPluginRegistryInvokeRights(&atomicTKList, lastSeenRightsPluginId, atom,
                                          lastSeenExtraData);
        }
        return atom;
    }
    RPWORLDERROR((E_RW_BADVERSION));
    return NULL;
}

/* Brings an atomic's bounding sphere up to date with its morph targets: interpolated between two,
 * one, or the first */
void _rpAtomicResyncInterpolatedSphere(RpAtomic *atomic) {
    RpGeometry *geom = atomic->geometry;
    RpInterpolator *interpolator;
    RpMorphTarget *startMorphTarget;
    RpMorphTarget *endMorphTarget;
    RwReal scale;

    if (geom == NULL) {
        return;
    }
    interpolator = &atomic->interpolator;
    if (interpolator->startMorphTarget == interpolator->endMorphTarget ||
        interpolator->startMorphTarget >= geom->numMorphTargets ||
        interpolator->endMorphTarget >= geom->numMorphTargets) {
        if (interpolator->startMorphTarget >= geom->numMorphTargets ||
            interpolator->endMorphTarget >= geom->numMorphTargets) {
            atomic->boundingSphere = geom->morphTarget[0].boundingSphere;
        } else {
            atomic->boundingSphere =
                geom->morphTarget[interpolator->startMorphTarget].boundingSphere;
        }
    } else {
        startMorphTarget = &geom->morphTarget[interpolator->startMorphTarget];
        endMorphTarget = &geom->morphTarget[interpolator->endMorphTarget];
        scale = interpolator->recipTime * interpolator->position;
        atomic->boundingSphere.radius = startMorphTarget->boundingSphere.radius +
                                        scale * (endMorphTarget->boundingSphere.radius -
                                                 startMorphTarget->boundingSphere.radius);
        atomic->boundingSphere.center.x =
            endMorphTarget->boundingSphere.center.x - startMorphTarget->boundingSphere.center.x;
        atomic->boundingSphere.center.y =
            endMorphTarget->boundingSphere.center.y - startMorphTarget->boundingSphere.center.y;
        atomic->boundingSphere.center.z =
            endMorphTarget->boundingSphere.center.z - startMorphTarget->boundingSphere.center.z;
        atomic->boundingSphere.center.x = atomic->boundingSphere.center.x * scale;
        atomic->boundingSphere.center.y = atomic->boundingSphere.center.y * scale;
        atomic->boundingSphere.center.z = atomic->boundingSphere.center.z * scale;
        atomic->boundingSphere.center.x =
            atomic->boundingSphere.center.x + startMorphTarget->boundingSphere.center.x;
        atomic->boundingSphere.center.y =
            atomic->boundingSphere.center.y + startMorphTarget->boundingSphere.center.y;
        atomic->boundingSphere.center.z =
            atomic->boundingSphere.center.z + startMorphTarget->boundingSphere.center.z;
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
    RwMatrix *matrix;
    RwReal atomicXScale2;
    RwReal atomicYScale2;
    RwReal atomicZScale2;

    if (atomic->interpolator.flags & rpINTERPOLATORDIRTYSPHERE) {
        _rpAtomicResyncInterpolatedSphere(atomic);
    }
    if (RwFrameDirty(frame) || (atomic->object.object.privateFlags & rpATOMICSPHEREDIRTY)) {
        matrix = RwFrameGetLTM(frame);
        RwV3dTransformPoint(&atomic->worldBoundingSphere.center, &atomic->boundingSphere.center,
                            matrix);
        if ((matrix->flags & rwMATRIXTYPEORTHONORMAL) != rwMATRIXTYPEORTHONORMAL) {
            /* a scaled frame scales the radius by its longest axis */
            atomicXScale2 = matrix->right.x * matrix->right.x + matrix->right.y * matrix->right.y +
                            matrix->right.z * matrix->right.z;
            atomicYScale2 = matrix->up.x * matrix->up.x + matrix->up.y * matrix->up.y +
                            matrix->up.z * matrix->up.z;
            atomicZScale2 = matrix->at.x * matrix->at.x + matrix->at.y * matrix->at.y +
                            matrix->at.z * matrix->at.z;
            atomic->worldBoundingSphere.radius =
                atomic->boundingSphere.radius *
                _rwSqrt(RwRealMax3(atomicXScale2, atomicYScale2, atomicZScale2));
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
RpClump *RpClumpForAllAtomics(RpClump *clump, RpAtomicCallBack callback, void *pData) {
    RwLLLink *cur;
    RwLLLink *end;
    RwLLLink *next;

    cur = clump->atomicList.link.next;
    end = &clump->atomicList.link;

    while (cur != end) {
        RpAtomic *atomic = CLUMPATOMICFROMLINK(cur);

        next = cur->next;
        if (callback(atomic, pData) == NULL) {
            return clump;
        }
        cur = next;
    }
    return clump;
}

/* Calls a function for each camera of a clump until it returns NULL */
RpClump *RpClumpForAllCameras(RpClump *clump, RwCameraCallBack callback, void *pData) {
    RwLLLink *cur;
    RwLLLink *end;
    RwLLLink *next;

    cur = clump->cameraList.link.next;
    end = &clump->cameraList.link;

    while (cur != end) {
        RwCamera *camera = CLUMPCAMERAFROMLINK(cur);

        next = cur->next;
        if (callback(camera, pData) == NULL) {
            return clump;
        }
        cur = next;
    }
    return clump;
}

/* Calls a function for each light of a clump until it returns NULL */
RpClump *RpClumpForAllLights(RpClump *clump, RpLightCallBack callback, void *pData) {
    RwLLLink *cur;
    RwLLLink *end;
    RwLLLink *next;

    cur = clump->lightList.link.next;
    end = &clump->lightList.link;

    while (cur != end) {
        RpLight *light = CLUMPLIGHTFROMLINK(cur);

        next = cur->next;
        if (callback(light, pData) == NULL) {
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
    RpClumpCameraExt *lightExt = CLUMPLIGHTEXT(light);

    rwLinkListRemoveLLLink(&lightExt->inClumpLink);
    lightExt->inClumpLink.prev = NULL;
    lightExt->inClumpLink.next = NULL;
    lightExt->clump = NULL;
    return clump;
}

/* Takes a camera out of its clump */
RpClump *RpClumpRemoveCamera(RpClump *clump, RwCamera *camera) {
    RpClumpCameraExt *cameraExt = CLUMPCAMERAEXT(camera);

    rwLinkListRemoveLLLink(&cameraExt->inClumpLink);
    cameraExt->inClumpLink.prev = NULL;
    cameraExt->inClumpLink.next = NULL;
    cameraExt->clump = NULL;
    return clump;
}

/* Reads a clump: its header, frame list and geometry list, then its atomics, lights (each on a
 * frame from the list) and cameras, then its plugin data */
RpClump *RpClumpStreamRead(RwStream *stream) {
    RwUInt32 size;
    RwUInt32 version;
    RwUInt32 chunkversion;
    RpClumpChunkInfo cl;
    RpClump *clump;
    RpAtomic *atom;
    RwBool status;
    RwInt32 i;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &size, &version)) {
        RPWORLDERROR((E_RW_READ));
        return NULL;
    }
    if (version >= rwLIBRARYBASEVERSION && version <= RW_STREAM_VERSION) {
        rwFrameList fl;
        rpGeometryList gl;

        status = RwStreamRead(stream, &cl, sizeof(cl)) == sizeof(cl);
        if (!status) {
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        RwMemNative32(&cl, sizeof(cl));

        clump = RpClumpCreate();
        if (clump == NULL) {
            return NULL;
        }

        if (!RwStreamFindChunk(stream, rwID_FRAMELIST, NULL, &chunkversion)) {
            RpClumpDestroy(clump);
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        status = _rwFrameListStreamRead(stream, &fl) != NULL;
        if (!status) {
            RpClumpDestroy(clump);
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        clump->object.parent = fl.frames[0];

        if (!RwStreamFindChunk(stream, rwID_GEOMETRYLIST, NULL, &chunkversion)) {
            _rwFrameListDeinitialize(&fl);
            RpClumpDestroy(clump);
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }
        status = GeometryListStreamRead(stream, &gl) != NULL;
        if (!status) {
            _rwFrameListDeinitialize(&fl);
            RpClumpDestroy(clump);
            RPWORLDERROR((E_RW_READ));
            return NULL;
        }

        for (i = 0; i < cl.numAtomics; i++) {
            status = RwStreamFindChunk(stream, rwID_ATOMIC, NULL, &version);
            if (status) {
                atom = ClumpAtomicStreamRead(stream, &fl, &gl);
                status = atom != NULL;
            }
            if (!status) {
                GeometryListDeinitialize(&gl);
                _rwFrameListDeinitialize(&fl);
                RpClumpDestroy(clump);
                RPWORLDERROR((E_RW_READ));
                return NULL;
            }
            rwLinkListAddLLLink(&clump->atomicList, &atom->inClumpLink);
            atom->clump = clump;
        }

        for (i = 0; i < cl.numLights; i++) {
            RpLight *light;
            RwInt32 frameIndex;
            RpClumpCameraExt *extension;

            status = FALSE;
            if (RwStreamFindChunk(stream, rwID_STRUCT, NULL, NULL) &&
                RwStreamReadInt32(stream, &frameIndex, sizeof(RwInt32)) != NULL) {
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
                GeometryListDeinitialize(&gl);
                _rwFrameListDeinitialize(&fl);
                RpClumpDestroy(clump);
                RPWORLDERROR((E_RW_READ));
                return NULL;
            }
            _rwObjectHasFrameSetFrame(light, fl.frames[frameIndex]);
            extension = CLUMPLIGHTEXT(light);
            rwLinkListAddLLLink(&clump->lightList, &extension->inClumpLink);
            extension->clump = clump;
        }

        for (i = 0; i < cl.numCameras; i++) {
            RwCamera *camera;
            RwInt32 frameIndex;
            RpClumpCameraExt *extension;

            status = FALSE;
            if (RwStreamFindChunk(stream, rwID_STRUCT, NULL, NULL) &&
                RwStreamReadInt32(stream, &frameIndex, sizeof(RwInt32)) != NULL) {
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
                GeometryListDeinitialize(&gl);
                _rwFrameListDeinitialize(&fl);
                RpClumpDestroy(clump);
                RPWORLDERROR((E_RW_READ));
                return NULL;
            }
            _rwObjectHasFrameSetFrame(camera, fl.frames[frameIndex]);
            extension = CLUMPCAMERAEXT(camera);
            rwLinkListAddLLLink(&clump->cameraList, &extension->inClumpLink);
            extension->clump = clump;
        }

        GeometryListDeinitialize(&gl);
        _rwFrameListDeinitialize(&fl);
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
                               RwPluginObjectConstructor constructCB,
                               RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB) {
    return _rwPluginRegistryAddPlugin(&atomicTKList, size, pluginID, constructCB, destructCB,
                                      copyCB);
}

RwInt32 RpClumpRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                              RwPluginObjectConstructor constructCB,
                              RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB) {
    return _rwPluginRegistryAddPlugin(&clumpTKList, size, pluginID, constructCB, destructCB,
                                      copyCB);
}

RwInt32 RpAtomicRegisterPluginStream(RwUInt32 pluginID, RwPluginDataChunkReadCallBack readCB,
                                     RwPluginDataChunkWriteCallBack writeCB,
                                     RwPluginDataChunkGetSizeCallBack getSizeCB) {
    return _rwPluginRegistryAddPluginStream(&atomicTKList, pluginID, readCB, writeCB, getSizeCB);
}

RwInt32 RpAtomicSetStreamAlwaysCallBack(RwUInt32 pluginID,
                                        RwBool (*alwaysCB)(void *object, RwInt32 offset,
                                                           RwInt32 size)) {
    return _rwPluginRegistryAddPlgnStrmlwysCB(&atomicTKList, pluginID, alwaysCB);
}

RwInt32 RpAtomicSetStreamRightsCallBack(RwUInt32 pluginID,
                                        RwBool (*rightsCB)(void *object, RwInt32 offset,
                                                           RwInt32 size, RwUInt32 extraData)) {
    return _rwPluginRegistryAddPlgnStrmRightsCB(&atomicTKList, pluginID, rightsCB);
}

RwInt32 RpAtomicGetPluginOffset(RwUInt32 pluginID) {
    return _rwPluginRegistryGetPluginOffset(&atomicTKList, pluginID);
}

RpAtomic *RpAtomicSetFrame(RpAtomic *atomic, RwFrame *frame) {
    _rwObjectHasFrameSetFrame(atomic, frame);
    atomic->object.object.privateFlags |= rpATOMICSPHEREDIRTY;
    return atomic;
}
