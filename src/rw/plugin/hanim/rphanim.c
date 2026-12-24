/* RenderWare hierarchical animation plugin (plugin ID 0x11E): the hierarchy data the plugin keeps
 * in frames, its stream format, the hierarchies themselves (created from a free list), and the
 * registration of the standard keyframe scheme. A debug build of another GameCube game with this
 * version of the library has most of these functions in rphanim.c. */
#include "rw/rphanim.h"
#include <string.h>
#include "layout_check.h"

#define rwMEMHINT_HANIM (rwMEMHINTDUR_EVENT | rpID_HANIMPLUGIN)

/* The plugin's globals. A debug build of another GameCube game with this version of the library has
 * the record with this name; its name for frameOffset is engineOffset. */
typedef struct RpHAnimAtomicGlobalVars {
    /* 0x0 */ RwInt32 frameOffset;       /* frame plugin offset */
    /* 0x4 */ RwFreeList *HAnimFreeList; /* RpHAnimHierarchy entries */
} RpHAnimAtomicGlobalVars;
CHECK_SIZEOF(RpHAnimAtomicGlobalVars, 0x8);

RpHAnimAtomicGlobalVars RpHAnimAtomicGlobals;
static RwFreeList _rpHAnimHierarchyFreeList;
static RwInt32 _rpHAnimHierarchyFreeListBlockSize = 128; /* hierarchies per free list block */
/* free list blocks allocated up front */
static RwInt32 _rpHAnimHierarchyFreeListPreallocBlocks = 1;

#define HANIMFRAME(frame)                                                                          \
    RWPLUGINOFFSET(RpHAnimFrameExtension, frame, RpHAnimAtomicGlobals.frameOffset)

/* Finds the nodes of hierarchy that belong to frame and its descendants (an RwFrame callback) */
static RwFrame *HAnimFramesLinkToHierarchy(RwFrame *frame, void *data) {
    RwInt32 i;
    RpHAnimHierarchy *hierarchy = data;

    for (i = 0; i < hierarchy->numNodes; i++) {
        if (hierarchy->pNodeInfo[i].nodeID == RpHAnimFrameGetID(frame)) {
            hierarchy->pNodeInfo[i].pFrame = frame;
        }
    }
    RwFrameUpdateObjects(frame);
    RwFrameForAllChildren(frame, HAnimFramesLinkToHierarchy, data);
    return frame;
}

/* engine plugin constructor: creates the hierarchy free list and registers the standard keyframe
 * scheme */
static void *HAnimOpen(void *instance, RwInt32 offset, RwInt32 size) {
    RtAnimInterpolatorInfo interpInfo;

    RpHAnimAtomicGlobals.HAnimFreeList = RwFreeListCreateAndPreallocateSpace(
        sizeof(RpHAnimHierarchy), _rpHAnimHierarchyFreeListBlockSize, 4,
        _rpHAnimHierarchyFreeListPreallocBlocks, &_rpHAnimHierarchyFreeList,
        rwMEMHINTDUR_GLOBAL | rpID_HANIMPLUGIN);
    if (RpHAnimAtomicGlobals.HAnimFreeList == NULL) {
        instance = NULL;
    }

    interpInfo.typeID = rpHANIMSTDKEYFRAMETYPEID;
    interpInfo.interpKeyFrameSize = sizeof(RpHAnimInterpFrame);
    interpInfo.animKeyFrameSize = sizeof(RpHAnimKeyFrame);
    /* the toolkit passes the scheme's frames untyped */
    interpInfo.keyFrameApplyCB = (RtAnimKeyFrameApplyCallBack)RpHAnimKeyFrameApply;
    interpInfo.keyFrameBlendCB = (RtAnimKeyFrameBlendCallBack)RpHAnimKeyFrameBlend;
    interpInfo.keyFrameInterpolateCB =
        (RtAnimKeyFrameInterpolateCallBack)RpHAnimKeyFrameInterpolate;
    interpInfo.keyFrameAddCB = (RtAnimKeyFrameAddCallBack)RpHAnimKeyFrameAdd;
    interpInfo.keyFrameMulRecipCB = (RtAnimKeyFrameMulRecipCallBack)RpHAnimKeyFrameMulRecip;
    interpInfo.keyFrameStreamReadCB = RpHAnimKeyFrameStreamRead;
    interpInfo.keyFrameStreamWriteCB = RpHAnimKeyFrameStreamWrite;
    interpInfo.keyFrameStreamGetSizeCB = RpHAnimKeyFrameStreamGetSize;
    interpInfo.customDataSize = 0;
    RtAnimRegisterInterpolationScheme(&interpInfo);
    return instance;
}

