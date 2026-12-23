/* RenderWare objects attached to frames: attaching an object to a frame and detaching it. */
#include "rw/rwcore.h"

/* Attaches an object to a frame (or to none): it leaves its old frame's object list and joins the
 * new frame's, whose hierarchy is marked for synchronizing */
void _rwObjectHasFrameSetFrame(void *object, RwFrame *frame) {
    RwObjectHasFrame *objectHasFrame = (RwObjectHasFrame *)object;

    if (objectHasFrame->object.parent != NULL) {
        rwLinkListRemoveLLLink(&objectHasFrame->lFrame);
    }
    objectHasFrame->object.parent = frame;
    if (frame != NULL) {
        rwLinkListAddLLLink(&frame->objectList, &objectHasFrame->lFrame);
        RwFrameUpdateObjects(frame);
    }
}

/* Detaches an object from its frame's object list */
void _rwObjectHasFrameReleaseFrame(void *object) {
    RwObjectHasFrame *objectHasFrame = (RwObjectHasFrame *)object;

    if (objectHasFrame->object.parent != NULL) {
        rwLinkListRemoveLLLink(&objectHasFrame->lFrame);
    }
}
