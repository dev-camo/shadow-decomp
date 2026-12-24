/* RenderWare delta morph plugin (plugin ID 0x122), atomic part: the delta morph weights of an
 * atomic, the render callback that applies them to the geometry, and the delta morph animation
 * player. */
#include "rw/rpdmorph.h"
#include <string.h>

RwInt32 rpDMorphAtomicDataOffset;

/* The render callback of a delta morphed atomic: applies the change of each target's weight since
 * the last render to the geometry's vertex streams, then calls the atomic's own render callback.
 * A target's runs list its vertices: a run with the top bit set covers that many (low 7 bits)
 * morphed vertices, which have target data, otherwise it skips that many. */
static RpAtomic *DMorphAtomicLinearBuild(RpAtomic *atomic) {
    RpDMorphAtomic *dmorphAtomic;
    RpDMorphGeometry *dmorphGeometry;
    RpGeometry *geometry;
    RpDMorphTarget *target;
    RwV3d *verts;
    RwV3d *normals;
    RwRGBA *preLitLum;
    RwTexCoords *texCoords;
    RwV3d *targetPositions;
    RwV3d *targetNormals;
    RwRGBA *targetPreLitLum;
    RwTexCoords *targetTexCoords;
    RwUInt32 i;

    dmorphAtomic = DMORPHATOMIC(atomic);
    dmorphGeometry = DMORPHGEOMETRY(atomic->geometry);
    if (dmorphGeometry != NULL && dmorphAtomic->values != NULL) {
        geometry = atomic->geometry;
        verts = geometry->morphTarget->verts;
        normals = geometry->morphTarget->normals;
        preLitLum = geometry->preLitLum;
        texCoords = geometry->texCoords[0];

        for (i = 0; i < dmorphGeometry->numDMorphTargets; i++) {
            if (dmorphAtomic->values[i] != dmorphGeometry->values[i]) {
                RwReal delta = dmorphAtomic->values[i] - dmorphGeometry->values[i];
                RwUInt32 run;
                RwUInt32 vertex; /* in the geometry */
                RwUInt32 index;  /* in the target's data */

                target = &dmorphGeometry->dmorphTargets[i];
                targetPositions = target->positions;
                targetNormals = target->normals;
                targetPreLitLum = target->preLitLum;
                targetTexCoords = target->texCoords;

                RpGeometryLock(geometry, target->field_0xC);

                if (target->flags & rpDMORPHTARGETPOSITIONS) {
                    for (run = 0, vertex = 0, index = 0; run < target->rle.numCodeElements; run++) {
                        if (target->rle.code[run] & 0x80) {
                            RwUInt8 j;

                            for (j = 0; j < (target->rle.code[run] & 0x7F);
                                 vertex++, j++, index++) {
                                RwV3dIncrementScaled(&verts[vertex], &targetPositions[index],
                                                     delta);
                            }
                        } else {
                            vertex += target->rle.code[run] & 0x7F;
                        }
                    }
                }
                if (target->flags & rpDMORPHTARGETNORMALS) {
                    for (run = 0, vertex = 0, index = 0; run < target->rle.numCodeElements; run++) {
                        if (target->rle.code[run] & 0x80) {
                            RwUInt8 j;

                            for (j = 0; j < (target->rle.code[run] & 0x7F);
                                 vertex++, j++, index++) {
                                RwV3dIncrementScaled(&normals[vertex], &targetNormals[index],
                                                     delta);
                            }
                        } else {
                            vertex += target->rle.code[run] & 0x7F;
                        }
                    }
                }
                if (target->flags & rpDMORPHTARGETPRELIT) {
                    /* colours take out the old weight's share and put in the new one */
                    for (run = 0, vertex = 0, index = 0; run < target->rle.numCodeElements; run++) {
                        if (target->rle.code[run] & 0x80) {
                            RwUInt8 j;

                            for (j = 0; j < (target->rle.code[run] & 0x7F);
                                 vertex++, j++, index++) {
                                RwReal oldValue = dmorphGeometry->values[i];
                                RwReal newValue = dmorphAtomic->values[i];

                                preLitLum[vertex].alpha -=
                                    (RwUInt8)(RwInt32)(oldValue * targetPreLitLum[index].alpha);
                                preLitLum[vertex].blue -=
                                    (RwUInt8)(RwInt32)(oldValue * targetPreLitLum[index].blue);
                                preLitLum[vertex].green -=
                                    (RwUInt8)(RwInt32)(oldValue * targetPreLitLum[index].green);
                                preLitLum[vertex].red -=
                                    (RwUInt8)(RwInt32)(oldValue * targetPreLitLum[index].red);
                                preLitLum[vertex].alpha +=
                                    (RwUInt8)(RwInt32)(newValue * targetPreLitLum[index].alpha);
                                preLitLum[vertex].blue +=
                                    (RwUInt8)(RwInt32)(newValue * targetPreLitLum[index].blue);
                                preLitLum[vertex].green +=
                                    (RwUInt8)(RwInt32)(newValue * targetPreLitLum[index].green);
                                preLitLum[vertex].red +=
                                    (RwUInt8)(RwInt32)(newValue * targetPreLitLum[index].red);
                            }
                        } else {
                            vertex += target->rle.code[run] & 0x7F;
                        }
                    }
                }
                if (target->flags & rpDMORPHTARGETTEXCOORDS) {
                    for (run = 0, vertex = 0, index = 0; run < target->rle.numCodeElements; run++) {
                        if (target->rle.code[run] & 0x80) {
                            RwUInt8 j;

                            for (j = 0; j < (target->rle.code[run] & 0x7F);
                                 vertex++, j++, index++) {
                                texCoords[vertex].u += delta * targetTexCoords[index].u;
                                texCoords[vertex].v += delta * targetTexCoords[index].v;
                            }
                        } else {
                            vertex += target->rle.code[run] & 0x7F;
                        }
                    }
                }

                RpGeometryUnlock(geometry);
            }
            dmorphGeometry->values[i] = dmorphAtomic->values[i];
        }
    }
    dmorphAtomic->renderCallBack(atomic);
    return atomic;
}

