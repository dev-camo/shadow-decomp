/* RenderWare UV animation plugin (plugin ID 0x135): the engine plugin (the custom data free list,
 * the dictionary schema and the keyframe schemes), the material plugin data and its stream, the
 * animations' custom data, and playing the animations on materials. */
#include "rw/rpmatfx.h"
#include "rw/rpuvanim.h"
#include <string.h>
#include "layout_check.h"

RwModuleInfo lbl_805EDD88 = {0, 0};
RwInt32 lbl_805EDD90 = 128; /* custom data free list entries per block */
RwInt32 lbl_805EDD94 = 1;   /* custom data free list blocks to preallocate */

RwFreeList *lbl_805F1498 = NULL; /* the custom data free list */
RwInt32 lbl_805F149C = 0;        /* material plugin offset */

const RwV3d lbl_8051BD40 = {-0.5f, -0.5f, 0.0f};
const RwV3d lbl_8051BD4C = {0.5f, 0.5f, 0.0f};

RtDictSchema lbl_8056D748 = {
    "UVAnim",
    0x2B,    /* dictionary chunk */
    0x1B,    /* animation chunk */
    0x36000, /* compatibility version */
    NULL,
    NULL,
    (RtDictEntryAddRefCallBack)RpUVAnimAddRef,
    (RtDictEntryDestroyCallBack)RpUVAnimDestroy,
    (RtDictEntryGetNameCallBack)RpUVAnimGetName,
    (RtDictEntryStreamGetSizeCallBack)RtAnimAnimationStreamGetSize,
    (RtDictEntryStreamReadCallBack)RtAnimAnimationStreamRead,
    NULL,
    (RtDictEntryStreamWriteCallBack)RtAnimAnimationStreamWrite,
};

RtAnimInterpolatorInfo lbl_8056D77C = {
    rpUVANIMLINEARKEYFRAMES,     sizeof(RpUVAnimInterpFrame),    sizeof(RpUVAnimKeyFrame),
    RpUVAnimLinearKeyFrameApply, RpUVAnimLinearKeyFrameBlend,    RpUVAnimLinearKeyFrameInterpolate,
    RpUVAnimLinearKeyFrameAdd,   RpUVAnimLinearKeyFrameMulRecip, RpUVAnimKeyFrameStreamRead,
    RpUVAnimKeyFrameStreamWrite, RpUVAnimKeyFrameStreamGetSize,  sizeof(RpUVAnimCustomData),
};

RtAnimInterpolatorInfo lbl_8056D7AC = {
    rpUVANIMPARAMKEYFRAMES,      sizeof(RpUVAnimInterpFrame),   sizeof(RpUVAnimKeyFrame),
    RpUVAnimParamKeyFrameApply,  RpUVAnimParamKeyFrameBlend,    RpUVAnimParamKeyFrameInterpolate,
    RpUVAnimParamKeyFrameAdd,    RpUVAnimParamKeyFrameMulRecip, RpUVAnimKeyFrameStreamRead,
    RpUVAnimKeyFrameStreamWrite, RpUVAnimKeyFrameStreamGetSize, sizeof(RpUVAnimCustomData),
};

/* the material plugin callbacks, defined after the attachment */
static void *UVAnimConstructor(void *object, RwInt32 offset, RwInt32 size);
static void *UVAnimDestructor(void *object, RwInt32 offset, RwInt32 size);
static void *UVAnimCopy(void *dst, const void *src, RwInt32 offset, RwInt32 size);
static RwStream *UVAnimWrite(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                             RwInt32 size);
static RwStream *UVAnimRead(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                            RwInt32 size);
static RwInt32 UVAnimSize(const void *object, RwInt32 offset, RwInt32 size);