/* engine plugin destructor: destroys the hierarchy free list */
static void *HAnimClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (RpHAnimAtomicGlobals.HAnimFreeList != NULL) {
        RwFreeListDestroy(RpHAnimAtomicGlobals.HAnimFreeList);
        RpHAnimAtomicGlobals.HAnimFreeList = NULL;
    }
    return instance;
}

/* frame plugin constructor */
static void *HAnimConstructor(void *object, RwInt32 offset, RwInt32 size) {
    RpHAnimFrameExtension *frameExt = HANIMFRAME(object);

    frameExt->hierarchy = NULL;
    frameExt->id = -1;
    return object;
}

/* frame plugin destructor: detaches the frame from its hierarchy's nodes, and destroys the
 * hierarchy if the frame holds it */
static void *HAnimDestructor(void *object, RwInt32 offset, RwInt32 size) {
    RpHAnimFrameExtension *frameExt = HANIMFRAME(object);
    RpHAnimHierarchy *pHierarchy = frameExt->hierarchy;
    RwInt32 frameNum;

    if (pHierarchy != NULL) {
        for (frameNum = 0; frameNum < pHierarchy->numNodes; frameNum++) {
            pHierarchy->pNodeInfo[frameNum].pFrame = NULL;
        }
        if (pHierarchy->parentFrame == object) {
            RpHAnimHierarchyDestroy(pHierarchy);
        }
        frameExt->hierarchy = NULL;
    }
    frameExt->id = -1;
    return object;
}

/* frame plugin copy: copies the ID, and a hierarchy the frame holds (unless it is a sub
 * hierarchy) without its frames */
static void *HAnimCopy(void *dstObject, const void *srcObject, RwInt32 offset, RwInt32 size) {
    const RpHAnimFrameExtension *srcFrameExt = HANIMFRAME(srcObject);
    RpHAnimHierarchy *srcHierarchy = srcFrameExt->hierarchy;
    RpHAnimFrameExtension *dstFrameExt = HANIMFRAME(dstObject);
    RpHAnimHierarchy *dstHierarchy;
    RwInt32 i;

    dstFrameExt->id = srcFrameExt->id;
    if (srcHierarchy != NULL && !(srcHierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY)) {
        dstHierarchy =
            RpHAnimHierarchyCreate(srcHierarchy->numNodes, NULL, NULL, srcHierarchy->flags,
                                   srcHierarchy->currentAnim->maxInterpKeyFrameSize);
        for (i = 0; i < dstHierarchy->numNodes; i++) {
            dstHierarchy->pNodeInfo[i].pFrame = NULL;
            dstHierarchy->pNodeInfo[i].flags = srcHierarchy->pNodeInfo[i].flags;
            dstHierarchy->pNodeInfo[i].nodeIndex = srcHierarchy->pNodeInfo[i].nodeIndex;
            dstHierarchy->pNodeInfo[i].nodeID = srcHierarchy->pNodeInfo[i].nodeID;
        }
        dstFrameExt->hierarchy = dstHierarchy;
        dstHierarchy->parentFrame = dstObject;
    }
    return dstObject;
}

/* frame plugin stream write: version 0x100, the ID, then the node count (0 for none) and, for a
 * hierarchy the frame holds, its flags, keyframe size and nodes */
