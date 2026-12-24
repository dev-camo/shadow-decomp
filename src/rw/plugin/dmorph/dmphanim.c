/* RenderWare delta morph animations (plugin ID 0x122): destroying an animation and reading one
 * from its stream chunk (0x1E). */
#include "rw/rpdmorph.h"
#include <string.h>

#define rwMEMHINT_DMORPHANIMATION (rwMEMHINTDUR_EVENT | rwID_DMORPHANIMATION)

/* Allocates an animation with numDMorphTargets empty frame lists after it */
static inline RpDMorphAnimation *RpDMorphAnimationCreate(RwInt32 numDMorphTargets) {
    RpDMorphAnimation *animation;
    RwInt32 size = numDMorphTargets * sizeof(RpDMorphFrameList) + sizeof(RpDMorphAnimation);
    RwUInt32 i;
    RpDMorphFrameList *frameList;

    animation = RwMalloc(size, rwMEMHINT_DMORPHANIMATION);
    if (animation == NULL) {
        RWERRORPLUGIN(rpID_DMORPHPLUGIN, (E_RW_NOMEM, size));
        return NULL;
    }
    animation->numDMorphTargets = numDMorphTargets;
    animation->frameLists = (RpDMorphFrameList *)(animation + 1);
    frameList = animation->frameLists;
    for (i = 0; i < numDMorphTargets; frameList++, i++) {
        frameList->numFrames = 0;
        frameList->frames = NULL;
    }
    return animation;
}

/* Allocates numFrames unlinked frames for the frame list of target index */
static inline RpDMorphAnimation *RpDMorphAnimationCreateFrames(RpDMorphAnimation *animation,
                                                               RwUInt32 index, RwUInt32 numFrames) {
    RpDMorphFrameList *frameList = &animation->frameLists[index];
    RwInt32 size = numFrames * sizeof(RpDMorphFrame);
    RwUInt32 i;

    frameList->frames = RwMalloc(size, rwMEMHINT_DMORPH);
    if (frameList->frames == NULL) {
        RWERRORPLUGIN(rpID_DMORPHPLUGIN, (E_RW_NOMEM, size));
        return NULL;
    }
    memset(frameList->frames, 0, size);
    for (i = 0; i < numFrames; i++) {
        frameList->frames[i].nextFrame = rpDMORPHNOFRAME;
    }
    frameList->numFrames = numFrames;
    return animation;
}

/* Destroys an animation */
RpDMorphAnimation *RpDMorphAnimationDestroy(RpDMorphAnimation *animation) {
    RwUInt32 i;
    RpDMorphFrameList *frameList = animation->frameLists;

    for (i = 0; i < animation->numDMorphTargets; frameList++, i++) {
        if (frameList->frames != NULL) {
            RwFree(frameList->frames);
        }
    }
    RwFree(animation);
    return NULL;
}

/* Reads an animation */
RpDMorphAnimation *RpDMorphAnimationStreamRead(RwStream *stream) {
    RwUInt32 length;
    RwUInt32 version;
    RwUInt32 formatVersion;
    RwInt32 field_0x4;
    RwUInt32 numDMorphTargets;
    RwInt32 field_0xC;
    RwUInt32 numFrames;
    RpDMorphAnimation *animation;
    RwUInt32 i;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, &length, &version)) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, (RwInt32 *)&formatVersion, sizeof(formatVersion)) == NULL ||
        RwStreamReadInt32(stream, &field_0x4, sizeof(field_0x4)) == NULL ||
        RwStreamReadInt32(stream, (RwInt32 *)&numDMorphTargets, sizeof(numDMorphTargets)) == NULL ||
        RwStreamReadInt32(stream, &field_0xC, sizeof(field_0xC)) == NULL) {
        return NULL;
    }
    if (formatVersion > 0x100) {
        RWERRORPLUGIN(rpID_DMORPHPLUGIN, (E_RW_BADVERSION));
        return NULL;
    }
    animation = RpDMorphAnimationCreate(numDMorphTargets);
    if (animation == NULL) {
        return NULL;
    }
    /* (sic) none of the failure returns below frees the partly built animation, as in the
     * original */
    for (i = 0; i < numDMorphTargets; i++) {
        RpDMorphFrame *frame;
        RwUInt32 j;

        if (RwStreamReadInt32(stream, (RwInt32 *)&numFrames, sizeof(numFrames)) == NULL) {
            return NULL;
        }
        if (numFrames == 0) {
            continue;
        }
        if (RpDMorphAnimationCreateFrames(animation, i, numFrames) == NULL) {
            return NULL;
        }
        frame = animation->frameLists[i].frames;
        for (j = 0; j < numFrames; frame++, j++) {
            if (RwStreamReadReal(stream, &frame->startValue, 4 * sizeof(RwReal)) == NULL ||
                RwStreamReadInt32(stream, (RwInt32 *)&frame->nextFrame, sizeof(frame->nextFrame)) ==
                    NULL) {
                return NULL;
            }
        }
    }
    return animation;
}
