/* RenderWare frames: the frame module, creating, cloning and destroying frames and hierarchies,
 * adding and removing children, transforming frames and marking them dirty. */
#include "rw/rwcore.h"
#include "layout_check.h"

/* The engine globals of the frame module */
typedef struct rwFrameGlobals {
    /* 0x0 */ RwFreeList *frameFreeList;
} rwFrameGlobals;
CHECK_SIZEOF(rwFrameGlobals, 0x4);

#define RWFRAMEGLOBAL(var)                                                                         \
    (RWPLUGINOFFSET(rwFrameGlobals, RwEngineInstance, frameModule.globalsOffset)->var)

/* The frame plugin registry */
RwPluginRegistry frameTKList = {sizeof(RwFrame), sizeof(RwFrame), 0, 0, NULL, NULL};

static RwInt32 _rwFrameFreeListBlockSize = 50;     /* frames per free list block */
static RwInt32 _rwFrameFreeListPreallocBlocks = 1; /* free list blocks to preallocate */

static RwModuleInfo frameModule;

/* Opens the frame module: its free list of frames with their plugins' data, and the dirty frame
 * list */
void *_rwFrameOpen(void *instance, RwInt32 offset, RwInt32 size) {
    static RwFreeList frameFreeList;

    frameModule.globalsOffset = offset;
    RWFRAMEGLOBAL(frameFreeList) = RwFreeListCreateAndPreallocateSpace(
        frameTKList.sizeOfStruct, _rwFrameFreeListBlockSize, 4, _rwFrameFreeListPreallocBlocks,
        &frameFreeList, rwMEMHINTDUR_GLOBAL | rwID_FRAMELIST);
    if (RWFRAMEGLOBAL(frameFreeList) == NULL) {
        return NULL;
    }
    rwLinkListInitialize(&RwEngineInstance->dirtyFrameList);
    frameModule.numInstances++;
    return instance;
}

void *_rwFrameClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (RWFRAMEGLOBAL(frameFreeList) != NULL) {
        RwFreeListDestroy(RWFRAMEGLOBAL(frameFreeList));
        RWFRAMEGLOBAL(frameFreeList) = NULL;
    }
    frameModule.numInstances--;
    return instance;
}

/* Sets the root of a frame and its descendants */
static void rwSetHierarchyRoot(RwFrame *frame, RwFrame *root) {
    frame->root = root;
    frame = frame->child;
    while (frame != NULL) {
        rwSetHierarchyRoot(frame, root);
        frame = frame->next;
    }
}

/* Clones a frame and its descendants into the hierarchy under root (or a new hierarchy when root
 * is NULL). Each original frame's root is left pointing at its clone, which _rwFramePurgeClone
 * undoes. */
static RwFrame *rwFrameCloneRecurse(RwFrame *oldFrame, RwFrame *root) {
    RwFrame *newFrame;
    RwFrame *child;

    newFrame = (RwFrame *)RwFreeListAlloc(RWFRAMEGLOBAL(frameFreeList),
                                          rwMEMHINTDUR_EVENT | rwID_FRAMELIST);
    if (newFrame == NULL) {
        return NULL;
    }
    if (root == NULL) {
        root = newFrame;
    }

    RWOBJECTCOPY(&newFrame->object, &oldFrame->object);
    rwLinkListInitialize(&newFrame->objectList);
    newFrame->object.parent = NULL; /* stored again, as in the original */
    newFrame->modelling = oldFrame->modelling;
    newFrame->child = NULL;
    newFrame->next = NULL;
    newFrame->root = root;
    oldFrame->root = newFrame;

    child = oldFrame->child;
    while (child != NULL) {
        RwFrame *newChild = rwFrameCloneRecurse(child, root);

        if (newChild == NULL) {
            RwFrameDestroyHierarchy(newFrame);
            return NULL;
        }
        newChild->next = newFrame->child;
        newFrame->child = newChild;
        newChild->object.parent = newFrame;
        child = child->next;
    }

    _rwPluginRegistryInitObject(&frameTKList, newFrame);
    _rwPluginRegistryCopyObject(&frameTKList, newFrame, oldFrame);
    return newFrame;
}

/* Clones a hierarchy; the clone needs synchronizing */
RwFrame *_rwFrameCloneAndLinkClones(RwFrame *root) {
    RwFrame *clone;

    clone = rwFrameCloneRecurse(root, NULL);
    if (clone != NULL) {
        clone->object.privateFlags &=
            ~(rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ);
        RwFrameUpdateObjects(clone);
    }
    return clone;
}

