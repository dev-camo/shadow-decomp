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
            RwLLLink *link_ = (frame)->objectList.link.next;                                       \
            RwLLLink *end_ = &(frame)->objectList.link;                                            \
                                                                                                   \
            while (link_ != end_) {                                                                \
                RwObjectHasFrame *object_ = OBJECTFROMFRAMELINK(link_);                            \
                                                                                                   \
                object_->sync(object_);                                                            \
                link_ = link_->next;                                                               \
            }                                                                                      \
        }                                                                                          \
    } while (0)

/* Synchronizes a list of sibling frames and their descendants: the LTMs where they or an ancestor
 * are marked, and every attached object */
static void FrameSyncHierarchyRecurse(RwFrame *frame, RwInt32 flags) {
    while (frame != NULL) {
        RwInt32 accumFlags = flags | frame->object.privateFlags;

        if (accumFlags & rwFRAMEPRIVATESUBTREESYNCLTM) {
            RwFrame *parent = (RwFrame *)frame->object.parent;

            RwMatrixMultiply(&frame->ltm, &frame->modelling, &parent->ltm);
        }
        FRAMESYNCOBJECTS(frame);
        frame->object.privateFlags &=
            ~(rwFRAMEPRIVATESUBTREESYNCLTM | rwFRAMEPRIVATESUBTREESYNCOBJ);
        FrameSyncHierarchyRecurse(frame->child, accumFlags);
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
static void FrameSyncHierarchy(RwFrame *root) {
    RwUInt8 flags = root->object.privateFlags;

    if (flags & rwFRAMEPRIVATEHIERARCHYSYNCLTM) {
        RwUInt8 rootFlags = flags & rwFRAMEPRIVATESUBTREESYNCLTM;

        /* The root's LTM is its modelling matrix */
        if (rootFlags) {
            root->ltm = root->modelling;
        }
        FRAMESYNCOBJECTS(root);
        FrameSyncHierarchyRecurse(root->child, rootFlags);
    } else {
        FRAMESYNCOBJECTS(root);
        FrameSyncHierarchyRecurseNoLTM(root->child);
    }
    root->object.privateFlags =
        flags & ~(rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATEHIERARCHYSYNCOBJ |
                  rwFRAMEPRIVATESUBTREESYNCLTM | rwFRAMEPRIVATESUBTREESYNCOBJ);
}

/* Synchronizes every dirty hierarchy and empties the dirty list */
RwBool _rwFrameSyncDirty(void) {
    RwLLLink *end = &RwEngineInstance->dirtyFrameList.link;
    RwLLLink *link;

    for (link = end->next; link != end; link = link->next) {
        FrameSyncHierarchy((RwFrame *)((RwUInt8 *)link - offsetof(RwFrame, inDirtyListLink)));
    }
    rwLinkListInitialize(&RwEngineInstance->dirtyFrameList);
    return TRUE;
}

/* Rebuilds the LTMs of a list of sibling frames and their descendants where they or an ancestor
 * are marked */
static void FrameSyncHierarchyLTMRecurse(RwFrame *frame, RwInt32 flags) {
    while (frame != NULL) {
        RwInt32 accumFlags = flags | frame->object.privateFlags;

        if (accumFlags & rwFRAMEPRIVATESUBTREESYNCLTM) {
            RwFrame *parent = (RwFrame *)frame->object.parent;

            RwMatrixMultiply(&frame->ltm, &frame->modelling, &parent->ltm);
            frame->object.privateFlags &= ~rwFRAMEPRIVATESUBTREESYNCLTM;
        }
        FrameSyncHierarchyLTMRecurse(frame->child, accumFlags);
        frame = frame->next;
    }
}

void _rwFrameSyncHierarchyLTM(RwFrame *root) {
    RwUInt8 flags = root->object.privateFlags;

    if (flags & rwFRAMEPRIVATESUBTREESYNCLTM) {
        root->ltm = root->modelling;
    }
    FrameSyncHierarchyLTMRecurse(root->child, flags);
    root->object.privateFlags =
        flags & ~(rwFRAMEPRIVATEHIERARCHYSYNCLTM | rwFRAMEPRIVATESUBTREESYNCLTM);
}