/* engine plugin constructor */
static void *UVAnimOpen(void *instance, RwInt32 offset, RwInt32 size) {
    lbl_805F1498 = RwFreeListCreateAndPreallocateSpace(sizeof(RpUVAnimCustomData), lbl_805EDD90, 4,
                                                       lbl_805EDD94, lbl_805F1498,
                                                       rwMEMHINTDUR_GLOBAL | rpID_UVANIMPLUGIN);
    if (lbl_805F1498 == NULL) {
        instance = NULL;
    }
    RtDictSchemaInit(&lbl_8056D748);
    RtAnimRegisterInterpolationScheme(&lbl_8056D77C);
    RtAnimRegisterInterpolationScheme(&lbl_8056D7AC);
    lbl_805EDD88.numInstances++;
    return instance;
}

/* engine plugin destructor */
static void *UVAnimClose(void *instance, RwInt32 offset, RwInt32 size) {
    lbl_805EDD88.numInstances--;
    RtDictSchemaDestruct(&lbl_8056D748);
    if (lbl_805F1498 != NULL) {
        RwFreeListDestroy(lbl_805F1498);
        lbl_805F1498 = NULL;
    }
    return instance;
}

RwBool RpUVAnimPluginAttach(void) {
    RwInt32 streamOffset;

    if (RwEngineRegisterPlugin(0, rpID_UVANIMPLUGIN, UVAnimOpen, UVAnimClose) < 0) {
        return FALSE;
    }
    lbl_805F149C = RpMaterialRegisterPlugin(sizeof(RpUVAnimMaterialExtension), rpID_UVANIMPLUGIN,
                                            UVAnimConstructor, UVAnimDestructor, UVAnimCopy);
    streamOffset =
        RpMaterialRegisterPluginStream(rpID_UVANIMPLUGIN, UVAnimRead, UVAnimWrite, UVAnimSize);
    return streamOffset >= 0 && lbl_805F149C >= 0;
}

/* material plugin constructor */
static void *UVAnimConstructor(void *object, RwInt32 offset, RwInt32 size) {
    memset(RPUVANIMMATERIALGETEXT(object), 0, sizeof(RpUVAnimMaterialExtension));
    return object;
}

/* material plugin destructor */
static void *UVAnimDestructor(void *object, RwInt32 offset, RwInt32 size) {
    RpUVAnimMaterialExtension *extension = RPUVANIMMATERIALGETEXT(object);
    RwUInt32 i;
    RtAnimInterpolator *interp;

    for (i = 0; i < rpUVANIMNUMCHANNELS; i++) {
        if (extension->uv[i] != NULL) {
            RwMatrixDestroy(extension->uv[i]);
        }
        extension->uv[i] = NULL;
    }
    for (i = 0; i < rpUVANIMMAXSLOTS; i++) {
        interp = extension->interp[i];
        if (interp != NULL) {
            RpUVAnimDestroy(interp->pCurrentAnim);
            RtAnimInterpolatorDestroy(interp);
        }
    }
    return object;
}

/* material plugin copy: allocates an interpolator for each slot that has one, copies the source's
 * interpolated frame data into it and adds a reference to the source animation. The animation
 * association, time and callbacks are not copied: the new interpolators have no current
 * animation, so unless one is set later, the destructor and this function's failure path pass
 * that NULL to RpUVAnimDestroy. */
static void *UVAnimCopy(void *dst, const void *src, RwInt32 offset, RwInt32 size) {
    RpUVAnimMaterialExtension *srcExtension = RPUVANIMMATERIALGETEXT(src);
    RpUVAnimMaterialExtension *dstExtension = RPUVANIMMATERIALGETEXT(dst);
    RwUInt32 i;
    RwBool copied = TRUE;
    RtAnimInterpolator *srcInterp;
    RtAnimAnimation *animation;
    RwUInt32 j;

    for (i = 0; i < rpUVANIMMAXSLOTS; i++) {
        srcInterp = srcExtension->interp[i];
        if (srcInterp != NULL) {
            animation = srcInterp->pCurrentAnim;
            dstExtension->interp[i] = RtAnimInterpolatorCreate(
                RtAnimAnimationGetNumNodes(animation), animation->interpInfo->interpKeyFrameSize);
            if (dstExtension->interp[i] != NULL) {
                RtAnimInterpolatorCopy(dstExtension->interp[i], srcInterp);
                RpUVAnimAddRef(animation);
            } else {
                copied = FALSE;
                break;
            }
        } else {
            dstExtension->interp[i] = NULL;
        }
    }

    if (!copied) {
        for (j = 0; j < i; j++) {
            if (dstExtension->interp[j] != NULL) {
                RpUVAnimDestroy(dstExtension->interp[j]->pCurrentAnim);
                RtAnimInterpolatorDestroy(dstExtension->interp[j]);
            }
        }
        return NULL;
    }
    return dst;
}