static RwStream *HAnimWrite(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                            RwInt32 size) {
    RwInt32 i;
    const RpHAnimFrameExtension *frameExt;
    RpHAnimNodeInfo *pNodeInfo;
    RpHAnimHierarchy *animHierarchy;
    RwInt32 streamVersion = 0x100;
    RwInt32 numNodes;

    if (RwStreamWriteInt32(stream, &streamVersion, sizeof(streamVersion)) == NULL) {
        return NULL;
    }
    frameExt = HANIMFRAME(object);
    if (RwStreamWriteInt32(stream, &frameExt->id, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    animHierarchy = frameExt->hierarchy;
    if (animHierarchy != NULL && !(animHierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY)) {
        if (RwStreamWriteInt32(stream, &animHierarchy->numNodes, sizeof(RwInt32)) == NULL) {
            return NULL;
        }
        if (RwStreamWriteInt32(stream, &animHierarchy->flags, sizeof(RwInt32)) == NULL) {
            return NULL;
        }
        if (RwStreamWriteInt32(stream, &animHierarchy->currentAnim->maxInterpKeyFrameSize,
                               sizeof(RwInt32)) == NULL) {
            return NULL;
        }
        pNodeInfo = animHierarchy->pNodeInfo;
        for (i = 0; i < animHierarchy->numNodes; pNodeInfo++, i++) {
            if (RwStreamWriteInt32(stream, &pNodeInfo->nodeID, sizeof(RwInt32)) == NULL) {
                return NULL;
            }
            if (RwStreamWriteInt32(stream, &pNodeInfo->nodeIndex, sizeof(RwInt32)) == NULL) {
                return NULL;
            }
            if (RwStreamWriteInt32(stream, &pNodeInfo->flags, sizeof(RwInt32)) == NULL) {
                return NULL;
            }
        }
    } else {
        numNodes = 0;
        if (RwStreamWriteInt32(stream, &numNodes, sizeof(numNodes)) == NULL) {
            return NULL;
        }
    }
    return stream;
}

/* frame plugin stream read */
static RwStream *HAnimRead(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                           RwInt32 size) {
    RwInt32 i;
    RwInt32 numNodes;
    RwInt32 streamVersion;
    RpHAnimNodeInfo *pNodeInfo;
    RpHAnimHierarchy *pHierarchy;
    RpHAnimFrameExtension *frameExt = HANIMFRAME(object);
    RpHAnimHierarchyFlag flags;
    RwInt32 maxInterpKeyFrameSize;
    void *ptr;

    if (RwStreamReadInt32(stream, &streamVersion, sizeof(streamVersion)) == NULL) {
        return NULL;
    }
    if (streamVersion != 0x100) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, &frameExt->id, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, &numNodes, sizeof(numNodes)) == NULL) {
        return NULL;
    }
    if (numNodes > 0) {
        if (RwStreamReadInt32(stream, (RwInt32 *)&flags, sizeof(flags)) == NULL) {
            return NULL;
        }
        if (RwStreamReadInt32(stream, &maxInterpKeyFrameSize, sizeof(maxInterpKeyFrameSize)) ==
            NULL) {
            return NULL;
        }
        pHierarchy = RwFreeListAlloc(RpHAnimAtomicGlobals.HAnimFreeList, rwMEMHINT_HANIM);
        /* (sic) clears the hierarchy before the check for a failed allocation, as the original
         * does */
        memset(pHierarchy, 0, sizeof(RpHAnimHierarchy));
        if (pHierarchy != NULL) {
            pHierarchy->currentAnim = RtAnimInterpolatorCreate(numNodes, maxInterpKeyFrameSize);
            pHierarchy->flags = flags;
            pHierarchy->parentFrame = object;
            pHierarchy->numNodes = numNodes;
            pHierarchy->parentHierarchy = pHierarchy;
            if (pHierarchy->flags & rpHANIMHIERARCHYNOMATRICES) {
                pHierarchy->pMatrixArray = NULL;
                pHierarchy->pMatrixArrayUnaligned = NULL;
            } else {
                ptr = RwMalloc(numNodes * sizeof(RwMatrix) + 15, rwMEMHINT_HANIM);
                pHierarchy->pMatrixArray = (RwMatrix *)(((RwUInt32)ptr + 15) & ~15);
                pHierarchy->pMatrixArrayUnaligned = ptr;
            }
            pHierarchy->pNodeInfo = RwMalloc(numNodes * sizeof(RpHAnimNodeInfo), rwMEMHINT_HANIM);

            pNodeInfo = pHierarchy->pNodeInfo;
            for (i = 0; i < pHierarchy->numNodes; pNodeInfo++, i++) {
                if (RwStreamReadInt32(stream, &pNodeInfo->nodeID, sizeof(RwInt32)) == NULL) {
                    return NULL;
                }
                if (RwStreamReadInt32(stream, &pNodeInfo->nodeIndex, sizeof(RwInt32)) == NULL) {
                    return NULL;
                }
                if (RwStreamReadInt32(stream, &pNodeInfo->flags, sizeof(RwInt32)) == NULL) {
                    return NULL;
                }
                pNodeInfo->pFrame = NULL;
            }
        }
        frameExt->hierarchy = pHierarchy;
    }
    return stream;
}

/* frame plugin stream size: nothing for a frame without an ID or hierarchy */
static RwInt32 HAnimSize(const void *object, RwInt32 offset, RwInt32 sizeInObject) {
    RwBool needToStream;
    const RpHAnimFrameExtension *frameExt = HANIMFRAME(object);
    RwInt32 size;

    needToStream = frameExt->id != -1 || frameExt->hierarchy != NULL;
    if (needToStream) {
        size = 3 * sizeof(RwInt32);
        if (frameExt->hierarchy != NULL &&
            !(frameExt->hierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY)) {
            size += 2 * sizeof(RwInt32) + frameExt->hierarchy->numNodes * (3 * sizeof(RwInt32));
        }
        return size;
    }
    return 0;
}

