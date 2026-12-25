/* RenderWare objects attached to frames: attaching an object to a frame and detaching it. */
#include "rw/rwcore.h"

/* Attaches an object to a frame (or to none): it leaves its old frame's object list and joins the
 * new frame's, whose hierarchy is marked for synchronizing */
void _rwObjectHasFrameSetFrame(void *object, RwFrame *frame) {
    RwObjectHasFrame *ohf = (RwObjectHasFrame *)object;

    if (ohf->object.parent != NULL) {
        rwLinkListRemoveLLLink(&ohf->lFrame);
    }
    ohf->object.parent = frame;
    if (frame != NULL) {
        rwLinkListAddLLLink(&frame->objectList, &ohf->lFrame);
        RwFrameUpdateObjects(frame);
    }
}

/* Detaches an object from its frame's object list */
void _rwObjectHasFrameReleaseFrame(void *object) {
    RwObjectHasFrame *ohf = (RwObjectHasFrame *)object;

    if (ohf->object.parent != NULL) {
        rwLinkListRemoveLLLink(&ohf->lFrame);
    }
}