/* Creates the UV channel matrices that some animation node drives and destroys the others */
RpUVAnimMaterialExtension *fn_80453D08(RpUVAnimMaterialExtension *extension) {
    RpUVAnimCustomData *customData;
    RwUInt32 channel;
    RwUInt32 slot;
    RwUInt32 node;
    RwBool used;
    RtAnimInterpolator *interp;

    for (channel = 0; channel < rpUVANIMNUMCHANNELS; channel++) {
        /* look through every node of every animation for one that drives the channel */
        slot = 0;
        node = 0;
        used = FALSE;
        while (slot < rpUVANIMMAXSLOTS) {
            interp = extension->interp[slot];
            if (interp != NULL) {
                customData = interp->pCurrentAnim->customData;
                if (channel == customData->nodeToUVChannelMap[node]) {
                    used = TRUE;
                    break;
                }
                node++;
                if (node >= interp->numNodes) {
                    node = 0;
                    slot++;
                }
            } else {
                slot++;
            }
        }

        if (used && extension->uv[channel] == NULL) {
            extension->uv[channel] = RwMatrixCreate();
            if (extension->uv[channel] == NULL) {
                return NULL;
            }
        } else if (!used && extension->uv[channel] != NULL) {
            RwMatrixDestroy(extension->uv[channel]);
            extension->uv[channel] = NULL;
        }
    }
    return extension;
}

/* material stream write: a struct chunk with a mask of the playing slots, then each slot's
 * animation name */
static RwStream *UVAnimWrite(RwStream *stream, RwInt32 length, const void *object, RwInt32 offset,
                             RwInt32 size) {
    RpUVAnimMaterialExtension *extension = RPUVANIMMATERIALGETEXT(object);
    RwInt32 slots = 0;
    RwInt32 chunkSize = sizeof(RwInt32);
    RwChar *name;
    RwUInt32 i;

    for (i = 0; i < rpUVANIMMAXSLOTS; i++) {
        if (extension->interp[i] != NULL) {
            slots |= 1 << i;
            chunkSize += rpUVANIMNAMELENGTH;
        }
    }
    if (_rwStreamWriteVersionedChunkHeader(stream, rwID_STRUCT, chunkSize, RW_STREAM_VERSION,
                                           RW_STREAM_BUILD) == NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(stream, &slots, sizeof(RwInt32)) == NULL) {
        return NULL;
    }
    for (i = 0; i < rpUVANIMMAXSLOTS; i++) {
        if (extension->interp[i] != NULL) {
            name = RpUVAnimGetName(extension->interp[i]->pCurrentAnim);
            RwStreamWrite(stream, name, rpUVANIMNAMELENGTH);
        }
    }
    return stream;
}

/* Creates a one-node linear animation that holds the identity for two keyframes, standing in for
 * an animation missing from the dictionary. Matching workaround: an inferred function. The code of
 * UVAnimRead contains it twice, and so does UVAnimReadNamed in the PS2 release (SLUS-21261), where
 * each copy has a matrix and a map of its own. Written out in UVAnimReadNamed, it makes that
 * function too long to be expanded in UVAnimRead; with both written out there, 135 of the 185 words
 * of UVAnimRead differ. Revisit if a build turns up that has it as code of its own. */