/* atomic plugin constructor */
static void *DMorphAtomicCtor(void *object, RwInt32 offset, RwInt32 size) {
    RpDMorphAtomic *dmorphAtomic = DMORPHATOMIC(object);

    dmorphAtomic->values = NULL;
    dmorphAtomic->interpolator = NULL;
    dmorphAtomic->renderCallBack = NULL;
    return object;
}

/* atomic plugin destructor */
static void *DMorphAtomicDtor(void *object, RwInt32 offset, RwInt32 size) {
    RpDMorphAtomic *dmorphAtomic = DMORPHATOMIC(object);

    if (dmorphAtomic->values != NULL) {
        RwFree(dmorphAtomic->values);
        dmorphAtomic->values = NULL;
    }
    if (dmorphAtomic->interpolator != NULL) {
        RwFree(dmorphAtomic->interpolator);
        dmorphAtomic->interpolator = NULL;
    }
    dmorphAtomic->renderCallBack = NULL;
    return object;
}

/* Allocates the zeroed weights of an atomic, one per target of its geometry, in its plugin data.
 * Matching workaround: an inferred function. The compiler expanded it in its two callers, whose
 * code still tests the atomic or NULL that it returns, in the PS2 release (SLUS-21261) too. Written
 * out in RpDMorphAtomicSetAnimation, the code differs by 78 words. Revisit if a build turns up that
 * has it as code of its own. */
static RpAtomic *DMorphAtomicCreateValues(RpAtomic *atomic) {
    RpDMorphAtomic *dmorphAtomic = DMORPHATOMIC(atomic);
    RwInt32 size = RpDMorphGeometryGetNumDMorphTargets(atomic->geometry) * sizeof(RwReal);

    dmorphAtomic->values = RwMalloc(size, rwMEMHINT_DMORPH);
    if (dmorphAtomic->values == NULL) {
        RWERRORPLUGIN(rpID_DMORPHPLUGIN, (E_RW_NOMEM, size));
        return NULL;
    }
    memset(dmorphAtomic->values, 0, size);
    return atomic;
}