/* Points the frames of a cloned hierarchy at their real root again */
RwFrame *_rwFramePurgeClone(RwFrame *root) {
    RwFrame *parent = (RwFrame *)root->object.parent;

    if (parent != NULL) {
        rwSetHierarchyRoot(root, parent->root);
    } else {
        rwSetHierarchyRoot(root, root);
    }
    return root;
}

RwBool RwFrameDirty(const RwFrame *frame) {
    RwBool ret = frame->root->object.privateFlags &
                 (rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ);

    return ret;
}

/* Creates a frame: an identity modelling matrix and LTM, the root of its own hierarchy */
/* Sets up a new frame: identity matrices, no parent and no children */
static void rwFrameInternalInit(RwFrame *frame) {
    RWOBJECTINITIALIZE(&frame->object, rwFRAME, 0);
    rwLinkListInitialize(&frame->objectList);

    frame->modelling.flags = rwMATRIXTYPEORTHONORMAL;
    RwMatrixSetIdentity(&frame->modelling);
    frame->ltm.flags = rwMATRIXTYPEORTHONORMAL;
    RwMatrixSetIdentity(&frame->ltm);

    frame->child = NULL;
    frame->next = NULL;
    frame->root = frame;
}

RwFrame *RwFrameCreate(void) {
    RwFrame *frame;

    frame = (RwFrame *)RwFreeListAlloc(RWFRAMEGLOBAL(frameFreeList),
                                       rwMEMHINTDUR_EVENT | rwID_FRAMELIST);
    if (frame == NULL) {
        return NULL;
    }

    rwFrameInternalInit(frame);
    _rwPluginRegistryInitObject(&frameTKList, frame);
    return frame;
}

/* Takes a frame out of its hierarchy and the dirty list. Its children's parent pointers are
 * cleared; their cached root pointers, and their descendants', are left unchanged. */
static void _rwFrameInternalDeInit(RwFrame *frame) {
    RwFrame *parent = (RwFrame *)frame->object.parent;
    RwFrame *child;

    if (parent != NULL) {
        RwFrameRemoveChild(frame);
    }
    if (frame->object.privateFlags &
        (rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ)) {
        rwLinkListRemoveLLLink(&frame->inDirtyListLink);
    }
    for (child = frame->child; child != NULL; child = child->next) {
        child->object.parent = NULL;
    }
}

/* Destroys a frame, without its children */
RwBool RwFrameDestroy(RwFrame *frame) {
    _rwPluginRegistryDeInitObject(&frameTKList, frame);
    _rwFrameInternalDeInit(frame);
    RwFreeListFree(RWFRAMEGLOBAL(frameFreeList), frame);
    return TRUE;
}

/* Deinitializes a frame of a hierarchy being destroyed */
static void FrameDestroyRecurseDeInitLeaf(RwFrame *frame) {
    _rwPluginRegistryDeInitObject(&frameTKList, frame);
    if (frame->object.privateFlags &
        (rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ)) {
        rwLinkListRemoveLLLink(&frame->inDirtyListLink);
    }
}

/* Deinitializes and frees a frame of a hierarchy being destroyed */
static void rwFrameDestroyRecurseDestroyLeaf(RwFrame *frame) {
    FrameDestroyRecurseDeInitLeaf(frame);
    RwFreeListFree(RWFRAMEGLOBAL(frameFreeList), frame);
}

/* Destroys a frame and its descendants */
static void rwFrameDestroyRecurse(RwFrame *frame) {
    if (frame != NULL) {
        RwFrame *child = frame->child;

        while (child != NULL) {
            RwFrame *nextChild = child->next;

            rwFrameDestroyRecurse(child);
            child = nextChild;
        }
        rwFrameDestroyRecurseDestroyLeaf(frame);
    }
}

RwBool RwFrameDestroyHierarchy(RwFrame *frame) {
    rwFrameDestroyRecurse(frame);
    return TRUE;
}

/* Marks a frame's hierarchy for synchronizing: its root joins the dirty list, and the frame's
 * subtree is marked */
RwFrame *RwFrameUpdateObjects(RwFrame *frame) {
    RwUInt32 oldFlags = frame->root->object.privateFlags;

    if (!(oldFlags & (rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ))) {
        rwLinkListAddLLLink(&RwEngineInstance->dirtyFrameList, &frame->root->inDirtyListLink);
    }
    frame->root->object.privateFlags =
        oldFlags | rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ;
    frame->object.privateFlags |= rwFRAMEPRIVATESUBTREESYNCLTM | rwFRAMEPRIVATESUBTREESYNCOBJ;
    return frame;
}