static RtAnimAnimation *UVAnimCreateIdentity(const RwChar *name) {
    RwUInt32 nodeToUVChannelMap[1] = {0};
    RtAnimAnimation *animation;
    RpUVAnimKeyFrame *frames;
    RpUVAnimKeyFrame *second;
    RwMatrix identity;

    animation = RpUVAnimCreate(name, 1, 2, 1.0f, nodeToUVChannelMap, rpUVANIMLINEAR);
    if (animation == NULL) {
        return NULL;
    }
    frames = animation->pFrames;
    second = (RpUVAnimKeyFrame *)((RwUInt8 *)frames + animation->interpInfo->animKeyFrameSize);
    RwMatrixSetIdentity(&identity);
    RpUVAnimKeyFrameInit(animation, frames, NULL, 0.0f, &identity);
    RpUVAnimKeyFrameInit(animation, second, frames, 1.0f, &identity);
    return animation;
}

/* Reads an animation's name and finds the animation in the current dictionary, or stands in an
 * identity animation for it (name inferred; a function of its own in the PS2 release, 0x1E3CA0) */
static RwStream *UVAnimReadNamed(RwStream *stream, RtAnimAnimation **animation) {
    RwChar name[rpUVANIMNAMELENGTH];
    RtDict *dict;

    if (RwStreamRead(stream, name, rpUVANIMNAMELENGTH) == 0) {
        return NULL;
    }
    dict = RtDictSchemaGetCurrentDict(&lbl_8056D748);
    if (dict != NULL) {
        *animation = RtDictFindNamedEntry(dict, name);
        if (*animation != NULL) {
            RpUVAnimAddRef(*animation);
        } else {
            *animation = UVAnimCreateIdentity(name);
        }
    } else {
        *animation = UVAnimCreateIdentity(name);
    }
    return *animation == NULL ? NULL : stream;
}

/* material stream read: plays each named animation in its slot */
static RwStream *UVAnimRead(RwStream *stream, RwInt32 length, void *object, RwInt32 offset,
                            RwInt32 size) {
    RpUVAnimMaterialExtension *extension = RPUVANIMMATERIALGETEXT(object);
    RwInt32 slots;
    RtAnimAnimation *animation;
    RtAnimInterpolator *interp;
    RwUInt32 i;

    if (!RwStreamFindChunk(stream, rwID_STRUCT, NULL, NULL) ||
        RwStreamReadInt32(stream, &slots, sizeof(RwInt32)) == NULL) {
        return NULL;
    }

    for (i = 0; i < rpUVANIMMAXSLOTS; i++) {
        if (slots & (1 << i)) {
            if (UVAnimReadNamed(stream, &animation) == NULL) {
                return NULL;
            }
            if (animation != NULL) {
                interp = RtAnimInterpolatorCreate(RtAnimAnimationGetNumNodes(animation),
                                                  animation->interpInfo->interpKeyFrameSize);
                extension->interp[i] = interp;
                if (interp == NULL ||
                    !RtAnimInterpolatorSetCurrentAnim(extension->interp[i], animation)) {
                    RpUVAnimDestroy(animation);
                    return NULL;
                }
            }
        }
    }

    if (fn_80453D08(extension) != NULL) {
        return stream;
    }
    return NULL;
}

/* material stream size: nothing without animations */
static RwInt32 UVAnimSize(const void *object, RwInt32 offset, RwInt32 size) {
    RpUVAnimMaterialExtension *extension;
    RwInt32 chunkSize;
    RwUInt32 i;

    if (RpMaterialUVAnimExists(object)) {
        extension = RPUVANIMMATERIALGETEXT(object);
        chunkSize = rwCHUNKHEADERSIZE + sizeof(RwInt32);
        for (i = 0; i < rpUVANIMMAXSLOTS; i++) {
            if (extension->interp[i] != NULL) {
                chunkSize += rpUVANIMNAMELENGTH;
            }
        }
        return chunkSize;
    }
    return 0;
}