/* atomic plugin copy: copies the weights, but not the animation */
static void *DMorphAtomicCopy(void *dstObject, const void *srcObject, RwInt32 offset,
                              RwInt32 size) {
    RpAtomic *dst = dstObject;
    const RpAtomic *src = srcObject;
    RwUInt32 numDMorphTargets;

    if (src->geometry != NULL) {
        numDMorphTargets = RpDMorphGeometryGetNumDMorphTargets(src->geometry);
        if (numDMorphTargets != 0) {
            RpDMorphAtomic *srcData = DMORPHATOMIC(src);
            RpDMorphAtomic *dstData = DMORPHATOMIC(dst);

            if (DMorphAtomicCreateValues(dst) != NULL) {
                if (srcData->values != NULL) {
                    memcpy(dstData->values, srcData->values, numDMorphTargets * sizeof(RwReal));
                } else {
                    memset(dstData->values, 0, numDMorphTargets * sizeof(RwReal));
                }
            }
            dstData->interpolator = NULL;
            dstData->renderCallBack = srcData->renderCallBack;
        }
    }
    return dstObject;
}

/* atomic stream callback run on every load: installs the render callback of delta morphed
 * atomics */
static RwBool DMorphAtomicAlways(void *object, RwInt32 offset, RwInt32 size) {
    RpAtomic *atomic = object;

    if (RpDMorphGeometryGetNumDMorphTargets(atomic->geometry) != 0) {
        RpDMorphAtomicInitialize(atomic);
    }
    return TRUE;
}

/* atomic stream rights callback */
RwBool fn_804441E4(void *object, RwInt32 offset, RwInt32 size, RwUInt32 extraData) {
    fn_804442A4(object, 1);
    return TRUE;
}

/* Attaches the plugin to atomics */
RwBool _rpDMorphAtomicPluginAttach(void) {
    rpDMorphAtomicDataOffset =
        RpAtomicRegisterPlugin(sizeof(RpDMorphAtomic), rpID_DMORPHPLUGIN, DMorphAtomicCtor,
                               DMorphAtomicDtor, DMorphAtomicCopy);
    if (rpDMorphAtomicDataOffset < 0) {
        return FALSE;
    }
    RpAtomicSetStreamAlwaysCallBack(rpID_DMORPHPLUGIN, DMorphAtomicAlways);
    RpAtomicSetStreamRightsCallBack(rpID_DMORPHPLUGIN, fn_804441E4);
    return TRUE;
}

/* Puts the delta morph render callback in front of the atomic's own */
RpAtomic *RpDMorphAtomicInitialize(RpAtomic *atomic) {
    DMORPHATOMIC(atomic)->renderCallBack = atomic->renderCallBack;
    atomic->renderCallBack = DMorphAtomicLinearBuild;
    return atomic;
}

/* Restores the atomic's own render callback and sets its pipeline */
RpAtomic *fn_804442A4(RpAtomic *atomic, RwInt32 pipelineIndex) {
    RpDMorphAtomic *dmorphAtomic = DMORPHATOMIC(atomic);

    if (dmorphAtomic->renderCallBack != NULL) {
        atomic->renderCallBack = dmorphAtomic->renderCallBack;
        dmorphAtomic->renderCallBack = NULL;
    }
    return fn_80445CE0(atomic, pipelineIndex);
}

/* The weights of an atomic, allocated (zeroed) on first use; NULL if that fails */
RwReal *RpDMorphAtomicGetDMorphValues(RpAtomic *atomic) {
    RpDMorphAtomic *dmorphAtomic = DMORPHATOMIC(atomic);

    if (dmorphAtomic->values == NULL) {
        RwInt32 size = RpDMorphGeometryGetNumDMorphTargets(atomic->geometry) * sizeof(RwReal);

        dmorphAtomic->values = RwMalloc(size, rwMEMHINT_DMORPH);
        if (dmorphAtomic->values == NULL) {
            RWERRORPLUGIN(rpID_DMORPHPLUGIN, (E_RW_NOMEM, size));
        } else {
            memset(dmorphAtomic->values, 0, size);
        }
    }
    return dmorphAtomic->values;
}

/* Allocates the animation state of an atomic. Matching workaround: inferred like
 * DMorphAtomicCreateValues; written out in RpDMorphAtomicSetAnimation, the code differs by 123
 * words. Revisit it together with that one. */
