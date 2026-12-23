/* RenderWare UV animation plugin (plugin ID 0x135): setting keyframes from matrices, and the
 * keyframe stream callbacks both schemes share. */
#include "rw/rpuvanim.h"

/* Sets a keyframe to a transform matrix in the animation's scheme. The original returns FALSE on
 * every path, whether or not the matrix conversion succeeds. */
RwBool RpUVAnimKeyFrameInit(const RtAnimAnimation *animation, RpUVAnimKeyFrame *keyFrame,
                            RpUVAnimKeyFrame *prevFrame, RwReal time, const RwMatrix *matrix) {
    keyFrame->prevFrame = prevFrame;
    keyFrame->time = time;
    if (animation->interpInfo->typeID == lbl_8056D77C.typeID &&
        RpUVAnimLinearKeyFrameDataInitFromMatrix(&keyFrame->data.linear, matrix) != NULL) {
        return FALSE;
    }
    if (animation->interpInfo->typeID == lbl_8056D7AC.typeID &&
        RpUVAnimParamKeyFrameDataInitFromMatrix(&keyFrame->data.param, matrix) != NULL) {
        return FALSE;
    }
    return FALSE;
}

/* Reads an animation's keyframes: the custom data, then each keyframe's time and data and the index
 * of the keyframe it follows */
RtAnimAnimation *RpUVAnimKeyFrameStreamRead(RwStream *stream, RtAnimAnimation *animation) {
    RwInt32 flags;
    RwInt32 prevIndex;
    RpUVAnimCustomData *customData;
    RpUVAnimKeyFrame *frame;
    RwInt32 i;
    RpUVAnimKeyFrame *frames;

    if (RwStreamReadInt32(stream, &flags, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    customData = _rpUVAnimCustomDataStreamRead(stream);
    if (customData == NULL) {
        return NULL;
    }
    animation->customData = customData;

    frames = animation->pFrames;
    frame = frames;
    for (i = 0; i < animation->numFrames; i++) {
        /* the time and the six reals of the data */
        if (RwStreamReadReal(stream, &frame->time, sizeof(RwReal) * 7) == NULL) {
            return NULL;
        }
        if (RwStreamReadInt32(stream, &prevIndex, sizeof(RwInt32)) == NULL) {
            return NULL;
        }
        frame->prevFrame = &frames[prevIndex];
        frame++;
    }
    return animation;
}

/* Writes an animation's keyframes */
RwBool RpUVAnimKeyFrameStreamWrite(const RtAnimAnimation *animation, RwStream *stream) {
    RwInt32 flags = 0;
    RwInt32 prevIndex;
    RwInt32 numFrames;
    RpUVAnimKeyFrame *frame;
    RwInt32 i;
    RpUVAnimKeyFrame *frames;

    if (RwStreamWriteInt32(stream, &flags, sizeof(RwInt32)) == NULL) {
        return FALSE;
    }
    if (_rpUVAnimCustomDataStreamWrite(animation->customData, stream) == NULL) {
        return FALSE;
    }

    frames = animation->pFrames;
    numFrames = animation->numFrames;
    frame = frames;
    for (i = 0; i < numFrames; i++) {
        if (RwStreamWriteReal(stream, &frame->time, sizeof(RwReal) * 7) == NULL) {
            return FALSE;
        }
        prevIndex = frame->prevFrame - frames;
        if (RwStreamWriteInt32(stream, &prevIndex, sizeof(RwInt32)) == NULL) {
            return FALSE;
        }
        frame++;
    }
    return TRUE;
}

/* The stream size of an animation's keyframes */
RwInt32 RpUVAnimKeyFrameStreamGetSize(const RtAnimAnimation *animation) {
    RwInt32 size;

    size = _rpUVAnimCustomDataStreamGetSize(animation->customData) + sizeof(RwInt32);
    size += animation->numFrames * sizeof(RpUVAnimKeyFrame);
    return size;
}