/* Reads an animation's custom data: its name and node to UV channel map */
RpUVAnimCustomData *_rpUVAnimCustomDataStreamRead(RwStream *stream) {
    RpUVAnimCustomData *customData =
        RwFreeListAlloc(lbl_805F1498, rwMEMHINTDUR_EVENT | rpID_UVANIMPLUGIN);

    if (customData == NULL) {
        return NULL;
    }
    if (RwStreamRead(stream, customData->name, rpUVANIMNAMELENGTH) == 0) {
        return NULL;
    }
    if (RwStreamReadInt32(stream, (RwInt32 *)customData->nodeToUVChannelMap,
                          sizeof(customData->nodeToUVChannelMap)) == NULL) {
        return NULL;
    }
    customData->refCount = 1;
    return customData;
}

/* Writes an animation's custom data */
RpUVAnimCustomData *_rpUVAnimCustomDataStreamWrite(RpUVAnimCustomData *customData,
                                                   RwStream *stream) {
    if (RwStreamWrite(stream, customData->name, rpUVANIMNAMELENGTH) == NULL) {
        return NULL;
    }
    if (RwStreamWriteInt32(stream, (RwInt32 *)customData->nodeToUVChannelMap,
                           sizeof(customData->nodeToUVChannelMap)) != NULL) {
        return customData;
    }
    return NULL;
}

/* The stream size of an animation's custom data */
RwInt32 _rpUVAnimCustomDataStreamGetSize(RpUVAnimCustomData *customData) {
    return sizeof(customData->name) + sizeof(customData->nodeToUVChannelMap);
}

/* Creates an animation of the given keyframe type with its custom data */
RtAnimAnimation *RpUVAnimCreate(const RwChar *name, RwUInt32 numNodes, RwUInt32 numFrames,
                                RwReal duration, RwUInt32 *nodeToUVChannelMap,
                                RwInt32 keyFrameType) {
    RtAnimAnimation *animation = NULL;
    RpUVAnimCustomData *customData;

    switch (keyFrameType) {
    case rpUVANIMLINEAR:
        animation = RtAnimAnimationCreate(lbl_8056D77C.typeID, numFrames, 0, duration);
        break;
    case rpUVANIMPARAM:
        animation = RtAnimAnimationCreate(lbl_8056D7AC.typeID, numFrames, 0, duration);
        break;
    }
    if (animation != NULL) {
        customData = RwFreeListAlloc(lbl_805F1498, rwMEMHINTDUR_EVENT | rpID_UVANIMPLUGIN);
        if (customData == NULL) {
            return NULL;
        }
        strncpy(customData->name, name, rpUVANIMNAMELENGTH);
        customData->name[rpUVANIMNAMELENGTH - 1] = '\0';
        memcpy(customData->nodeToUVChannelMap, nodeToUVChannelMap, numNodes * sizeof(RwUInt32));
        customData->refCount = 1;
        animation->customData = customData;
        return animation;
    }
    return NULL;
}

/* Releases an animation; the last reference frees its custom data and destroys it */
RwBool RpUVAnimDestroy(RtAnimAnimation *animation) {
    RpUVAnimCustomData *customData = animation->customData;
    RwBool lastReference;

    customData->refCount--;
    if (customData->refCount != 0) {
        lastReference = FALSE;
    } else {
        RwFreeListFree(lbl_805F1498, animation->customData);
        lastReference = TRUE;
    }
    if (lastReference) {
        RtAnimAnimationDestroy(animation);
    }
    return TRUE;
}

RtAnimAnimation *RpUVAnimAddRef(RtAnimAnimation *animation) {
    RpUVAnimCustomData *customData = animation->customData;

    customData->refCount++;
    return animation;
}

/* Sets the material's UV channel matrices to the product of the transforms the playing animations'
 * nodes drive them with, and hands them to the material's UV transform effect */
