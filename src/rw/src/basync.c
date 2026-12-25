/* RenderWare frame synchronization: the LTMs of dirty hierarchies are rebuilt from their modelling
 * matrices, and the objects attached to their frames are synchronized. */
#include "rw/rwcore.h"
#include <stddef.h>

/* The object a link in a frame's object list belongs to */
#define OBJECTFROMFRAMELINK(link)                                                                  \
    ((RwObjectHasFrame *)((RwUInt8 *)(link) - offsetof(RwObjectHasFrame, lFrame)))

/* Calls the sync function of each object attached to a frame */
#define FRAMESYNCOBJECTS(frame)                                                                    \
    do {                                                                                           \
        if ((frame)->objectList.link.next != &(frame)->objectList.link) {                          \
            RwLLLink *current = (frame)->objectList.link.next;                                     \
            RwLLLink *end = &(frame)->objectList.link;                                             \
                                                                                                   \
            while (current != end) {                                                               \
                RwObjectHasFrame *object = OBJECTFROMFRAMELINK(current);                           \
                                                                                                   \
                object->sync(object);                                                              \
                current = current->next;                                                           \
            }                                                                                      \
        }                                                                                          \
    } while (0)

/* Synchronizes a list of sibling frames and their descendants: the LTMs where they or an ancestor
 * are marked, and every attached object */
static void FrameSyncHierarchyRecurse(RwFrame *frame, RwInt32 flags) {
    while (frame != NULL) {
        RwInt32 accumflags = flags | frame->object.privateFlags;

        if (accumflags & rwFRAMEPRIVATESUBTREESYNCLTM) {
            RwMatrixMultiply(&frame->ltm, &frame->modelling,
                             &((RwFrame *)frame->object.parent)->ltm);
        }
        FRAMESYNCOBJECTS(frame);
        frame->object.privateFlags &=
            ~(rwFRAMEPRIVATESUBTREESYNCLTM | rwFRAMEPRIVATESUBTREESYNCOBJ);
        FrameSyncHierarchyRecurse(frame->child, accumflags);
        frame = frame->next;
    }
}

/* Synchronizes the objects attached to a list of sibling frames and their descendants */
static void FrameSyncHierarchyRecurseNoLTM(RwFrame *frame) {
    while (frame != NULL) {
        FRAMESYNCOBJECTS(frame);
        frame->object.privateFlags &= ~rwFRAMEPRIVATESUBTREESYNCOBJ;
        FrameSyncHierarchyRecurseNoLTM(frame->child);
        frame = frame->next;
    }
}

/* Synchronizes a dirty hierarchy from its root */
static void FrameSyncHierarchy(RwFrame *frame) {
    RwInt32 oldFlags = frame->object.privateFlags;

    if (oldFlags & rwFRAMEPRIVATEHIERARCHYSYNCLTM) {
        /* The root's LTM is its modelling matrix */
        if (oldFlags & rwFRAMEPRIVATESUBTREESYNCLTM) {
            frame->ltm = frame->modelling;
        }
        FRAMESYNCOBJECTS(frame);
        FrameSyncHierarchyRecurse(frame->child, oldFlags & rwFRAMEPRIVATESUBTREESYNCLTM);
    } else {
        FRAMESYNCOBJECTS(frame);
        FrameSyncHierarchyRecurseNoLTM(frame->child);
    }
    frame->object.privateFlags =
        oldFlags & ~(rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ |
                     rwFRAMEPRIVATESUBTREESYNCLTM | rwFRAMEPRIVATESUBTREESYNCOBJ);
}

/* Synchronizes every dirty hierarchy and empties the dirty list */
RwBool _rwFrameSyncDirty(void) {
    RwLLLink *lpFrameCur = RwEngineInstance->dirtyFrameList.link.next;
    RwLLLink *lpFrameEnd = &RwEngineInstance->dirtyFrameList.link;

    while (lpFrameCur != lpFrameEnd) {
        RwFrame *rootFrame =
            (RwFrame *)((RwUInt8 *)lpFrameCur - offsetof(RwFrame, inDirtyListLink));

        FrameSyncHierarchy(rootFrame);
        lpFrameCur = lpFrameCur->next;
    }
    rwLinkListInitialize(&RwEngineInstance->dirtyFrameList);
    return TRUE;
}

/* Rebuilds the LTMs of a list of sibling frames and their descendants where they or an ancestor
 * are marked */
static void FrameSyncHierarchyLTMRecurse(RwFrame *frame, RwInt32 flags) {
    while (frame != NULL) {
        RwInt32 accumflags = flags | frame->object.privateFlags;

        if (accumflags & rwFRAMEPRIVATESUBTREESYNCLTM) {
            RwMatrixMultiply(&frame->ltm, &frame->modelling,
                             &((RwFrame *)frame->object.parent)->ltm);
            frame->object.privateFlags = frame->object.privateFlags & ~rwFRAMEPRIVATESUBTREESYNCLTM;
        }
        FrameSyncHierarchyLTMRecurse(frame->child, accumflags);
        frame = frame->next;
    }
}

void _rwFrameSyncHierarchyLTM(RwFrame *frame) {
    RwInt32 oldFlags = frame->object.privateFlags;

    if (oldFlags & rwFRAMEPRIVATESUBTREESYNCLTM) {
        frame->ltm = frame->modelling;
    }
    FrameSyncHierarchyLTMRecurse(frame->child, oldFlags);
    frame->object.privateFlags =
        oldFlags & ~(rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATESUBTREESYNCLTM);
}