/* The frame's LTM, after synchronizing its hierarchy's LTMs if they are dirty */
RwMatrix *RwFrameGetLTM(RwFrame *frame) {
    if (frame->root->object.privateFlags & rwFRAMEPRIVATEHIERARCHYSYNCLTM) {
        _rwFrameSyncHierarchyLTM(frame->root);
    }
    return &frame->ltm;
}

RwFrame *RwFrameGetRoot(const RwFrame *frame) {
    return frame->root;
}

/* Adds a child without marking it dirty; the child leaves its old parent first */
RwFrame *RwFrameAddChildNoUpdate(RwFrame *parent, RwFrame *child) {
    if (child->object.parent != NULL) {
        RwFrameRemoveChild(child);
    }
    child->next = parent->child;
    parent->child = child;
    child->object.parent = parent;
    rwSetHierarchyRoot(child, parent->root);
    return parent;
}

/* Adds a child; the child leaves its old parent and the dirty list, and is marked dirty in its new
 * hierarchy */
RwFrame *RwFrameAddChild(RwFrame *parent, RwFrame *child) {
    if (child->object.parent != NULL) {
        RwFrameRemoveChild(child);
    }
    child->next = parent->child;
    parent->child = child;
    child->object.parent = parent;
    rwSetHierarchyRoot(child, parent->root);

    if (child->object.privateFlags &
        (rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ)) {
        rwLinkListRemoveLLLink(&child->inDirtyListLink);
        child->object.privateFlags &=
            ~(rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ);
    }
    RwFrameUpdateObjects(child);
    return parent;
}

/* Removes a frame from its parent's children; it becomes the dirty root of its own hierarchy */
RwFrame *RwFrameRemoveChild(RwFrame *child) {
    RwFrame *curFrame = ((RwFrame *)child->object.parent)->child;

    if (curFrame == child) {
        ((RwFrame *)child->object.parent)->child = child->next;
    } else {
        while (curFrame->next != child) {
            curFrame = curFrame->next;
        }
        curFrame->next = child->next;
    }

    child->object.parent = NULL;
    child->next = NULL;
    rwSetHierarchyRoot(child, child);
    RwFrameUpdateObjects(child);
    return child;
}

RwFrame *RwFrameForAllChildren(RwFrame *frame, RwFrameCallBack callBack, void *data) {
    RwFrame *childFrame = frame->child;

    while (childFrame != NULL) {
        RwFrame *nextChildFrame = childFrame->next;

        if (callBack(childFrame, data) == NULL) {
            return frame;
        }
        childFrame = nextChildFrame;
    }
    return frame;
}

RwFrame *RwFrameTranslate(RwFrame *frame, const RwV3d *translation, RwOpCombineType combineOp) {
    RwMatrixTranslate(&frame->modelling, translation, combineOp);
    RwFrameUpdateObjects(frame);
    return frame;
}

RwFrame *RwFrameScale(RwFrame *frame, const RwV3d *scale, RwOpCombineType combine) {
    RwMatrixScale(&frame->modelling, scale, combine);
    RwFrameUpdateObjects(frame);
    return frame;
}

RwFrame *RwFrameTransform(RwFrame *frame, const RwMatrix *transform, RwOpCombineType combineOp) {
    RwMatrixTransform(&frame->modelling, transform, combineOp);
    RwFrameUpdateObjects(frame);
    return frame;
}

RwFrame *RwFrameRotate(RwFrame *frame, const RwV3d *axis, RwReal angle, RwOpCombineType combineOp) {
    RwMatrixRotate(&frame->modelling, axis, angle, combineOp);
    RwFrameUpdateObjects(frame);
    return frame;
}

RwFrame *RwFrameSetIdentity(RwFrame *frame) {
    RwMatrixSetIdentity(&frame->modelling);
    RwFrameUpdateObjects(frame);
    return frame;
}

RwInt32 RwFrameRegisterPlugin(RwInt32 size, RwUInt32 pluginID,
                              RwPluginObjectConstructor constructCB,
                              RwPluginObjectDestructor destructCB, RwPluginObjectCopy copyCB) {
    RwInt32 ret =
        _rwPluginRegistryAddPlugin(&frameTKList, size, pluginID, constructCB, destructCB, copyCB);

    return ret;
}