RpMaterial *RpMaterialUVAnimApplyUpdate(RpMaterial *material) {
    RpUVAnimMaterialExtension *extension = RPUVANIMMATERIALGETEXT(material);
    RwMatrix transform;
    RwInt32 slot;
    RtAnimInterpolator *interp;
    RpUVAnimCustomData *customData;
    RwInt32 frameSize;
    RtAnimKeyFrameApplyCallBack apply;
    RwUInt32 *channel;
    RwInt32 node;
    RwUInt8 *frame;
    RwInt32 i;

    for (i = 0; i < rpUVANIMNUMCHANNELS; i++) {
        RwMatrix *uv = extension->uv[i];
        if (uv != NULL) {
            RwMatrixSetIdentity(uv);
        }
    }

    for (slot = 0; slot < rpUVANIMMAXSLOTS; slot++) {
        interp = extension->interp[slot];
        if (interp == NULL) {
            continue;
        }
        frame = RTANIMINTERPOLATORFRAMES(interp);
        frameSize = interp->currentInterpKeyFrameSize;
        customData = interp->pCurrentAnim->customData;
        apply = interp->keyFrameApplyCB;
        channel = customData->nodeToUVChannelMap;
        for (node = 0; node < interp->numNodes; node++) {
            RwMatrix *uv;
            /* as in the original, a node without a channel matrix keeps the frame pointer, so the
             * nodes after it read the wrong frames */
            if (channel[node] >= rpUVANIMNUMCHANNELS) {
                continue;
            }
            uv = extension->uv[channel[node]];
            if (uv == NULL) {
                continue;
            }
            if (RpUVAnimLinearKeyFrameApply == apply) {
                UVAnimLinearKeyFrameApply(&transform, (RpUVAnimInterpFrame *)frame);
            } else if (RpUVAnimParamKeyFrameApply == apply) {
                UVANIMPARAMKEYFRAMEAPPLY(&transform, (RpUVAnimInterpFrame *)frame);
            } else {
                apply(&transform, frame);
            }
            RwMatrixTransform(uv, &transform, rwCOMBINEPRECONCAT);
            frame += frameSize;
        }
    }

    RpMatFXMaterialSetUVTransformMatrices(material, extension->uv[0], extension->uv[1]);
    return material;
}

RwChar *RpUVAnimGetName(RtAnimAnimation *animation) {
    RpUVAnimCustomData *customData = animation->customData;

    return customData->name;
}

/* Sets the current time of the animations playing on a material */
RpMaterial *fn_804548EC(RpMaterial *material, RwReal time) {
    RpUVAnimMaterialExtension *extension = RPUVANIMMATERIALGETEXT(material);
    RwUInt32 i;

    for (i = 0; i < rpUVANIMMAXSLOTS; i++) {
        if (extension->interp[i] != NULL) {
            RtAnimInterpolatorSetCurrentTime(extension->interp[i], time);
        }
    }
    return material;
}

/* Advances the animations playing on a material */
RpMaterial *RpMaterialUVAnimAddAnimTime(RpMaterial *material, RwReal deltaTime) {
    RpUVAnimMaterialExtension *extension = RPUVANIMMATERIALGETEXT(material);
    RwUInt32 i;

    for (i = 0; i < rpUVANIMMAXSLOTS; i++) {
        if (extension->interp[i] != NULL) {
            RtAnimInterpolatorAddAnimTime(extension->interp[i], deltaTime);
        }
    }
    return material;
}

RwBool RpMaterialUVAnimExists(const RpMaterial *material) {
    RpUVAnimMaterialExtension *extension = RPUVANIMMATERIALGETEXT(material);
    RwUInt32 i;

    for (i = 0; i < rpUVANIMMAXSLOTS; i++) {
        if (extension->interp[i] != NULL) {
            return TRUE;
        }
    }
    return FALSE;
}