static RpAtomic *DMorphAtomicCreateInterpolator(RpAtomic *atomic) {
    RwUInt32 numDMorphTargets = RpDMorphGeometryGetNumDMorphTargets(atomic->geometry);
    RwInt32 size = numDMorphTargets * (sizeof(RwReal) + sizeof(RpDMorphFrame *)) +
                   sizeof(RpDMorphInterpolator);
    RpDMorphInterpolator *interpolator = RwMalloc(size, rwMEMHINT_DMORPH);

    if (interpolator == NULL) {
        RWERRORPLUGIN(rpID_DMORPHPLUGIN, (E_RW_NOMEM, size));
        return NULL;
    }
    memset(interpolator, 0, size);
    interpolator->frameTimes = (RwReal *)(interpolator + 1);
    interpolator->frames = (RpDMorphFrame **)(interpolator->frameTimes + numDMorphTargets);
    DMORPHATOMIC(atomic)->interpolator = interpolator;
    return atomic;
}

/* Sets the delta morph animation of an atomic and starts it at each target's first frame; NULL
 * stops it */
RpAtomic *RpDMorphAtomicSetAnimation(RpAtomic *atomic, RpDMorphAnimation *animation) {
    RpDMorphAtomic *dmorphAtomic = DMORPHATOMIC(atomic);

    if (animation == NULL) {
        RwUInt32 i;

        if (dmorphAtomic->interpolator != NULL) {
            for (i = 0; i < RpDMorphGeometryGetNumDMorphTargets(atomic->geometry); i++) {
                dmorphAtomic->interpolator->frames[i] = NULL;
            }
            dmorphAtomic->interpolator->animation = NULL;
        }
    } else {
        RwUInt32 i;
        RpDMorphInterpolator *interpolator;
        RwReal *values;

        if (dmorphAtomic->interpolator == NULL) {
            if (DMorphAtomicCreateInterpolator(atomic) == NULL) {
                return NULL;
            }
        }
        if (dmorphAtomic->values == NULL) {
            if (DMorphAtomicCreateValues(atomic) == NULL) {
                return NULL;
            }
        }

        values = dmorphAtomic->values;
        interpolator = dmorphAtomic->interpolator;
        interpolator->animation = animation;
        interpolator->time = 0.0f;
        for (i = 0; i < RpDMorphGeometryGetNumDMorphTargets(atomic->geometry); i++) {
            if (i < animation->numDMorphTargets && animation->frameLists[i].frames != NULL) {
                interpolator->frames[i] = animation->frameLists[i].frames;
                interpolator->frameTimes[i] = 0.0f;
                values[i] = animation->frameLists[i].frames->startValue;
            } else {
                interpolator->frames[i] = NULL;
                interpolator->frameTimes[i] = 0.0f;
                values[i] = 0.0f;
            }
        }
    }
    return atomic;
}

/* Advances an atomic's delta morph animation by delta: moves each target along its frames and sets
 * its weight; calls the animation callback when a target's frames loop back */
RpAtomic *RpDMorphAtomicAddTime(RpAtomic *atomic, RwReal delta) {
    RpDMorphAtomic *dmorphAtomic = DMORPHATOMIC(atomic);
    RpDMorphInterpolator *interpolator = dmorphAtomic->interpolator;
    RpDMorphFrame **frames;
    RwReal *frameTimes;
    RwBool looped = FALSE;
    RwUInt32 i;

    interpolator->time += delta;
    frames = interpolator->frames;
    frameTimes = interpolator->frameTimes;
    for (i = 0; i < RpDMorphGeometryGetNumDMorphTargets(atomic->geometry);
         frames++, frameTimes++, i++) {
        if (*frames != NULL) {
            *frameTimes += delta;
            while (*frameTimes > (*frames)->duration) {
                RpDMorphFrame *frame;
                RpDMorphFrame *next;

                *frameTimes -= (*frames)->duration;
                frame = *frames;
                if (frame->nextFrame == rpDMORPHNOFRAME) {
                    *frames = NULL;
                    break;
                }
                next = &interpolator->animation->frameLists[i].frames[frame->nextFrame];
                looped |= next < frame;
                *frames = next;
            }
            if (*frames != NULL) {
                RpDMorphFrame *frame = *frames;

                dmorphAtomic->values[i] =
                    *frameTimes * frame->recipDuration * (frame->endValue - frame->startValue) +
                    frame->startValue;
            }
        }
    }
    if (looped && interpolator->callBack != NULL) {
        interpolator->callBack(atomic, interpolator->callBackData);
    }
    return atomic;
}