/* Attaches the plugin to the engine and to frames and registers its stream callbacks */
RwBool RpHAnimPluginAttach(void) {
    RwInt32 success;

    if (RwEngineRegisterPlugin(0, rpID_HANIMPLUGIN, HAnimOpen, HAnimClose) < 0) {
        return FALSE;
    }
    RpHAnimAtomicGlobals.frameOffset =
        RwFrameRegisterPlugin(sizeof(RpHAnimFrameExtension), rpID_HANIMPLUGIN, HAnimConstructor,
                              HAnimDestructor, HAnimCopy);
    success = RwFrameRegisterPluginStream(rpID_HANIMPLUGIN, HAnimRead, HAnimWrite, HAnimSize);
    return success >= 0 && RpHAnimAtomicGlobals.frameOffset >= 0;
}

/* Creates a hierarchy of numNodes nodes with the given node flags and IDs (either may be NULL) */
RpHAnimHierarchy *RpHAnimHierarchyCreate(RwInt32 numNodes, RwUInt32 *nodeFlags, RwInt32 *nodeIDs,
                                         RpHAnimHierarchyFlag flags,
                                         RwInt32 maxInterpKeyFrameSize) {
    void *ptr;
    RpHAnimHierarchy *pHierarchy;
    RwInt32 node;

    ptr = RwFreeListAlloc(RpHAnimAtomicGlobals.HAnimFreeList, rwMEMHINT_HANIM);
    pHierarchy = ptr;
    pHierarchy->currentAnim = RtAnimInterpolatorCreate(numNodes, maxInterpKeyFrameSize);
    pHierarchy->flags = flags;
    pHierarchy->numNodes = numNodes;
    pHierarchy->parentFrame = NULL;
    if (!(flags & rpHANIMHIERARCHYNOMATRICES)) {
        ptr = RwMalloc(numNodes * sizeof(RwMatrix) + 15, rwMEMHINT_HANIM);
        pHierarchy->pMatrixArray = (RwMatrix *)(((RwUInt32)ptr + 15) & ~15);
        pHierarchy->pMatrixArrayUnaligned = ptr;
    } else {
        pHierarchy->pMatrixArray = NULL;
        pHierarchy->pMatrixArrayUnaligned = NULL;
    }
    pHierarchy->pNodeInfo = RwMalloc(numNodes * sizeof(RpHAnimNodeInfo), rwMEMHINT_HANIM);
    for (node = 0; node < numNodes; node++) {
        pHierarchy->pNodeInfo[node].pFrame = NULL;
        if (nodeIDs != NULL) {
            pHierarchy->pNodeInfo[node].nodeID = nodeIDs[node];
        }
        pHierarchy->pNodeInfo[node].nodeIndex = node;
        if (nodeFlags != NULL) {
            pHierarchy->pNodeInfo[node].flags = nodeFlags[node];
        }
    }
    pHierarchy->parentHierarchy = pHierarchy;
    return pHierarchy;
}

/* Destroys a hierarchy and detaches it from the frame that holds it */
RpHAnimHierarchy *RpHAnimHierarchyDestroy(RpHAnimHierarchy *hierarchy) {
    RwFrame *parentFrame = hierarchy->parentFrame;

    if (!(hierarchy->flags & rpHANIMHIERARCHYSUBHIERARCHY)) {
        if (!(hierarchy->flags & rpHANIMHIERARCHYNOMATRICES)) {
            RwFree(hierarchy->pMatrixArrayUnaligned);
        }
        RwFree(hierarchy->pNodeInfo);
    }
    hierarchy->pMatrixArrayUnaligned = NULL;
    hierarchy->pMatrixArray = NULL;
    hierarchy->pNodeInfo = NULL;
    RtAnimInterpolatorDestroy(hierarchy->currentAnim);
    RwFreeListFree(RpHAnimAtomicGlobals.HAnimFreeList, hierarchy);
    if (parentFrame != NULL) {
        HANIMFRAME(parentFrame)->hierarchy = NULL;
    }
    return NULL;
}

/* Attaches a hierarchy to the frames below its parent frame by their IDs */
RpHAnimHierarchy *RpHAnimHierarchyAttach(RpHAnimHierarchy *hierarchy) {
    HAnimFramesLinkToHierarchy(hierarchy->parentFrame, hierarchy);
    return hierarchy;
}

/* The hierarchy a frame holds */
RpHAnimHierarchy *RpHAnimFrameGetHierarchy(RwFrame *frame) {
    return HANIMFRAME(frame)->hierarchy;
}

/* The ID of a frame */
RwInt32 RpHAnimFrameGetID(RwFrame *frame) {
    return HANIMFRAME(frame)->id;
}
