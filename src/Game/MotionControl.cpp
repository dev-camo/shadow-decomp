/* The control of motions: the motions of a control, their playback and their blending (the original
 * name of the file is unknown; see Game/MotionControl.h).
 *
 * The functions stand in the order that the PS2 release (SLUS-21261) has them in, from 0x17C390
 * on. Deferred inlining makes the GameCube compiler emit the last one first. The PS2 release has
 * eight more functions, which the GameCube compiler expanded where they are called: the static
 * ones. */
#include <cstdio>
#include <cstring>

#include "Game/fn_80411714_resource_groups.h"
#include "Game/fn_804110EC_allocator_hooks.h"
#include "Game/MotionControl.h"
#include "Game/MotionEventId.h"
#include <cmath>

/* The names of the variables of this file are inferred. */

/* The factor that is applied to the speed of a range (see stMtnSetSpeedFactor). */
static float s_speedFactor = 1.0f;

/* The curve evaluators for the direction of the playback, selected by MotionEvaluateTracks and
 * MotionEvalRootTrack. Only the first is called. */
static MotionCurveEvaluator s_evaluateValue;
static MotionCurveEvaluator s_evaluateSlope;
static MotionCurveBothEvaluator s_evaluateValueAndSlope;

/* The matrices of the listed players while their tree is walked, by their places in the list. The
 * last entry is the matrix that the first of them is blended with. */
static Matrix34 s_matrices[5];

/* The work of the blending callbacks (see MotionStepBlendMatrixDynamicTranslate), of
 * MotionCaptureBlendSnapshot and of MotionFinalizeStep, by the index of the player: the blended
 * values so far, whether the player waits, is done and has a blended value, and its ratio.
 * MotionCreatePlayWorkFromBones creates at most four players. */
static Matrix34 s_blendedMatrices[4];
static Vector3 s_blendedVectors[4];
static int s_isWaiting[4];
static int s_isDone[4];
static int s_hasBlended[4];
static float s_ratios[4];

/* Interpolates two vectors: t = 0 gives b and t = 1 gives a (name inferred; 0x17C390 in the PS2
 * release). */
static void InterpolateVector(Vector3 *result, const Vector3 *a, const Vector3 *b, float t) {
    result->x = t * a->x + (1.0f - t) * b->x;
    result->y = t * a->y + (1.0f - t) * b->y;
    result->z = t * a->z + (1.0f - t) * b->z;
}

/* Interpolates the translations of two matrices in the same way (name inferred; 0x17C3E0 in the PS2
 * release). */
static void InterpolateTranslation(Matrix34 *result, const Matrix34 *a, const Matrix34 *b,
                                   float t) {
    result->values[0][3] = t * a->values[0][3] + (1.0f - t) * b->values[0][3];
    result->values[1][3] = t * a->values[1][3] + (1.0f - t) * b->values[1][3];
    result->values[2][3] = t * a->values[2][3] + (1.0f - t) * b->values[2][3];
}

/* Blends two matrices: their rotations as quaternions, interpolated, then normalised to unit
 * columns. */
void MotionBlendMatrixRotation(Matrix34 *result, const Matrix34 *a, const Matrix34 *b, float t) {
    Quat blended;
    Quat rotationB;
    Quat rotationA;

    MotionMatrixToQuat(&rotationA, a);
    MotionMatrixToQuat(&rotationB, b);
    MotionQuatSlerp(&blended, &rotationA, &rotationB, t);
    MotionQuatToMatrix(result, &blended);
    MotionMatrixNormalizeAxes(result, result);
}

/* a and b are not pointers to const: the original reads the translation of each row of a and b
 * only after storing the blended translation of the previous row, which the compiler does only
 * when those stores may change them. */
void MotionBlendMatrix(Matrix34 *result, Matrix34 *a, Matrix34 *b, float t) {
    Matrix34 blended;

    MotionBlendMatrixRotation(&blended, a, b, t);
    InterpolateTranslation(&blended, a, b, t);
    *result = blended;
}

/* MotionEvalTranslationTrack, MotionEvalRotationTrack, MotionEvalScaleTrack and
 * MotionEvalInverseScaleTrack evaluate the three curves of a track into its vector. They read the
 * curves through a pointer of their own: the original computes the address of the first curve once,
 * on the PS2 as well. */
void MotionEvalTranslationTrack(void *data) {
    MotionTranslationTrack *track = (MotionTranslationTrack *)data;
    MotionKeyCursor *curves = track->curves;

    if (curves[0].position != 0) {
        track->value.x = s_evaluateValue(&curves[0]);
    }
    if (curves[1].position != 0) {
        track->value.y = s_evaluateValue(&curves[1]);
    }
    if (curves[2].position != 0) {
        track->value.z = s_evaluateValue(&curves[2]);
    }
    if (track->scale > 0.0f) {
        track->value.x *= track->scale;
        track->value.y *= track->scale;
        track->value.z *= track->scale;
    }
}

void MotionEvalRotationTrack(void *data) {
    MotionRotationTrack *track = (MotionRotationTrack *)data;
    MotionKeyCursor *curves = track->curves;

    if (curves[0].position != 0) {
        track->value.x = s_evaluateValue(&curves[0]);
    }
    if (curves[1].position != 0) {
        track->value.y = s_evaluateValue(&curves[1]);
    }
    if (curves[2].position != 0) {
        track->value.z = s_evaluateValue(&curves[2]);
    }
}

void MotionEvalEmptyTrack(void *data) {}

void MotionEvalScaleTrack(void *data) {
    MotionScaleTrack *track = (MotionScaleTrack *)data;
    MotionKeyCursor *curves = track->curves;

    if (curves[0].position != 0) {
        track->value.x = s_evaluateValue(&curves[0]);
    }
    if (curves[1].position != 0) {
        track->value.y = s_evaluateValue(&curves[1]);
    }
    if (curves[2].position != 0) {
        track->value.z = s_evaluateValue(&curves[2]);
    }
}

/* Stores the reciprocals of the values: the first step of a node takes the scale of its parent back
 * with them. */
void MotionEvalInverseScaleTrack(void *data) {
    MotionScaleTrack *track = (MotionScaleTrack *)data;
    MotionKeyCursor *curves = track->curves;

    if (curves[0].position != 0) {
        track->value.x = 1.0f / s_evaluateValue(&curves[0]);
    }
    if (curves[1].position != 0) {
        track->value.y = 1.0f / s_evaluateValue(&curves[1]);
    }
    if (curves[2].position != 0) {
        track->value.z = 1.0f / s_evaluateValue(&curves[2]);
    }
}

/* Negates the components of the translation as the node's mirrorFlags say. */
void MotionMirrorTranslationTrack(void *data) {
    MotionTranslationTrack *track = static_cast<MotionTranslationTrack *>(data);
    BoneNode *definition = track->definition;

    if (definition->mirrorFlags & BONE_MIRROR_TRANSLATION_X) {
        track->value.x = -track->value.x;
    }
    if (definition->mirrorFlags & BONE_MIRROR_TRANSLATION_Y) {
        track->value.y = -track->value.y;
    }
    if (definition->mirrorFlags & BONE_MIRROR_TRANSLATION_Z) {
        track->value.z = -track->value.z;
    }
}

/* The mirror callback of the translation track of a node that has a mirror: negates the vector as
 * MotionMirrorTranslationTrack does, and when the mirror node has a translation track, too, negates
 * the mirror's vector as its own mirrorFlags say and exchanges the two. */
void MotionSwapMirrorTranslationTrack(void *data) {
    MotionTranslationTrack *track = (MotionTranslationTrack *)data;

    BoneNode *definition = track->definition;
    BoneNode *mirrorDefinition = track->mirrorDefinition;
    MotionTrackNode *mirrorTrackNode = track->mirrorTrackNode;

    if (definition->mirrorFlags & BONE_MIRROR_TRANSLATION_X) {
        track->value.x = -track->value.x;
    }
    if (definition->mirrorFlags & BONE_MIRROR_TRANSLATION_Y) {
        track->value.y = -track->value.y;
    }
    if (definition->mirrorFlags & BONE_MIRROR_TRANSLATION_Z) {
        track->value.z = -track->value.z;
    }
    if (mirrorDefinition->curveFlags & BONE_CURVES_TRANSLATION) {
        MotionTranslationTrack *mirrorTrack = (MotionTranslationTrack *)(mirrorTrackNode + 1);
        Vector3 saved;

        if (mirrorDefinition->mirrorFlags & BONE_MIRROR_TRANSLATION_X) {
            mirrorTrack->value.x = -mirrorTrack->value.x;
        }
        if (mirrorDefinition->mirrorFlags & BONE_MIRROR_TRANSLATION_Y) {
            mirrorTrack->value.y = -mirrorTrack->value.y;
        }
        if (mirrorDefinition->mirrorFlags & BONE_MIRROR_TRANSLATION_Z) {
            mirrorTrack->value.z = -mirrorTrack->value.z;
        }
        saved = track->value;
        track->value = mirrorTrack->value;
        mirrorTrack->value = saved;
    }
}

/* Reverses the angles that the node's mirrorFlags name, measured from the node's own rotation. */
void MotionMirrorRotationTrack(void *data) {
    MotionRotationTrack *track = (MotionRotationTrack *)data;
    BoneNode *definition = track->definition;

    if (definition->mirrorFlags & BONE_MIRROR_ROTATION_X) {
        track->value.x = 2.0f * definition->rotation[0] - track->value.x;
    }
    if (definition->mirrorFlags & BONE_MIRROR_ROTATION_Y) {
        track->value.y = 2.0f * definition->rotation[1] - track->value.y;
    }
    if (definition->mirrorFlags & BONE_MIRROR_ROTATION_Z) {
        track->value.z = 2.0f * definition->rotation[2] - track->value.z;
    }
}

/* The mirror callback of the rotation track of a node that has a mirror: when the mirror node has a
 * rotation track, too, exchanges the two rotations, each measured from its node's own rotation and
 * reversed as that node's mirrorFlags say; otherwise reverses the angles as
 * MotionMirrorRotationTrack does. */
void MotionSwapMirrorRotationTrack(void *data) {
    MotionRotationTrack *track = (MotionRotationTrack *)data;

    BoneNode *definition = track->definition;
    BoneNode *mirrorDefinition = track->mirrorDefinition;
    MotionTrackNode *mirrorTrackNode = track->mirrorTrackNode;

    if (mirrorDefinition->curveFlags & BONE_CURVES_ROTATION) {
        MotionRotationTrack *mirrorTrack = (MotionRotationTrack *)(mirrorTrackNode + 1);
        Vector3 saved;

        if (definition->mirrorFlags & BONE_MIRROR_ROTATION_X) {
            track->value.x =
                mirrorDefinition->rotation[0] - (track->value.x - definition->rotation[0]);
        } else {
            track->value.x =
                mirrorDefinition->rotation[0] + (track->value.x - definition->rotation[0]);
        }
        if (definition->mirrorFlags & BONE_MIRROR_ROTATION_Y) {
            track->value.y =
                mirrorDefinition->rotation[1] - (track->value.y - definition->rotation[1]);
        } else {
            track->value.y =
                mirrorDefinition->rotation[1] + (track->value.y - definition->rotation[1]);
        }
        if (definition->mirrorFlags & BONE_MIRROR_ROTATION_Z) {
            track->value.z =
                mirrorDefinition->rotation[2] - (track->value.z - definition->rotation[2]);
        } else {
            track->value.z =
                mirrorDefinition->rotation[2] + (track->value.z - definition->rotation[2]);
        }
        if (mirrorDefinition->mirrorFlags & BONE_MIRROR_ROTATION_X) {
            mirrorTrack->value.x =
                definition->rotation[0] - (mirrorTrack->value.x - mirrorDefinition->rotation[0]);
        } else {
            mirrorTrack->value.x =
                definition->rotation[0] + (mirrorTrack->value.x - mirrorDefinition->rotation[0]);
        }
        if (mirrorDefinition->mirrorFlags & BONE_MIRROR_ROTATION_Y) {
            mirrorTrack->value.y =
                definition->rotation[1] - (mirrorTrack->value.y - mirrorDefinition->rotation[1]);
        } else {
            mirrorTrack->value.y =
                definition->rotation[1] + (mirrorTrack->value.y - mirrorDefinition->rotation[1]);
        }
        if (mirrorDefinition->mirrorFlags & BONE_MIRROR_ROTATION_Z) {
            mirrorTrack->value.z =
                definition->rotation[2] - (mirrorTrack->value.z - mirrorDefinition->rotation[2]);
        } else {
            mirrorTrack->value.z =
                definition->rotation[2] + (mirrorTrack->value.z - mirrorDefinition->rotation[2]);
        }
        saved = track->value;
        track->value = mirrorTrack->value;
        mirrorTrack->value = saved;
    } else {
        if (definition->mirrorFlags & BONE_MIRROR_ROTATION_X) {
            track->value.x = 2.0f * definition->rotation[0] - track->value.x;
        }
        if (definition->mirrorFlags & BONE_MIRROR_ROTATION_Y) {
            track->value.y = 2.0f * definition->rotation[1] - track->value.y;
        }
        if (definition->mirrorFlags & BONE_MIRROR_ROTATION_Z) {
            track->value.z = 2.0f * definition->rotation[2] - track->value.z;
        }
    }
}

void MotionMirrorEmptyTrack(void *data) {}

void MotionStepSingleStaticTranslate(void *data) {
    MotionStaticStepData *step = (MotionStaticStepData *)data;

    g_motionMatrixStack->GetTop()->Translate(*step->value);
}

/* Rotates the matrix on top of the matrix stack by the three angles of a vector (radians), each
 * truncated to whole angle units of which only the low 16 bits are used; an angle that truncates
 * to zero is skipped. */
void MotionStepSingleStaticRotate(void *data) {
    MotionStaticStepData *step = (MotionStaticStepData *)data;
    const Vector3 *rotation = step->value;
    MotionAngles units;
    units.x = MOTION_RADIANS_TO_UNITS(rotation->x);
    units.y = MOTION_RADIANS_TO_UNITS(rotation->y);
    units.z = MOTION_RADIANS_TO_UNITS(rotation->z);

    if (units.z != 0) {
        g_motionMatrixStack->GetTop()->RotateZ(MOTION_UNITS_TO_RADIANS(units.z));
    }
    if (units.y != 0) {
        g_motionMatrixStack->GetTop()->RotateY(MOTION_UNITS_TO_RADIANS(units.y));
    }
    if (units.x != 0) {
        g_motionMatrixStack->GetTop()->RotateX(MOTION_UNITS_TO_RADIANS(units.x));
    }
}

void MotionStepEmpty(void *data) {}

/* The same as MotionStepBlendStaticScale. */
void MotionStepSingleStaticScale(void *data) {
    MotionStaticStepData *step = (MotionStaticStepData *)data;

    if (step->value->x != 1.0f || step->value->y != 1.0f || step->value->z != 1.0f) {
        g_motionMatrixStack->GetTop()->Scale(*step->value);
    }
}

/* The pointer with the given number in a row of pointers of different types: after its first two
 * words the data of a step has two pointers for each player, its track (index * 2) and its blend
 * (index * 2 + 1). The original calculates the number and then its offset in bytes (0x8041D7B0 in
 * the USA release: addi, slwi, lwzx); ((type **)pointers)[number] would add the 1 to the offset of
 * the load. */
#define MOTION_POINTER(type, pointers, number)                                                     \
    (*(type **)((char *)(pointers) + (number) * sizeof(void *)))

void MotionStepSingleDynamicTranslate(void *data) {
    MotionPlayerList *players = *(MotionPlayerList **)data;
    data = (MotionPlayerList **)data + 1;
    MotionTransformState *state = *(MotionTransformState **)data;
    data = (MotionTransformState **)data + 1;
    Vector3 *offset = MOTION_POINTER(Vector3, data, players->listedIndices[0] * 2);

    g_motionMatrixStack->GetTop()->Translate(*offset);
}

void MotionStepSingleDynamicRotate(void *data) {
    MotionPlayerList *players = *(MotionPlayerList **)data;
    data = (MotionPlayerList **)data + 1;
    MotionTransformState *state = *(MotionTransformState **)data;
    data = (MotionTransformState **)data + 1;
    Vector3 *rotation = MOTION_POINTER(Vector3, data, players->listedIndices[0] * 2);
    MotionAngles units;
    units.x = MOTION_RADIANS_TO_UNITS(rotation->x);
    units.y = MOTION_RADIANS_TO_UNITS(rotation->y);
    units.z = MOTION_RADIANS_TO_UNITS(rotation->z);

    if (units.z != 0) {
        g_motionMatrixStack->GetTop()->RotateZ(MOTION_UNITS_TO_RADIANS(units.z));
    }
    if (units.y != 0) {
        g_motionMatrixStack->GetTop()->RotateY(MOTION_UNITS_TO_RADIANS(units.y));
    }
    if (units.x != 0) {
        g_motionMatrixStack->GetTop()->RotateX(MOTION_UNITS_TO_RADIANS(units.x));
    }
}

void MotionStepSingleDynamicScale(void *data) {
    MotionPlayerList *players = *(MotionPlayerList **)data;
    data = (MotionPlayerList **)data + 1;
    MotionTransformState *state = *(MotionTransformState **)data;
    data = (MotionTransformState **)data + 1;
    Vector3 *scale = MOTION_POINTER(Vector3, data, players->listedIndices[0] * 2);

    if (scale->x != 1.0f || scale->y != 1.0f || scale->z != 1.0f) {
        g_motionMatrixStack->GetTop()->Scale(*scale);
    }
}

void MotionStepBlendMatrixStaticTranslate(void *data) {
    MotionStaticStepData *step = (MotionStaticStepData *)data;
    const Vector3 *offset = step->value;
    g_motionMatrixStack->Push();
    for (int i = 0; i < 5; i++) {
        *g_motionMatrixStack->GetTop() = s_matrices[i];
        g_motionMatrixStack->GetTop()->Translate(*offset);
        s_matrices[i] = *g_motionMatrixStack->GetTop();
    }
    g_motionMatrixStack->Pop();
    g_motionMatrixStack->GetTop()->Translate(*offset);
}

void MotionStepBlendMatrixStaticRotate(void *data) {
    MotionStaticStepData *step = (MotionStaticStepData *)data;
    const Vector3 *rotation = step->value;
    MotionAngles units;
    units.x = MOTION_RADIANS_TO_UNITS(rotation->x);
    units.y = MOTION_RADIANS_TO_UNITS(rotation->y);
    units.z = MOTION_RADIANS_TO_UNITS(rotation->z);

    g_motionMatrixStack->Push();
    for (int i = 0; i < 5; i++) {
        *g_motionMatrixStack->GetTop() = s_matrices[i];
        if (units.z != 0) {
            g_motionMatrixStack->GetTop()->RotateZ(MOTION_UNITS_TO_RADIANS(units.z));
        }
        if (units.y != 0) {
            g_motionMatrixStack->GetTop()->RotateY(MOTION_UNITS_TO_RADIANS(units.y));
        }
        if (units.x != 0) {
            g_motionMatrixStack->GetTop()->RotateX(MOTION_UNITS_TO_RADIANS(units.x));
        }
        s_matrices[i] = *g_motionMatrixStack->GetTop();
    }
    g_motionMatrixStack->Pop();
    if (units.z != 0) {
        g_motionMatrixStack->GetTop()->RotateZ(MOTION_UNITS_TO_RADIANS(units.z));
    }
    if (units.y != 0) {
        g_motionMatrixStack->GetTop()->RotateY(MOTION_UNITS_TO_RADIANS(units.y));
    }
    if (units.x != 0) {
        g_motionMatrixStack->GetTop()->RotateX(MOTION_UNITS_TO_RADIANS(units.x));
    }
}

void MotionStepBlendMatrixStaticScale(void *data) {
    MotionStaticStepData *step = (MotionStaticStepData *)data;
    const Vector3 *scale = step->value;
    if (scale->x != 1.0f || scale->y != 1.0f || scale->z != 1.0f) {
        g_motionMatrixStack->Push();
        for (int i = 0; i < 5; i++) {
            *g_motionMatrixStack->GetTop() = s_matrices[i];
            g_motionMatrixStack->GetTop()->Scale(*scale);
            s_matrices[i] = *g_motionMatrixStack->GetTop();
        }
        g_motionMatrixStack->Pop();
        g_motionMatrixStack->GetTop()->Scale(*scale);
    }
}

/* The callbacks from here to MotionStepBlendDynamicPreScale, which MotionInstallBlendSteps installs
 * for steps with tracks, combine the values that the listed players have for the step and apply the
 * result to the matrix on the stack (behaviour inferred). MotionStepBlendDynamicPreScale and
 * MotionStepBlendDynamicScale do so with a scale, MotionStepBlendDynamicRotate with a rotation and
 * MotionStepBlendDynamicTranslate with a translation. A root with a bit of BONE_CURVES_TRANSLATION
 * in its curveFlags gets the other four: MotionStepBlendMatrixDynamicPreScale and
 * MotionStepBlendMatrixDynamicScale also scale the matrices of the players in s_matrices;
 * MotionStepBlendMatrixDynamicTranslate and MotionStepBlendMatrixDynamicRotate first move or turn
 * those matrices, combine their translations or rotations, and put the result in place of that part
 * of the matrix on the stack.
 *
 * The value of a player goes into the value of its blend target (MotionPlayerList.blendTargets), or
 * into the result when it has none. With MOTION_BLEND_ACTIVE it is blended with what is there, by
 * its ratio in s_ratios; the first listed player is blended with the value in the state of the
 * step, or in the last entry of s_matrices, instead. Without the flag it replaces what is there. A
 * player waits (s_isWaiting) while a later one in the list still has to go into it; behind a
 * waiting player, those without a target wait as well. The passes repeat until none has to wait.
 * s_isDone marks the players that are done, s_hasBlended those with a value in the work array
 * (s_blendedVectors or s_blendedMatrices). */
void MotionStepBlendMatrixDynamicTranslate(void *data) {
    int i;
    int j;
    int index;
    int otherIndex;
    int pending;
    MotionPlayerList *players = *(MotionPlayerList **)data;
    data = (MotionPlayerList **)data + 1;
    MotionTransformState *state = *(MotionTransformState **)data;
    data = (MotionTransformState **)data + 1;
    Matrix34 matrix;
    Vector3 *source;
    Vector3 result;
    Vector3 current;
    Vector3 parent;

#ifndef SHADOW_MATCHING
    /* See MotionStepBlendDynamicRotate. */
    MotionMatrixGetTranslation(&result, 0);
#endif

    for (i = 0; i < players->count; i++) {
        index = players->listedIndices[i];
        if (index == -1) {
            break;
        }
        s_isDone[index] = 0;
        s_hasBlended[index] = 0;
    }
    g_motionMatrixStack->Push();
    for (i = 0; i < players->count; i++) {
        index = players->listedIndices[i];
        if (index == -1) {
            break;
        }
        source = MOTION_POINTER(Vector3, data, index * 2);
        MotionBlend *blend = MOTION_POINTER(MotionBlend, data, index * 2 + 1);
        if ((blend->flags & MOTION_BLEND_ACTIVE) && i == 0) {
            Vector3 translation;
            translation.x = state->matrix.values[0][3];
            translation.y = state->matrix.values[1][3];
            translation.z = state->matrix.values[2][3];
            *g_motionMatrixStack->GetTop() = s_matrices[4];
            g_motionMatrixStack->GetTop()->Translate(translation);
            s_matrices[4] = *g_motionMatrixStack->GetTop();
        }
        *g_motionMatrixStack->GetTop() = s_matrices[i];
        g_motionMatrixStack->GetTop()->Translate(*source);
        s_matrices[i] = *g_motionMatrixStack->GetTop();
    }
    do {
        for (i = 0, pending = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (pending && players->blendTargets[index] == -1) {
                s_isWaiting[index] = 1;
                continue;
            }
            for (j = i + 1, s_isWaiting[index] = 0; j < players->count; j++) {
                otherIndex = players->listedIndices[j];
                if (otherIndex == -1) {
                    break;
                }
                if (s_isDone[otherIndex] != 0) {
                    continue;
                }
                if (players->blendTargets[otherIndex] == index) {
                    s_isWaiting[index] = 1;
                    pending = 1;
                    break;
                }
            }
        }
        for (i = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (s_isDone[index] != 0) {
                continue;
            }
            current.x = s_matrices[i].values[0][3];
            current.y = s_matrices[i].values[1][3];
            current.z = s_matrices[i].values[2][3];
            source = &current;
            if (s_isWaiting[index] != 0) {
                if (s_hasBlended[index] == 0) {
                    s_blendedVectors[index] = *source;
                    s_hasBlended[index] = 1;
                }
                continue;
            }
            s_isDone[index] = 1;
            Vector3 *value;
            Vector3 *destination;
            Vector3 *previous;
            otherIndex = players->blendTargets[index];
            if (otherIndex == -1) {
                destination = previous = &result;
            } else {
                destination = previous = &s_blendedVectors[otherIndex];
                s_hasBlended[otherIndex] = 1;
            }
            if (s_hasBlended[index] != 0) {
                value = &s_blendedVectors[index];
            } else {
                value = source;
            }
            MotionBlend *blend = MOTION_POINTER(MotionBlend, data, index * 2 + 1);
            if (blend->flags & MOTION_BLEND_ACTIVE) {
                if (i == 0) {
                    parent.x = s_matrices[4].values[0][3];
                    parent.y = s_matrices[4].values[1][3];
                    parent.z = s_matrices[4].values[2][3];
                    previous = &parent;
                }
                InterpolateVector(destination, value, previous, s_ratios[index]);
            } else {
                *destination = *value;
            }
        }
    } while (pending);
    g_motionMatrixStack->Pop();
    matrix = *g_motionMatrixStack->GetTop();
    matrix.values[0][3] = result.x;
    matrix.values[1][3] = result.y;
    matrix.values[2][3] = result.z;
    *g_motionMatrixStack->GetTop() = matrix;
}

void MotionStepBlendMatrixDynamicRotate(void *data) {
    int i;
    int j;
    int index;
    int otherIndex;
    int pending;
    MotionPlayerList *players = *(MotionPlayerList **)data;
    data = (MotionPlayerList **)data + 1;
    MotionTransformState *state = *(MotionTransformState **)data;
    data = (MotionTransformState **)data + 1;
    Matrix34 matrix;
    Matrix34 result;

#ifndef SHADOW_MATCHING
    /* See MotionStepBlendDynamicRotate. */
    result = *g_motionMatrixStack->GetTop();
#endif

    for (i = 0; i < players->count; i++) {
        index = players->listedIndices[i];
        if (index == -1) {
            break;
        }
        s_isDone[index] = 0;
        s_hasBlended[index] = 0;
    }
    g_motionMatrixStack->Push();
    for (i = 0; i < players->count; i++) {
        index = players->listedIndices[i];
        if (index == -1) {
            break;
        }
        Vector3 *rotation = MOTION_POINTER(Vector3, data, index * 2);
        MotionBlend *blend = MOTION_POINTER(MotionBlend, data, index * 2 + 1);
        if ((blend->flags & MOTION_BLEND_ACTIVE) && i == 0) {
            matrix = state->matrix;
            matrix.values[0][3] = matrix.values[1][3] = matrix.values[2][3] = 0.0f;
            *g_motionMatrixStack->GetTop() = s_matrices[4];
            g_motionMatrixStack->GetTop()->Multiply(matrix);
            s_matrices[4] = *g_motionMatrixStack->GetTop();
        }
        *g_motionMatrixStack->GetTop() = s_matrices[i];
        MotionAngles units;
        units.x = MOTION_RADIANS_TO_UNITS(rotation->x);
        units.y = MOTION_RADIANS_TO_UNITS(rotation->y);
        units.z = MOTION_RADIANS_TO_UNITS(rotation->z);
        if (units.z != 0) {
            g_motionMatrixStack->GetTop()->RotateZ(MOTION_UNITS_TO_RADIANS(units.z));
        }
        if (units.y != 0) {
            g_motionMatrixStack->GetTop()->RotateY(MOTION_UNITS_TO_RADIANS(units.y));
        }
        if (units.x != 0) {
            g_motionMatrixStack->GetTop()->RotateX(MOTION_UNITS_TO_RADIANS(units.x));
        }
        s_matrices[i] = *g_motionMatrixStack->GetTop();
    }
    do {
        for (i = 0, pending = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (pending && players->blendTargets[index] == -1) {
                s_isWaiting[index] = 1;
                continue;
            }
            for (j = i + 1, s_isWaiting[index] = 0; j < players->count; j++) {
                otherIndex = players->listedIndices[j];
                if (otherIndex == -1) {
                    break;
                }
                if (s_isDone[otherIndex] != 0) {
                    continue;
                }
                if (players->blendTargets[otherIndex] == index) {
                    s_isWaiting[index] = 1;
                    pending = 1;
                    break;
                }
            }
        }
        for (i = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (s_isDone[index] != 0) {
                continue;
            }
            if (s_isWaiting[index] != 0) {
                if (s_hasBlended[index] == 0) {
                    s_blendedMatrices[index] = s_matrices[i];
                    s_hasBlended[index] = 1;
                }
                continue;
            }
            s_isDone[index] = 1;
            Matrix34 *value;
            Matrix34 *destination;
            Matrix34 *previous;
            otherIndex = players->blendTargets[index];
            if (otherIndex == -1) {
                destination = previous = &result;
            } else {
                destination = previous = &s_blendedMatrices[otherIndex];
                s_hasBlended[otherIndex] = 1;
            }
            if (s_hasBlended[index] != 0) {
                value = &s_blendedMatrices[index];
            } else {
                value = &s_matrices[i];
            }
            MotionBlend *blend = MOTION_POINTER(MotionBlend, data, index * 2 + 1);
            if (blend->flags & MOTION_BLEND_ACTIVE) {
                if (i == 0) {
                    previous = &s_matrices[4];
                }
                MotionBlendMatrixRotation(destination, value, previous, s_ratios[index]);
            } else {
                *destination = *value;
            }
        }
    } while (pending);
    g_motionMatrixStack->Pop();
    MotionMatrixCopyUpper3x3(0, &result);
}

void MotionStepBlendMatrixDynamicScale(void *data) {
    int i;
    int j;
    int index;
    int otherIndex;
    int pending;
    MotionPlayerList *players = *(MotionPlayerList **)data;
    data = (MotionPlayerList **)data + 1;
    MotionTransformState *state = *(MotionTransformState **)data;
    data = (MotionTransformState **)data + 1;
    Vector3 result;

    result.x = result.y = result.z = 1.0f;
    for (i = 0; i < players->count; i++) {
        index = players->listedIndices[i];
        if (index == -1) {
            break;
        }
        s_isDone[index] = 0;
        s_hasBlended[index] = 0;
    }
    do {
        for (i = 0, pending = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (pending && players->blendTargets[index] == -1) {
                s_isWaiting[index] = 1;
                continue;
            }
            for (j = i + 1, s_isWaiting[index] = 0; j < players->count; j++) {
                otherIndex = players->listedIndices[j];
                if (otherIndex == -1) {
                    break;
                }
                if (s_isDone[otherIndex] != 0) {
                    continue;
                }
                if (players->blendTargets[otherIndex] == index) {
                    s_isWaiting[index] = 1;
                    pending = 1;
                    break;
                }
            }
        }
        for (i = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (s_isDone[index] != 0) {
                continue;
            }
            Vector3 *source = MOTION_POINTER(Vector3, data, index * 2);
            if (s_isWaiting[index] != 0) {
                if (s_hasBlended[index] == 0) {
                    s_blendedVectors[index] = *source;
                    s_hasBlended[index] = 1;
                }
                continue;
            }
            s_isDone[index] = 1;
            Vector3 *value;
            Vector3 *destination;
            Vector3 *previous;
            otherIndex = players->blendTargets[index];
            if (otherIndex == -1) {
                destination = previous = &result;
            } else {
                destination = previous = &s_blendedVectors[otherIndex];
                s_hasBlended[otherIndex] = 1;
            }
            if (s_hasBlended[index] != 0) {
                value = &s_blendedVectors[index];
            } else {
                value = source;
            }
            MotionBlend *blend = MOTION_POINTER(MotionBlend, data, index * 2 + 1);
            if (blend->flags & MOTION_BLEND_ACTIVE) {
                if (i == 0) {
                    MotionMatrixGetScale(&result, &state->matrix);
                    previous = &result;
                }
                InterpolateVector(destination, value, previous, s_ratios[index]);
            } else {
                *destination = *value;
            }
        }
    } while (pending);
    if (result.x != 1.0f || result.y != 1.0f || result.z != 1.0f) {
        g_motionMatrixStack->Push();
        for (i = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            *g_motionMatrixStack->GetTop() = s_matrices[i];
            g_motionMatrixStack->GetTop()->Scale(result);
            s_matrices[i] = *g_motionMatrixStack->GetTop();
        }
        g_motionMatrixStack->Pop();
        g_motionMatrixStack->GetTop()->Scale(result);
    }
}

void MotionStepBlendMatrixDynamicPreScale(void *data) {
    int i;
    int j;
    int index;
    int otherIndex;
    int pending;
    MotionPlayerList *players = *(MotionPlayerList **)data;
    data = (MotionPlayerList **)data + 1;
    MotionTransformState *state = *(MotionTransformState **)data;
    data = (MotionTransformState **)data + 1;
    Vector3 result;

    result.x = result.y = result.z = 1.0f;
    for (i = 0; i < players->count; i++) {
        index = players->listedIndices[i];
        if (index == -1) {
            break;
        }
        s_isDone[index] = 0;
        s_hasBlended[index] = 0;
    }
    do {
        for (i = 0, pending = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (pending && players->blendTargets[index] == -1) {
                s_isWaiting[index] = 1;
                continue;
            }
            for (j = i + 1, s_isWaiting[index] = 0; j < players->count; j++) {
                otherIndex = players->listedIndices[j];
                if (otherIndex == -1) {
                    break;
                }
                if (s_isDone[otherIndex] != 0) {
                    continue;
                }
                if (players->blendTargets[otherIndex] == index) {
                    s_isWaiting[index] = 1;
                    pending = 1;
                    break;
                }
            }
        }
        for (i = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (s_isDone[index] != 0) {
                continue;
            }
            Vector3 *source = MOTION_POINTER(Vector3, data, index * 2);
            if (s_isWaiting[index] != 0) {
                if (s_hasBlended[index] == 0) {
                    s_blendedVectors[index] = *source;
                    s_hasBlended[index] = 1;
                }
                continue;
            }
            s_isDone[index] = 1;
            Vector3 *value;
            Vector3 *destination;
            Vector3 *previous;
            otherIndex = players->blendTargets[index];
            if (otherIndex == -1) {
                destination = previous = &result;
            } else {
                destination = previous = &s_blendedVectors[otherIndex];
                s_hasBlended[otherIndex] = 1;
            }
            if (s_hasBlended[index] != 0) {
                value = &s_blendedVectors[index];
            } else {
                value = source;
            }
            MotionBlend *blend = MOTION_POINTER(MotionBlend, data, index * 2 + 1);
            if (blend->flags & MOTION_BLEND_ACTIVE) {
                if (i == 0) {
                    previous = &state->scale.value;
                }
                InterpolateVector(destination, value, previous, s_ratios[index]);
            } else {
                *destination = *value;
            }
        }
    } while (pending);
    if (result.x != 1.0f || result.y != 1.0f || result.z != 1.0f) {
        g_motionMatrixStack->Push();
        for (i = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            *g_motionMatrixStack->GetTop() = s_matrices[i];
            g_motionMatrixStack->GetTop()->Scale(result);
            s_matrices[i] = *g_motionMatrixStack->GetTop();
        }
        g_motionMatrixStack->Pop();
        g_motionMatrixStack->GetTop()->Scale(result);
    }
}

void MotionStepBlendStaticTranslate(void *data) {
    MotionStaticStepData *step = (MotionStaticStepData *)data;

    g_motionMatrixStack->GetTop()->Translate(*step->value);
}

/* The same as MotionStepSingleStaticRotate: rotates the matrix on top of the matrix stack by the
 * three angles of a vector, each truncated to whole angle units. */
void MotionStepBlendStaticRotate(void *data) {
    MotionStaticStepData *step = (MotionStaticStepData *)data;
    const Vector3 *rotation = step->value;
    MotionAngles units;
    units.x = MOTION_RADIANS_TO_UNITS(rotation->x);
    units.y = MOTION_RADIANS_TO_UNITS(rotation->y);
    units.z = MOTION_RADIANS_TO_UNITS(rotation->z);

    if (units.z != 0) {
        g_motionMatrixStack->GetTop()->RotateZ(MOTION_UNITS_TO_RADIANS(units.z));
    }
    if (units.y != 0) {
        g_motionMatrixStack->GetTop()->RotateY(MOTION_UNITS_TO_RADIANS(units.y));
    }
    if (units.x != 0) {
        g_motionMatrixStack->GetTop()->RotateX(MOTION_UNITS_TO_RADIANS(units.x));
    }
}

void MotionStepBlendStaticScale(void *data) {
    MotionStaticStepData *step = (MotionStaticStepData *)data;

    if (step->value->x != 1.0f || step->value->y != 1.0f || step->value->z != 1.0f) {
        g_motionMatrixStack->GetTop()->Scale(*step->value);
    }
}

void MotionStepBlendDynamicTranslate(void *data) {
    int i;
    int j;
    int index;
    int otherIndex;
    int pending;
    MotionPlayerList *players = *(MotionPlayerList **)data;
    data = (MotionPlayerList **)data + 1;
    MotionTransformState *state = *(MotionTransformState **)data;
    data = (MotionTransformState **)data + 1;
    Vector3 result;
    Vector3 translation;

#ifndef SHADOW_MATCHING
    /* See MotionStepBlendDynamicRotate. */
    result.x = result.y = result.z = 0.0f;
#endif

    for (i = 0; i < players->count; i++) {
        index = players->listedIndices[i];
        if (index == -1) {
            break;
        }
        s_isDone[index] = 0;
        s_hasBlended[index] = 0;
    }
    do {
        for (i = 0, pending = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (pending && players->blendTargets[index] == -1) {
                s_isWaiting[index] = 1;
                continue;
            }
            for (j = i + 1, s_isWaiting[index] = 0; j < players->count; j++) {
                otherIndex = players->listedIndices[j];
                if (otherIndex == -1) {
                    break;
                }
                if (s_isDone[otherIndex] != 0) {
                    continue;
                }
                if (players->blendTargets[otherIndex] == index) {
                    s_isWaiting[index] = 1;
                    pending = 1;
                    break;
                }
            }
        }
        for (i = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (s_isDone[index] != 0) {
                continue;
            }
            Vector3 *source = MOTION_POINTER(Vector3, data, index * 2);
            if (s_isWaiting[index] != 0) {
                if (s_hasBlended[index] == 0) {
                    s_blendedVectors[index] = *source;
                    s_hasBlended[index] = 1;
                }
                continue;
            }
            s_isDone[index] = 1;
            Vector3 *value;
            Vector3 *destination;
            Vector3 *previous;
            otherIndex = players->blendTargets[index];
            if (otherIndex == -1) {
                destination = previous = &result;
            } else {
                destination = previous = &s_blendedVectors[otherIndex];
                s_hasBlended[otherIndex] = 1;
            }
            if (s_hasBlended[index] != 0) {
                value = &s_blendedVectors[index];
            } else {
                value = source;
            }
            MotionBlend *blend = MOTION_POINTER(MotionBlend, data, index * 2 + 1);
            if (blend->flags & MOTION_BLEND_ACTIVE) {
                if (i == 0) {
                    translation.x = state->matrix.values[0][3];
                    translation.y = state->matrix.values[1][3];
                    translation.z = state->matrix.values[2][3];
                    previous = &translation;
                }
                InterpolateVector(destination, value, previous, s_ratios[index]);
            } else {
                *destination = *value;
            }
        }
    } while (pending);
    g_motionMatrixStack->GetTop()->Translate(result);
}

void MotionStepBlendDynamicRotate(void *data) {
    int i;
    int j;
    int index;
    int otherIndex;
    int pending;
    MotionPlayerList *players = *(MotionPlayerList **)data;
    data = (MotionPlayerList **)data + 1;
    MotionTransformState *state = *(MotionTransformState **)data;
    data = (MotionTransformState **)data + 1;
    Matrix34 current;
    Matrix34 result;

    //! @bug The original uses result unset when every listed player has a blend target (or none is
    //! listed), and when the first one has and a later one is blended into result. Portable builds
    //! start with the value that leaves the matrix on the stack unchanged. The same holds
    //! for MotionStepBlendDynamicTranslate, MotionStepBlendMatrixDynamicRotate and
    //! MotionStepBlendMatrixDynamicTranslate.
#ifndef SHADOW_MATCHING
    result.SetIdentity();
#endif

    for (i = 0; i < players->count; i++) {
        index = players->listedIndices[i];
        if (index == -1) {
            break;
        }
        s_isDone[index] = 0;
        s_hasBlended[index] = 0;
    }
    g_motionMatrixStack->Push();
    do {
        for (i = 0, pending = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (pending && players->blendTargets[index] == -1) {
                s_isWaiting[index] = 1;
                continue;
            }
            for (j = i + 1, s_isWaiting[index] = 0; j < players->count; j++) {
                otherIndex = players->listedIndices[j];
                if (otherIndex == -1) {
                    break;
                }
                if (s_isDone[otherIndex] != 0) {
                    continue;
                }
                if (players->blendTargets[otherIndex] == index) {
                    s_isWaiting[index] = 1;
                    pending = 1;
                    break;
                }
            }
        }
        for (i = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (s_isDone[index] != 0) {
                continue;
            }
            Vector3 *rotation = MOTION_POINTER(Vector3, data, index * 2);
            MotionAngles units;
            units.x = MOTION_RADIANS_TO_UNITS(rotation->x);
            units.y = MOTION_RADIANS_TO_UNITS(rotation->y);
            units.z = MOTION_RADIANS_TO_UNITS(rotation->z);
            if (s_isWaiting[index] != 0) {
                if (s_hasBlended[index] == 0) {
                    g_motionMatrixStack->GetTop()->SetIdentity();
                    if (units.z != 0) {
                        g_motionMatrixStack->GetTop()->RotateZ(MOTION_UNITS_TO_RADIANS(units.z));
                    }
                    if (units.y != 0) {
                        g_motionMatrixStack->GetTop()->RotateY(MOTION_UNITS_TO_RADIANS(units.y));
                    }
                    if (units.x != 0) {
                        g_motionMatrixStack->GetTop()->RotateX(MOTION_UNITS_TO_RADIANS(units.x));
                    }
                    s_blendedMatrices[index] = *g_motionMatrixStack->GetTop();
                    s_hasBlended[index] = 1;
                }
                continue;
            }
            s_isDone[index] = 1;
            Matrix34 *value;
            Matrix34 *destination;
            Matrix34 *previous;
            otherIndex = players->blendTargets[index];
            if (otherIndex == -1) {
                destination = previous = &result;
            } else {
                destination = previous = &s_blendedMatrices[otherIndex];
                s_hasBlended[otherIndex] = 1;
            }
            if (s_hasBlended[index] != 0) {
                value = &s_blendedMatrices[index];
            } else {
                g_motionMatrixStack->GetTop()->SetIdentity();
                if (units.z != 0) {
                    g_motionMatrixStack->GetTop()->RotateZ(MOTION_UNITS_TO_RADIANS(units.z));
                }
                if (units.y != 0) {
                    g_motionMatrixStack->GetTop()->RotateY(MOTION_UNITS_TO_RADIANS(units.y));
                }
                if (units.x != 0) {
                    g_motionMatrixStack->GetTop()->RotateX(MOTION_UNITS_TO_RADIANS(units.x));
                }
                current = *g_motionMatrixStack->GetTop();
                value = &current;
            }
            MotionBlend *blend = MOTION_POINTER(MotionBlend, data, index * 2 + 1);
            if (blend->flags & MOTION_BLEND_ACTIVE) {
                if (i == 0) {
                    MotionMatrixNormalizeAxes(previous, &state->matrix);
                }
                MotionBlendMatrixRotation(destination, value, previous, s_ratios[index]);
            } else {
                *destination = *value;
            }
        }
    } while (pending);
    g_motionMatrixStack->Pop();
    g_motionMatrixStack->GetTop()->Multiply(result);
}

void MotionStepBlendDynamicScale(void *data) {
    int i;
    int j;
    int index;
    int otherIndex;
    int pending;
    MotionPlayerList *players = *(MotionPlayerList **)data;
    data = (MotionPlayerList **)data + 1;
    MotionTransformState *state = *(MotionTransformState **)data;
    data = (MotionTransformState **)data + 1;
    Vector3 result;

    result.x = result.y = result.z = 1.0f;
    for (i = 0; i < players->count; i++) {
        index = players->listedIndices[i];
        if (index == -1) {
            break;
        }
        s_isDone[index] = 0;
        s_hasBlended[index] = 0;
    }
    do {
        for (i = 0, pending = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (pending && players->blendTargets[index] == -1) {
                s_isWaiting[index] = 1;
                continue;
            }
            for (j = i + 1, s_isWaiting[index] = 0; j < players->count; j++) {
                otherIndex = players->listedIndices[j];
                if (otherIndex == -1) {
                    break;
                }
                if (s_isDone[otherIndex] != 0) {
                    continue;
                }
                if (players->blendTargets[otherIndex] == index) {
                    s_isWaiting[index] = 1;
                    pending = 1;
                    break;
                }
            }
        }
        for (i = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (s_isDone[index] != 0) {
                continue;
            }
            Vector3 *source = MOTION_POINTER(Vector3, data, index * 2);
            if (s_isWaiting[index] != 0) {
                if (s_hasBlended[index] == 0) {
                    s_blendedVectors[index] = *source;
                    s_hasBlended[index] = 1;
                }
                continue;
            }
            s_isDone[index] = 1;
            Vector3 *value;
            Vector3 *destination;
            Vector3 *previous;
            otherIndex = players->blendTargets[index];
            if (otherIndex == -1) {
                destination = previous = &result;
            } else {
                destination = previous = &s_blendedVectors[otherIndex];
                s_hasBlended[otherIndex] = 1;
            }
            if (s_hasBlended[index] != 0) {
                value = &s_blendedVectors[index];
            } else {
                value = source;
            }
            MotionBlend *blend = MOTION_POINTER(MotionBlend, data, index * 2 + 1);
            if (blend->flags & MOTION_BLEND_ACTIVE) {
                if (i == 0) {
                    MotionMatrixGetScale(&result, &state->matrix);
                    previous = &result;
                }
                InterpolateVector(destination, value, previous, s_ratios[index]);
            } else {
                *destination = *value;
            }
        }
    } while (pending);
    if (result.x != 1.0f || result.y != 1.0f || result.z != 1.0f) {
        g_motionMatrixStack->GetTop()->Scale(result);
    }
}

void MotionStepBlendDynamicPreScale(void *data) {
    int i;
    int j;
    int index;
    int otherIndex;
    int pending;
    MotionPlayerList *players = *(MotionPlayerList **)data;
    data = (MotionPlayerList **)data + 1;
    MotionTransformState *state = *(MotionTransformState **)data;
    data = (MotionTransformState **)data + 1;
    Vector3 result;

    result.x = result.y = result.z = 1.0f;
    for (i = 0; i < players->count; i++) {
        index = players->listedIndices[i];
        if (index == -1) {
            break;
        }
        s_isDone[index] = 0;
        s_hasBlended[index] = 0;
    }
    do {
        for (i = 0, pending = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (pending && players->blendTargets[index] == -1) {
                s_isWaiting[index] = 1;
                continue;
            }
            for (j = i + 1, s_isWaiting[index] = 0; j < players->count; j++) {
                otherIndex = players->listedIndices[j];
                if (otherIndex == -1) {
                    break;
                }
                if (s_isDone[otherIndex] != 0) {
                    continue;
                }
                if (players->blendTargets[otherIndex] == index) {
                    s_isWaiting[index] = 1;
                    pending = 1;
                    break;
                }
            }
        }
        for (i = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            if (s_isDone[index] != 0) {
                continue;
            }
            Vector3 *source = MOTION_POINTER(Vector3, data, index * 2);
            if (s_isWaiting[index] != 0) {
                if (s_hasBlended[index] == 0) {
                    s_blendedVectors[index] = *source;
                    s_hasBlended[index] = 1;
                }
                continue;
            }
            s_isDone[index] = 1;
            Vector3 *value;
            Vector3 *destination;
            Vector3 *previous;
            otherIndex = players->blendTargets[index];
            if (otherIndex == -1) {
                destination = previous = &result;
            } else {
                destination = previous = &s_blendedVectors[otherIndex];
                s_hasBlended[otherIndex] = 1;
            }
            if (s_hasBlended[index] != 0) {
                value = &s_blendedVectors[index];
            } else {
                value = source;
            }
            MotionBlend *blend = MOTION_POINTER(MotionBlend, data, index * 2 + 1);
            if (blend->flags & MOTION_BLEND_ACTIVE) {
                if (i == 0) {
                    previous = &state->scale.value;
                }
                InterpolateVector(destination, value, previous, s_ratios[index]);
            } else {
                *destination = *value;
            }
        }
    } while (pending);
    if (result.x != 1.0f || result.y != 1.0f || result.z != 1.0f) {
        g_motionMatrixStack->GetTop()->Scale(result);
    }
}

MotionNode *MotionFindNode(MotionNode *node, unsigned int nodeId) {
    MotionNode *found;

    if (nodeId == node->definition->id) {
        return node;
    }
    if (node->child != 0) {
        found = MotionFindNode(node->child, nodeId);
        if (found != 0) {
            return found;
        }
    }
    if (node->sibling != 0) {
        found = MotionFindNode(node->sibling, nodeId);
        if (found != 0) {
            return found;
        }
    }
    return 0;
}

/* The player of an id, or null when the id names no player or the player is not active (name
 * inferred; 0x1800C0 in the PS2 release, which has the lookup of FindPlayer written out too). */
static MotionPlayer *FindActivePlayer(_stMtnPlayWork *control, int id) {
    int index = control->playerList.playerIndexOfId[id];
    MotionPlayer *player;

    if (index == -1) {
        return 0;
    }
    player = &control->players[index];
    if (player->flags & MOTION_PLAYER_ACTIVE) {
        return player;
    }
    return 0;
}

/* The player of an id, or null when the id names no player (name inferred; 0x180120 in the PS2
 * release). */
static MotionPlayer *FindPlayer(_stMtnPlayWork *control, int id) {
    int index = control->playerList.playerIndexOfId[id];

    if (index == -1) {
        return 0;
    }
    return &control->players[index];
}

MotionTransform *MotionFindNodeTransform(const MotionNode *node, unsigned int nodeId) {
    MotionTransform *transform;

    if (nodeId == node->definition->id) {
        return node->transform;
    }
    if (node->child != 0) {
        transform = MotionFindNodeTransform(node->child, nodeId);
        if (transform != 0) {
            return transform;
        }
    }
    if (node->sibling != 0) {
        transform = MotionFindNodeTransform(node->sibling, nodeId);
        if (transform != 0) {
            return transform;
        }
    }
    return 0;
}

int MotionSetNodeCallback(MotionNode *node, unsigned int nodeId, MotionNodeCallback callback,
                          void *argument) {
    if (nodeId == node->definition->id) {
        node->callback = callback;
        node->callbackArgument = argument;
        return 1;
    }
    if (node->child != 0) {
        if (MotionSetNodeCallback(node->child, nodeId, callback, argument)) {
            return 1;
        }
    }
    if (node->sibling != 0) {
        if (MotionSetNodeCallback(node->sibling, nodeId, callback, argument)) {
            return 1;
        }
    }
    return 0;
}

int MotionRequestNodeBlendRatio(const MotionNode *node, int playerIndex, unsigned int nodeId,
                                float factor, float offset) {
    if (nodeId == node->definition->id) {
        node->entries[playerIndex].requestedRatioFactor = factor;
        node->entries[playerIndex].requestedRatioOffset = offset;
        node->entries[playerIndex].isRatioRequested = 1;
        return 1;
    }
    if (node->child != 0) {
        if (MotionRequestNodeBlendRatio(node->child, playerIndex, nodeId, factor, offset)) {
            return 1;
        }
    }
    if (node->sibling != 0) {
        if (MotionRequestNodeBlendRatio(node->sibling, playerIndex, nodeId, factor, offset)) {
            return 1;
        }
    }
    return 0;
}

/* Where a player's entry has a request for its ratio, puts the requested factor and offset to use,
 * in every node of the tree below (and including) a node. */
void MotionApplyNodeBlendRatios(const MotionNode *node, int playerIndex) {
    if (node->entries[playerIndex].isRatioRequested != 0) {
        node->entries[playerIndex].isRatioChanged = 1;
        node->entries[playerIndex].ratioFactor = node->entries[playerIndex].requestedRatioFactor;
        node->entries[playerIndex].ratioOffset = node->entries[playerIndex].requestedRatioOffset;
    }
    if (node->child != 0) {
        MotionApplyNodeBlendRatios(node->child, playerIndex);
    }
    if (node->sibling != 0) {
        MotionApplyNodeBlendRatios(node->sibling, playerIndex);
    }
}

/* Resets only the requests of the entries (see MotionResetNodeBlendRatios). */
void MotionResetRequestedNodeBlendRatios(const MotionNode *node, int playerIndex) {
    node->entries[playerIndex].isRatioRequested = 0;
    node->entries[playerIndex].requestedRatioFactor = 1.0f;
    node->entries[playerIndex].requestedRatioOffset = 0.0f;
    if (node->child != 0) {
        MotionResetRequestedNodeBlendRatios(node->child, playerIndex);
    }
    if (node->sibling != 0) {
        MotionResetRequestedNodeBlendRatios(node->sibling, playerIndex);
    }
}

/* Resets the entries of a player in every node of the tree below (and including) a node. */
void MotionResetNodeBlendRatios(const MotionNode *node, int playerIndex) {
    node->entries[playerIndex].isRatioChanged = 0;
    node->entries[playerIndex].isRatioRequested = 0;
    node->entries[playerIndex].ratioFactor = 1.0f;
    node->entries[playerIndex].ratioOffset = 0.0f;
    node->entries[playerIndex].requestedRatioFactor = 1.0f;
    node->entries[playerIndex].requestedRatioOffset = 0.0f;
    if (node->child != 0) {
        MotionResetNodeBlendRatios(node->child, playerIndex);
    }
    if (node->sibling != 0) {
        MotionResetNodeBlendRatios(node->sibling, playerIndex);
    }
}

/* Adds up the sizes of the tree that MotionCreatePlayWorkFromBones builds (with MotionInitNodes)
 * from the bone nodes below (and including) a node (behaviour inferred): the bytes of the track
 * nodes with their data, the bytes of the nodes with their steps, and the number of nodes that get
 * a transform. In MotionInitNodes a node takes 0x34 bytes and each step an 8-byte header (callback
 * and link) and its data: two words and an 8-byte track for each player for a step with tracks
 * (three more words for the translation step of a node of the type 4), one word for a step without.
 * The first 0x3C bytes are the node and the header of the step of BONE_CURVES_PARENT_SCALE, which
 * are counted even without that step. Nodes of the types 3 and 4 always get a transform. */
void MotionCalcTreeSizes(int *trackBytes, int *nodeBytes, int *transformCount, int playerCount,
                         BoneNode *node) {
    int bytes;
    int tracks = 0;

    bytes = 0x3C;
    if (node->curveFlags & BONE_CURVES_PARENT_SCALE) {
        bytes += (playerCount * 2 + 2) * 4;
        tracks = sizeof(MotionTrackNode) + sizeof(MotionScaleTrack);
    }
    bytes += 8;
    if (node->curveFlags & BONE_CURVES_TRANSLATION) {
        tracks += sizeof(MotionTrackNode) + sizeof(MotionTranslationTrack);
        if (node->type == 4) {
            bytes += (playerCount * 2 + 5) * 4;
        } else {
            bytes += (playerCount * 2 + 2) * 4;
        }
    } else {
        bytes += 4;
    }
    bytes += 8;
    if ((node->curveFlags & BONE_CURVES_QUATERNION) || (node->curveFlags & BONE_CURVES_ROTATION)) {
        tracks += sizeof(MotionTrackNode) + sizeof(MotionRotationTrack);
        bytes += (playerCount * 2 + 2) * 4;
    } else {
        bytes += 4;
    }
    bytes += 8;
    if (node->curveFlags & BONE_CURVES_SCALE) {
        tracks += sizeof(MotionTrackNode) + sizeof(MotionScaleTrack);
        bytes += (playerCount * 2 + 2) * 4;
    } else {
        bytes += 4;
    }

    switch (node->type) {
    case 3:
    case 4:
        (*transformCount)++;
        break;
    default:
        if (node->curveFlags != 0 || (node->field_0x08 & 0x4)) {
            (*transformCount)++;
        }
        break;
    }
    *trackBytes += tracks;
    *nodeBytes += bytes;

    if (node->child.node != 0) {
        MotionCalcTreeSizes(trackBytes, nodeBytes, transformCount, playerCount, node->child.node);
    }
    if (node->sibling.node != 0) {
        MotionCalcTreeSizes(trackBytes, nodeBytes, transformCount, playerCount, node->sibling.node);
    }
}

void MotionInitTracks(MotionTrackNode **next, MotionTrackNode **last, BoneNode *node) {
    if (node->curveFlags & BONE_CURVES_PARENT_SCALE) {
        (*next)->evaluate = MotionEvalInverseScaleTrack;
        MotionTrackNode *nextTrack = (MotionTrackNode *)((MotionScaleTrackStorage *)*next + 1);
        (*next)->next = 0;
        if (*last != 0) {
            (*last)->next = *next;
        }
        *last = *next;
        *next = nextTrack;
    }
    if (node->curveFlags & BONE_CURVES_TRANSLATION) {
        (*next)->evaluate = MotionEvalTranslationTrack;
        (*next)->mirror = MotionMirrorTranslationTrack;
        (*next)->next = 0;
        MotionTrackNode *nextTrack =
            (MotionTrackNode *)((MotionTranslationTrackStorage *)*next + 1);
        ((MotionTranslationTrackStorage *)*next)->data.definition = node;
        if (*last != 0) {
            (*last)->next = *next;
        }
        *last = *next;
        *next = nextTrack;
    }
    if (node->curveFlags & BONE_CURVES_QUATERNION) {
        (*next)->evaluate = MotionEvalEmptyTrack;
        (*next)->mirror = MotionMirrorEmptyTrack;
        (*next)->next = 0;
        MotionTrackNode *nextTrack = (MotionTrackNode *)((MotionRotationTrackStorage *)*next + 1);
        ((MotionRotationTrackStorage *)*next)->data.definition = node;
        if (*last != 0) {
            (*last)->next = *next;
        }
        *last = *next;
        *next = nextTrack;
    } else if (node->curveFlags & BONE_CURVES_ROTATION) {
        (*next)->evaluate = MotionEvalRotationTrack;
        (*next)->mirror = MotionMirrorRotationTrack;
        (*next)->next = 0;
        MotionTrackNode *nextTrack = (MotionTrackNode *)((MotionRotationTrackStorage *)*next + 1);
        ((MotionRotationTrackStorage *)*next)->data.definition = node;
        if (*last != 0) {
            (*last)->next = *next;
        }
        *last = *next;
        *next = nextTrack;
    }
    if (node->curveFlags & BONE_CURVES_SCALE) {
        (*next)->evaluate = MotionEvalScaleTrack;
        (*next)->next = 0;
        MotionTrackNode *nextTrack = (MotionTrackNode *)((MotionScaleTrackStorage *)*next + 1);
        if (*last != 0) {
            (*last)->next = *next;
        }
        *last = *next;
        *next = nextTrack;
    }
    if (node->child.node != 0) {
        MotionInitTracks(next, last, node->child.node);
    }
    if (node->sibling.node != 0) {
        MotionInitTracks(next, last, node->sibling.node);
    }
}

BoneNode *MotionFindBoneNodeAndTrack(BoneNode *node, MotionTrackNode **track, unsigned int id) {
    if (id == node->id) {
        return node;
    }
    if (node->curveFlags & BONE_CURVES_PARENT_SCALE) {
        *track = (*track)->next;
    }
    if (node->curveFlags & BONE_CURVES_TRANSLATION) {
        *track = (*track)->next;
    }
    if (node->curveFlags & BONE_CURVES_QUATERNION) {
        *track = (*track)->next;
    } else if (node->curveFlags & BONE_CURVES_ROTATION) {
        *track = (*track)->next;
    }
    if (node->curveFlags & BONE_CURVES_SCALE) {
        *track = (*track)->next;
    }
    if (node->child.node != 0) {
        BoneNode *result = MotionFindBoneNodeAndTrack(node->child.node, track, id);
        if (result != 0) {
            return result;
        }
    }
    if (node->sibling.node != 0) {
        BoneNode *result = MotionFindBoneNodeAndTrack(node->sibling.node, track, id);
        if (result != 0) {
            return result;
        }
    }
    return 0;
}

void MotionLinkMirrorTracks(BoneNode *node, BoneNode *root, MotionTrackNode **track,
                            MotionTrackNode *firstTrack) {
    if (node->mirrorFlags & BONE_MIRROR_PAIR) {
        char name[sizeof(node->name)];
        strcpy(name, node->name);
        /* Flagged names must be terminated and contain "_l". Replace only the first marker
         * so the rest of the node name survives the lookup. */
        char *marker = strstr(name, "_l");
        marker[1] = 'r';
        unsigned int id = BoneFindNodeIdByName(name);
        MotionTrackNode *mirrorTrack = firstTrack;
        BoneNode *mirror = MotionFindBoneNodeAndTrack(root, &mirrorTrack, id);
        if (mirror != 0) {
            if (node->curveFlags & BONE_CURVES_PARENT_SCALE) {
                *track = (*track)->next;
            }
            if (mirror->curveFlags & BONE_CURVES_PARENT_SCALE) {
                mirrorTrack = mirrorTrack->next;
            }
            if (node->curveFlags & BONE_CURVES_TRANSLATION) {
                MotionTranslationTrackStorage *storage = (MotionTranslationTrackStorage *)(*track);
                storage->data.mirrorDefinition = mirror;
                storage->data.mirrorTrackNode = mirrorTrack;
                (*track)->mirror = MotionSwapMirrorTranslationTrack;
                mirrorTrack->mirror = 0;
                if (mirror->curveFlags & BONE_CURVES_TRANSLATION) {
                    mirrorTrack = mirrorTrack->next;
                }
                *track = (*track)->next;
            } else if (mirror->curveFlags & BONE_CURVES_TRANSLATION) {
                mirrorTrack = mirrorTrack->next;
            }
            if ((node->curveFlags & BONE_CURVES_QUATERNION) ||
                (mirror->curveFlags & BONE_CURVES_QUATERNION)) {
                if (node->curveFlags & BONE_CURVES_QUATERNION) {
                    *track = (*track)->next;
                }
                if (mirror->curveFlags & BONE_CURVES_QUATERNION) {
                    mirrorTrack = mirrorTrack->next;
                }
            } else if (node->curveFlags & BONE_CURVES_ROTATION) {
                MotionRotationTrackStorage *storage = (MotionRotationTrackStorage *)(*track);
                storage->data.mirrorDefinition = mirror;
                storage->data.mirrorTrackNode = mirrorTrack;
                (*track)->mirror = MotionSwapMirrorRotationTrack;
                mirrorTrack->mirror = 0;
                if (mirror->curveFlags & BONE_CURVES_ROTATION) {
                    mirrorTrack = mirrorTrack->next;
                }
                *track = (*track)->next;
            } else if (mirror->curveFlags & BONE_CURVES_ROTATION) {
                mirrorTrack = mirrorTrack->next;
            }
            if (node->curveFlags & BONE_CURVES_SCALE) {
                *track = (*track)->next;
            }
            if (mirror->curveFlags & BONE_CURVES_SCALE) {
                mirrorTrack = mirrorTrack->next;
            }
        }
        /* Failed lookup leaves *track unchanged, including before recursion. */
    } else {
        if (node->curveFlags & BONE_CURVES_PARENT_SCALE) {
            *track = (*track)->next;
        }
        if (node->curveFlags & BONE_CURVES_TRANSLATION) {
            *track = (*track)->next;
        }
        if (node->curveFlags & BONE_CURVES_QUATERNION) {
            *track = (*track)->next;
        } else if (node->curveFlags & BONE_CURVES_ROTATION) {
            *track = (*track)->next;
        }
        if (node->curveFlags & BONE_CURVES_SCALE) {
            *track = (*track)->next;
        }
    }
    if (node->child.node != 0) {
        MotionLinkMirrorTracks(node->child.node, root, track, firstTrack);
    }
    if (node->sibling.node != 0) {
        MotionLinkMirrorTracks(node->sibling.node, root, track, firstTrack);
    }
}

/* Creates the tracks of a player for the tree below a node (name inferred; 0x180E30 in the PS2
 * release). */
static void CreateTracks(MotionTrackNode *tracks, BoneNode *root) {
    MotionTrackNode *last = 0;
    MotionTrackNode *first = tracks;

    if (tracks == 0) {
        return;
    }
    MotionInitTracks(&tracks, &last, root);
    tracks = first;
    MotionLinkMirrorTracks(root, root, &tracks, first);
}

void MotionInitNodes(_stMtnPlayWork *control, MotionNode **nextNode, MotionBlend *blends,
                     MotionNodeEntry **nextEntries, MotionTransform **nextTransform,
                     MotionTrackNode **tracks, BoneNode *definition) {
    MotionNode *node = *nextNode;
    int i;

    node->definition = definition;
    node->curveFlags = 0;
    node->blends = blends;
    node->entries = *nextEntries;
    /* The steps follow the node; work moves past everything that is stored for them. */
    void *work = node + 1;
    node->steps = (MotionNodeStep *)work;
    int playerCount = control->playerList.count;
    *nextEntries += playerCount;
    MotionTransformState *state;
    switch (definition->type) {
    case 3:
    case 4:
        node->transform = *nextTransform;
        state = &node->transform->state;
        (*nextTransform)++;
        break;
    default:
        if (definition->curveFlags != 0 || (definition->field_0x08 & 4)) {
            node->transform = *nextTransform;
            state = &node->transform->state;
            (*nextTransform)++;
        } else {
            node->transform = 0;
            state = 0;
        }
        break;
    }

    MotionNodeStep *step = node->steps;
    if (definition->curveFlags & BONE_CURVES_PARENT_SCALE) {
        node->curveFlags |= BONE_CURVES_PARENT_SCALE;
        step->data.playerList = &control->playerList;
        step->data.state = state;
        work = step->data.tracks;
        for (i = 0; i < playerCount; i++) {
            MotionStepTrack *stepTrack = (MotionStepTrack *)work;
            MotionScaleTrack *track = &((MotionScaleTrackStorage *)tracks[i])->data;
            tracks[i] = tracks[i]->next;
            stepTrack->data.scale = track;
            track->value.x = 1.0f;
            track->value.y = 1.0f;
            track->value.z = 1.0f;
            stepTrack->state = &blends[i];
            work = stepTrack + 1;
        }
        step->apply = MotionStepSingleDynamicScale;
        step->next = (MotionNodeStep *)work;
        step = step->next;
    }

    if (definition->curveFlags & BONE_CURVES_TRANSLATION) {
        node->curveFlags |= BONE_CURVES_TRANSLATION;
        step->data.playerList = &control->playerList;
        step->data.state = state;
        work = step->data.tracks;
        for (i = 0; i < playerCount; i++) {
            MotionStepTrack *stepTrack = (MotionStepTrack *)work;
            MotionTranslationTrack *track = &((MotionTranslationTrackStorage *)tracks[i])->data;
            tracks[i] = tracks[i]->next;
            stepTrack->data.translation = track;
            memcpy(&track->value, definition->translation, sizeof(Vector3));
            stepTrack->state = &blends[i];
            work = stepTrack + 1;
        }
        if (definition->type == 4) {
            MotionStepExtra *extra = (MotionStepExtra *)work;
            if (definition->child.node->type == 4) {
                extra->transform = *nextTransform;
                extra->childOffset = definition->child.node->translation;
                extra->grandchildOffset = definition->child.node->child.node->translation;
                work = extra + 1;
            } else {
                extra->transform = 0;
                extra->childOffset = definition->child.node->translation;
                extra->grandchildOffset = 0;
                work = extra + 1;
            }
        }
        if (definition->type != 4) {
            step->apply = MotionStepSingleDynamicTranslate;
        }
    } else {
        MotionStaticStep *staticStep = (MotionStaticStep *)step;
        staticStep->data.value = (const Vector3 *)definition->translation;
        work = staticStep + 1;
        if (definition->type != 4) {
            step->apply = MotionStepSingleStaticTranslate;
        }
    }
    step->next = (MotionNodeStep *)work;
    step = step->next;

    if ((definition->curveFlags & BONE_CURVES_QUATERNION) ||
        (definition->curveFlags & BONE_CURVES_ROTATION)) {
        if (definition->curveFlags & BONE_CURVES_QUATERNION) {
            node->curveFlags |= BONE_CURVES_QUATERNION;
        }
        if (definition->curveFlags & BONE_CURVES_ROTATION) {
            node->curveFlags |= BONE_CURVES_ROTATION;
        }
        step->data.playerList = &control->playerList;
        step->data.state = state;
        work = step->data.tracks;
        for (i = 0; i < playerCount; i++) {
            MotionStepTrack *stepTrack = (MotionStepTrack *)work;
            MotionRotationTrack *track = &((MotionRotationTrackStorage *)tracks[i])->data;
            tracks[i] = tracks[i]->next;
            stepTrack->data.rotation = track;
            memcpy(track, definition->rotation, sizeof(definition->rotation));
            stepTrack->state = &blends[i];
            work = stepTrack + 1;
        }
        step->apply = MotionStepSingleDynamicRotate;
    } else {
        MotionStaticStep *staticStep = (MotionStaticStep *)step;
        staticStep->data.value = (const Vector3 *)definition->rotation;
        work = staticStep + 1;
        switch (definition->rotationType) {
        case 0:
        default:
            step->apply = MotionStepSingleStaticRotate;
            break;
        case 6:
            step->apply = MotionStepEmpty;
            break;
        }
    }
    step->next = (MotionNodeStep *)work;
    step = step->next;

    if (definition->curveFlags & BONE_CURVES_SCALE) {
        node->curveFlags |= BONE_CURVES_SCALE;
        step->data.playerList = &control->playerList;
        step->data.state = state;
        work = step->data.tracks;
        for (i = 0; i < playerCount; i++) {
            MotionStepTrack *stepTrack = (MotionStepTrack *)work;
            MotionScaleTrack *track = &((MotionScaleTrackStorage *)tracks[i])->data;
            tracks[i] = tracks[i]->next;
            stepTrack->data.scale = track;
            memcpy(&track->value, definition->scale, sizeof(Vector3));
            stepTrack->state = &blends[i];
            work = stepTrack + 1;
        }
        step->apply = MotionStepSingleDynamicScale;
    } else {
        MotionStaticStep *staticStep = (MotionStaticStep *)step;
        staticStep->data.value = (const Vector3 *)definition->scale;
        work = staticStep + 1;
        step->apply = MotionStepSingleStaticScale;
    }
    step->next = 0;
    *nextNode = (MotionNode *)work;
    if (definition->child.node != 0) {
        node->child = *nextNode;
        MotionInitNodes(control, nextNode, blends, nextEntries, nextTransform, tracks,
                        definition->child.node);
    }
    if (definition->sibling.node != 0) {
        node->sibling = *nextNode;
        MotionInitNodes(control, nextNode, blends, nextEntries, nextTransform, tracks,
                        definition->sibling.node);
    }
}

/* Creates the nodes of a control for the tree below a node (name inferred; 0x181420 in the PS2
 * release). */
static void CreateNodes(_stMtnPlayWork *control, MotionBlend *blends, MotionNodeEntry *entries,
                        BoneNode *root) {
    MotionTransform *nextTransform = control->transforms;
    MotionNode *nextNode = control->rootNode;
    MotionTrackNode *tracks[4];

    for (int i = 0; i < control->playerList.count; i++) {
        tracks[i] = control->players[i].tracks;
    }
    MotionInitNodes(control, &nextNode, blends, &entries, &nextTransform, tracks, root);
}

_stMtnPlayWork *MotionCreatePlayWorkFromBones(BoneInfo *info, int playerCount) {
    int trackBytes = 0;
    int nodeBytes = 0;
    int transformCount = 0;
    BoneNode *root = (BoneNode *)(info + 1);
    int i;

    if (playerCount < 1) {
        playerCount = 1;
    } else if (playerCount > 4) {
        playerCount = 4;
    }
    MotionCalcTreeSizes(&trackBytes, &nodeBytes, &transformCount, playerCount, root);
    /* The original counts a MotionTransform as two matrices and a vector (0x8041B9F4 and
     * 0x8041B9F8). */
    unsigned int bytes = sizeof(_stMtnPlayWork) + transformCount * sizeof(Matrix34) * 2 +
                         transformCount * sizeof(MotionWorkVector) +
                         playerCount * sizeof(MotionPlayer) + trackBytes * playerCount +
                         playerCount * sizeof(int) * 2 + playerCount * sizeof(int) +
                         playerCount * sizeof(int) * 2 + playerCount * sizeof(MotionBlend) +
                         info->nodeCount * sizeof(MotionNodeEntry) * playerCount + nodeBytes;
    _stMtnPlayWork *control = (_stMtnPlayWork *)MotionCalloc(1, bytes);
    if (control == 0) {
        printf("Cannot get PlayWork.\n");
        return 0;
    }
    control->info = info;
    control->transformCount = transformCount;
    control->transforms = (MotionTransform *)(control + 1);
    control->players = (MotionPlayer *)(control->transforms + control->transformCount);
    void *work = control->players + playerCount;
    for (i = 0; i < playerCount; i++) {
        if (trackBytes != 0) {
            control->players[i].tracks = (MotionTrackNode *)work;
            work = (char *)work + trackBytes;
        } else {
            control->players[i].tracks = 0;
        }
    }
    control->playerList.count = playerCount;
    control->playerList.listedIndices = (int *)work;
    work = (char *)work + playerCount * sizeof(int) * 2;
    control->playerList.playerIndexOfId = (int *)work;
    work = (char *)work + playerCount * sizeof(int);
    control->playerList.blendTargets = (int *)work;
    work = (char *)work + playerCount * sizeof(int) * 2;
    for (i = 0; i < playerCount * 2; i++) {
        control->playerList.listedIndices[i] = -1;
        control->playerList.blendTargets[i] = -1;
    }
    for (i = 0; i < playerCount; i++) {
        control->playerList.playerIndexOfId[i] = -1;
    }
    control->playerList.listedIndices[0] = 0;
    control->playerList.playerIndexOfId[0] = 0;
    MotionBlend *blends = (MotionBlend *)work;
    for (i = 0; i < playerCount; i++) {
        control->players[i].blend = &blends[i];
        control->players[i].range.speed = 1.0f;
        control->players[i].requestedRange.speed = 1.0f;
        control->players[i].requestedRange.currentFrame = -1.0f;
        control->players[i].requestedRange.startFrame = -1.0f;
        control->players[i].requestedRange.endFrame = -1.0f;
    }
    work = (char *)work + playerCount * sizeof(MotionBlend);
    MotionNodeEntry *entries = (MotionNodeEntry *)work;
    work = (char *)work + info->nodeCount * sizeof(MotionNodeEntry) * playerCount;
    control->rootNode = (MotionNode *)work;
    for (i = 0; i < playerCount; i++) {
        CreateTracks(control->players[i].tracks, root);
    }
    CreateNodes(control, blends, entries, root);
    g_motionMatrixStack->Push();
    g_motionMatrixStack->GetTop()->SetIdentity();
    MotionTransform *transform = control->transforms;
    for (i = 0; i < control->transformCount; i++) {
        transform->matrix = *g_motionMatrixStack->GetTop();
        transform->state.matrix = *g_motionMatrixStack->GetTop();
        transform++;
    }
    control->matrix = *g_motionMatrixStack->GetTop();
    control->lastMatrix = *g_motionMatrixStack->GetTop();
    control->snapshotMatrix = *g_motionMatrixStack->GetTop();
    control->savedSnapshotMatrix = *g_motionMatrixStack->GetTop();
    for (i = 0; i < playerCount; i++) {
        control->players[i].savedMatrix = *g_motionMatrixStack->GetTop();
        control->players[i].matrix = *g_motionMatrixStack->GetTop();
        control->players[i].startMatrix = *g_motionMatrixStack->GetTop();
    }
    g_motionMatrixStack->Pop();
    for (i = 0; i < playerCount; i++) {
        MotionResetNodeBlendRatios(control->rootNode, i);
    }
    return control;
}

/* Looks up the bones of an id and passes them to MotionCreatePlayWorkFromBones, which reports
 * "Cannot get PlayWork.\n" (behaviour inferred); reports an error and returns null when there are
 * none or their bone type is not 0xFF. */
_stMtnPlayWork *stMtnCreatePlayWork(unsigned int id, int playerCount) {
    BoneInfo *info = BoneFindInfo(id);
    _stMtnPlayWork *control;
    int boneType;

    if (info == 0) {
        printf("Cannot find bone data.\n");
        return 0;
    }
    boneType = info->boneType;
    if (boneType != 0xFF) {
        printf("Illegal bonetype.\n");
        return 0;
    }
    control = MotionCreatePlayWorkFromBones(info, playerCount);
    return control;
}

/* Gives the motions of the active players back and frees a control. */
void stMtnDestroyPlayWork(_stMtnPlayWork *control) {
    int i;

    if (control != 0) {
        for (i = 0; i < control->playerList.count; i++) {
            int index = control->playerList.listedIndices[i];
            MotionPlayer *player;

            if (index == -1) {
                break;
            }
            player = &control->players[index];
            if (player->flags & MOTION_PLAYER_ACTIVE) {
                MotionResourceReleaseInstance(player->motionId);
            }
        }
        MotionFree(control);
    }
}

/* For the tracks of a player in the steps of every node of the tree below (and including) a node:
 * sets the vector of the track of BONE_CURVES_PARENT_SCALE to 1 and the vectors of the other tracks
 * to the translation, the rotation and the scale of the node's definition (all four values of the
 * rotation, the fourth into field_0x0C), and runs MotionKeyCursorClear on all their curves. */
void MotionResetPlayerTracks(MotionNode *node, int playerIndex) {
    MotionNodeStep *step = node->steps;
    MotionScaleTrack *scaleTrack;
    MotionTranslationTrack *translationTrack;
    MotionRotationTrack *rotationTrack;
    MotionStepTrack *track;

    if (node->curveFlags & BONE_CURVES_PARENT_SCALE) {
        track = step->data.tracks;
        track += playerIndex;
        scaleTrack = track->data.scale;
        scaleTrack->value.x = scaleTrack->value.y = scaleTrack->value.z = 1.0f;
        MotionKeyCursor *curves = scaleTrack->curves;
        MotionKeyCursorClear(&curves[0]);
        MotionKeyCursorClear(&curves[1]);
        MotionKeyCursorClear(&curves[2]);
        step = step->next;
    }
    if (node->curveFlags & BONE_CURVES_TRANSLATION) {
        track = step->data.tracks;
        track += playerIndex;
        translationTrack = track->data.translation;
        memcpy(&translationTrack->value, node->definition->translation, sizeof(Vector3));
        MotionKeyCursor *curves = translationTrack->curves;
        MotionKeyCursorClear(&curves[0]);
        MotionKeyCursorClear(&curves[1]);
        MotionKeyCursorClear(&curves[2]);
    }
    step = step->next;
    if (!(node->curveFlags & BONE_CURVES_QUATERNION) && (node->curveFlags & BONE_CURVES_ROTATION)) {
        track = step->data.tracks;
        track += playerIndex;
        rotationTrack = track->data.rotation;
        memcpy(rotationTrack, node->definition->rotation, sizeof(node->definition->rotation));
        MotionKeyCursor *curves = rotationTrack->curves;
        MotionKeyCursorClear(&curves[0]);
        MotionKeyCursorClear(&curves[1]);
        MotionKeyCursorClear(&curves[2]);
    }
    step = step->next;
    if (node->curveFlags & BONE_CURVES_SCALE) {
        track = step->data.tracks;
        track += playerIndex;
        scaleTrack = track->data.scale;
        memcpy(&scaleTrack->value, node->definition->scale, sizeof(Vector3));
        MotionKeyCursor *curves = scaleTrack->curves;
        MotionKeyCursorClear(&curves[0]);
        MotionKeyCursorClear(&curves[1]);
        MotionKeyCursorClear(&curves[2]);
    }
    if (node->child != 0) {
        MotionResetPlayerTracks(node->child, playerIndex);
    }
    if (node->sibling != 0) {
        MotionResetPlayerTracks(node->sibling, playerIndex);
    }
}

void MotionBindMotionCurves(_stMtnPlayWork *control, BoneNode *definition, int playerIndex,
                            unsigned short motionId, float scale) {
    MotionNode *node = MotionFindNode(control->rootNode, definition->id);
    MotionNodeStep *step = 0;
    MotionScaleTrack *scaleTrack;
    MotionTranslationTrack *translationTrack;
    MotionRotationTrack *rotationTrack;
    MotionStepTrack *track;
    MotionKeyCursor *curves;
    if (node != 0) {
        step = node->steps;
    }
    if (definition->curveFlags & BONE_CURVES_PARENT_SCALE) {
        if (node != 0 && (node->curveFlags & BONE_CURVES_PARENT_SCALE)) {
            track = step->data.tracks;
            track += playerIndex;
            scaleTrack = track->data.scale;
            curves = scaleTrack->curves;
            memcpy(&scaleTrack->value, node->definition->scale, sizeof(Vector3));
            MotionKeyCursorInit(&curves[0], MotionResourceNextBlock(motionId));
            motionId = 0;
            MotionKeyCursorInit(&curves[1], MotionResourceNextBlock(motionId));
            motionId = 0;
            MotionKeyCursorInit(&curves[2], MotionResourceNextBlock(motionId));
            motionId = 0;
            step = step->next;
        } else {
            MotionResourceNextBlock(motionId);
            motionId = 0;
            MotionResourceNextBlock(motionId);
            motionId = 0;
            MotionResourceNextBlock(motionId);
            motionId = 0;
        }
    }
    if (definition->curveFlags & BONE_CURVES_TRANSLATION) {
        if (node != 0 && (node->curveFlags & BONE_CURVES_TRANSLATION)) {
            track = step->data.tracks;
            track += playerIndex;
            translationTrack = track->data.translation;
            translationTrack->scale = scale;
            curves = translationTrack->curves;
            memcpy(&translationTrack->value, node->definition->translation, sizeof(Vector3));
            if (definition->curveFlags & BONE_CURVE_TRANSLATION_X) {
                MotionKeyCursorInit(&curves[0], MotionResourceNextBlock(motionId));
                motionId = 0;
            }
            if (definition->curveFlags & BONE_CURVE_TRANSLATION_Y) {
                MotionKeyCursorInit(&curves[1], MotionResourceNextBlock(motionId));
                motionId = 0;
            }
            if (definition->curveFlags & BONE_CURVE_TRANSLATION_Z) {
                MotionKeyCursorInit(&curves[2], MotionResourceNextBlock(motionId));
                motionId = 0;
            }
        } else {
            if (definition->curveFlags & BONE_CURVE_TRANSLATION_X) {
                MotionResourceNextBlock(motionId);
                motionId = 0;
            }
            if (definition->curveFlags & BONE_CURVE_TRANSLATION_Y) {
                MotionResourceNextBlock(motionId);
                motionId = 0;
            }
            if (definition->curveFlags & BONE_CURVE_TRANSLATION_Z) {
                MotionResourceNextBlock(motionId);
                motionId = 0;
            }
        }
    }
    if (step != 0) {
        step = step->next;
    }
    if (!(definition->curveFlags & BONE_CURVES_QUATERNION) &&
        (definition->curveFlags & BONE_CURVES_ROTATION)) {
        if (node != 0 && (node->curveFlags & BONE_CURVES_ROTATION)) {
            track = step->data.tracks;
            track += playerIndex;
            rotationTrack = track->data.rotation;
            curves = rotationTrack->curves;
            memcpy(rotationTrack, node->definition->rotation, sizeof(node->definition->rotation));
            if (definition->curveFlags & BONE_CURVE_ROTATION_X) {
                MotionKeyCursorInit(&curves[0], MotionResourceNextBlock(motionId));
                motionId = 0;
            }
            if (definition->curveFlags & BONE_CURVE_ROTATION_Y) {
                MotionKeyCursorInit(&curves[1], MotionResourceNextBlock(motionId));
                motionId = 0;
            }
            if (definition->curveFlags & BONE_CURVE_ROTATION_Z) {
                MotionKeyCursorInit(&curves[2], MotionResourceNextBlock(motionId));
                motionId = 0;
            }
        } else {
            if (definition->curveFlags & BONE_CURVE_ROTATION_X) {
                MotionResourceNextBlock(motionId);
                motionId = 0;
            }
            if (definition->curveFlags & BONE_CURVE_ROTATION_Y) {
                MotionResourceNextBlock(motionId);
                motionId = 0;
            }
            if (definition->curveFlags & BONE_CURVE_ROTATION_Z) {
                MotionResourceNextBlock(motionId);
                motionId = 0;
            }
        }
    }
    if (step != 0) {
        step = step->next;
    }
    if (definition->curveFlags & BONE_CURVES_SCALE) {
        if (node != 0 && (node->curveFlags & BONE_CURVES_SCALE)) {
            track = step->data.tracks;
            track += playerIndex;
            scaleTrack = track->data.scale;
            curves = scaleTrack->curves;
            memcpy(&scaleTrack->value, node->definition->scale, sizeof(Vector3));
            if (definition->curveFlags & BONE_CURVE_SCALE_X) {
                MotionKeyCursorInit(&curves[0], MotionResourceNextBlock(motionId));
                motionId = 0;
            }
            if (definition->curveFlags & BONE_CURVE_SCALE_Y) {
                MotionKeyCursorInit(&curves[1], MotionResourceNextBlock(motionId));
                motionId = 0;
            }
            if (definition->curveFlags & BONE_CURVE_SCALE_Z) {
                MotionKeyCursorInit(&curves[2], MotionResourceNextBlock(motionId));
                motionId = 0;
            }
        } else {
            if (definition->curveFlags & BONE_CURVE_SCALE_X) {
                MotionResourceNextBlock(motionId);
                motionId = 0;
            }
            if (definition->curveFlags & BONE_CURVE_SCALE_Y) {
                MotionResourceNextBlock(motionId);
                motionId = 0;
            }
            if (definition->curveFlags & BONE_CURVE_SCALE_Z) {
                MotionResourceNextBlock(motionId);
                motionId = 0;
            }
        }
    }
    if (definition->child.node != 0) {
        MotionBindMotionCurves(control, definition->child.node, playerIndex, motionId, scale);
    }
    if (definition->sibling.node != 0) {
        MotionBindMotionCurves(control, definition->sibling.node, playerIndex, motionId, scale);
    }
}

int MotionBindMotion(_stMtnPlayWork *control, int playerIndex, unsigned short motionId) {
    BoneInfo *info;
    BoneNode *root;
    unsigned int id;
    MotionRange *range = &control->players[playerIndex].range;
    float scale = -1.0f;

    MotionResetPlayerTracks(control->rootNode, playerIndex);
    if (!MotionResourceGetRange(range, motionId)) {
        control->players[playerIndex].firstFrame = 0.0f;
        control->players[playerIndex].lastFrame = 1.0f;
        return 0;
    }
    control->players[playerIndex].firstFrame = range->startFrame;
    control->players[playerIndex].lastFrame = range->endFrame;
    MotionPlaybackSetRange(range);
    id = MotionResourceGetEntryId(motionId);
    info = BoneFindInfo(id);
    if (info == 0) {
        return 0;
    }
    root = (BoneNode *)(info + 1);
    if (id != control->info->id && std::fabs(info->referenceLength) > MOTION_LIMIT_EPSILON &&
        std::fabs(control->info->referenceLength) > MOTION_LIMIT_EPSILON) {
        scale = control->info->referenceLength / info->referenceLength;
    }
    MotionBindMotionCurves(control, root, playerIndex, motionId, scale);
    return 1;
}

/* Runs MotionKeyCursorRewind on the curves whose position is set, of the tracks of a player in
 * the steps of a node. */
void MotionResetNodeCurves(MotionNode *node, int playerIndex) {
    MotionNodeStep *step = node->steps;
    MotionStepTrack *track;
    MotionKeyCursor *curves;

    if (node->curveFlags & BONE_CURVES_PARENT_SCALE) {
        track = step->data.tracks;
        track += playerIndex;
        curves = track->data.scale->curves;
        if (curves[0].position != 0) {
            MotionKeyCursorRewind(&curves[0]);
        }
        if (curves[1].position != 0) {
            MotionKeyCursorRewind(&curves[1]);
        }
        if (curves[2].position != 0) {
            MotionKeyCursorRewind(&curves[2]);
        }
        step = step->next;
    }
    if (node->curveFlags & BONE_CURVES_TRANSLATION) {
        track = step->data.tracks;
        track += playerIndex;
        curves = track->data.translation->curves;
        if (curves[0].position != 0) {
            MotionKeyCursorRewind(&curves[0]);
        }
        if (curves[1].position != 0) {
            MotionKeyCursorRewind(&curves[1]);
        }
        if (curves[2].position != 0) {
            MotionKeyCursorRewind(&curves[2]);
        }
    }
    step = step->next;
    if (!(node->curveFlags & BONE_CURVES_QUATERNION) && (node->curveFlags & BONE_CURVES_ROTATION)) {
        track = step->data.tracks;
        track += playerIndex;
        curves = track->data.rotation->curves;
        if (curves[0].position != 0) {
            MotionKeyCursorRewind(&curves[0]);
        }
        if (curves[1].position != 0) {
            MotionKeyCursorRewind(&curves[1]);
        }
        if (curves[2].position != 0) {
            MotionKeyCursorRewind(&curves[2]);
        }
    }
    step = step->next;
    if (node->curveFlags & BONE_CURVES_SCALE) {
        track = step->data.tracks;
        track += playerIndex;
        curves = track->data.scale->curves;
        if (curves[0].position != 0) {
            MotionKeyCursorRewind(&curves[0]);
        }
        if (curves[1].position != 0) {
            MotionKeyCursorRewind(&curves[1]);
        }
        if (curves[2].position != 0) {
            MotionKeyCursorRewind(&curves[2]);
        }
    }
}

/* Runs MotionResetNodeCurves for every node of the tree below (and including) a node. */
void MotionResetTreeCurves(MotionNode *node, int playerIndex) {
    MotionResetNodeCurves(node, playerIndex);
    if (node->child != 0) {
        MotionResetTreeCurves(node->child, playerIndex);
    }
    if (node->sibling != 0) {
        MotionResetTreeCurves(node->sibling, playerIndex);
    }
}

/* Hands the range of a player to the curve state and runs MotionResetNodeCurves for every node of
 * the tree. */
void MotionResetPlayerCurves(_stMtnPlayWork *control, int playerIndex) {
    MotionPlaybackSetRange(&control->players[playerIndex].range);
    MotionResetTreeCurves(control->rootNode, playerIndex);
}

/* What MotionApplyRangeRequest returns (names inferred). */
#define MOTION_RANGE_RESET_CURVES 0x1
#define MOTION_RANGE_FRAME_SET 0x10

/* Applies a requested range to a range (behaviour inferred): always the speed; the start and end
 * frames when they are not negative, after limiting them in the request to firstFrame and lastFrame
 * (an end before the start becomes the start); the current frame when it is not negative, else the
 * range's own, either way kept within the new start and end.
 *
 * Returns MOTION_RANGE_FRAME_SET when the current frame comes from the request or was moved to a
 * limit. MOTION_RANGE_RESET_CURVES is added when the old and new speeds multiply to less than
 * MOTION_LIMIT_EPSILON, when the current frame was moved to the start with a speed below
 * MOTION_LIMIT_EPSILON or to the end with a speed above -MOTION_LIMIT_EPSILON, and when a requested
 * current frame lies after the old one with a speed below MOTION_LIMIT_EPSILON or before it with a
 * speed above -MOTION_LIMIT_EPSILON. */
int MotionApplyRangeRequest(MotionRange *range, MotionRange *request, float firstFrame,
                            float lastFrame) {
    int result = 0;
    float speed;
    float startFrame;
    float endFrame;
    float currentFrame;

    if (range->speed * request->speed < MOTION_LIMIT_EPSILON) {
        result |= MOTION_RANGE_RESET_CURVES;
    }
    speed = request->speed;
    range->speed = speed;

    if (request->startFrame < 0.0f) {
        startFrame = range->startFrame;
    } else {
        if (firstFrame > request->startFrame) {
            request->startFrame = firstFrame;
        }
        startFrame = request->startFrame;
    }
    if (request->endFrame < 0.0f) {
        endFrame = range->endFrame;
    } else {
        if (lastFrame < request->endFrame) {
            request->endFrame = lastFrame;
        }
        endFrame = request->endFrame;
    }
    if (endFrame < startFrame) {
        endFrame = startFrame;
    }

    if (request->currentFrame < 0.0f) {
        currentFrame = range->currentFrame;
        if (currentFrame < startFrame) {
            currentFrame = startFrame;
            result |= MOTION_RANGE_FRAME_SET;
            if (speed < MOTION_LIMIT_EPSILON) {
                result |= MOTION_RANGE_RESET_CURVES;
            }
        }
        if (currentFrame > endFrame) {
            currentFrame = endFrame;
            result |= MOTION_RANGE_FRAME_SET;
            if (speed > -MOTION_LIMIT_EPSILON) {
                result |= MOTION_RANGE_RESET_CURVES;
            }
        }
    } else {
        currentFrame = request->currentFrame;
        if (currentFrame < startFrame) {
            currentFrame = startFrame;
        }
        if (currentFrame > endFrame) {
            currentFrame = endFrame;
        }
        if ((speed < MOTION_LIMIT_EPSILON && currentFrame > range->currentFrame) ||
            (speed > -MOTION_LIMIT_EPSILON && currentFrame < range->currentFrame)) {
            result |= MOTION_RANGE_RESET_CURVES;
        }
        result |= MOTION_RANGE_FRAME_SET;
    }

    range->startFrame = startFrame;
    range->endFrame = endFrame;
    range->currentFrame = currentFrame;
    return result;
}

void MotionSyncBlendRequest(_stMtnPlayWork *control, int index) {
    MotionBlendType type = ST_MTN_BLEND_TYPE_NONE;
    MotionPlayer *player = &control->players[index];
    if (control->playerList.count == 1) {
        return;
    }
    int otherIndex = control->playerList.blendTargets[index];
    if (otherIndex == -1) {
        return;
    }
    if (player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) {
        type = player->blend->requestedType;
    } else if (player->blend->flags & MOTION_BLEND_ACTIVE) {
        type = player->blend->type;
    }
    if (type == ST_MTN_BLEND_TYPE_SYNC &&
        ((player->stateFlags & MOTION_PLAYER_REQUEST_SPEED) ||
         (player->stateFlags & MOTION_PLAYER_REQUEST_CURRENT_FRAME))) {
        MotionPlayer *other = &control->players[otherIndex];
        if ((other->flags & MOTION_PLAYER_ACTIVE) ||
            (other->stateFlags & MOTION_PLAYER_REQUEST_MOTION)) {
            MotionRange otherRange;
            MotionRange range;
            float firstFrame;
            float lastFrame;

            if (player->requestedMotionId != 0) {
                MotionResourceGetRange(&range, player->requestedMotionId);
                firstFrame = range.startFrame;
                lastFrame = range.endFrame;
            } else if (player->stateFlags & MOTION_PLAYER_REQUEST_MOTION) {
                MotionResourceGetRange(&range, 1);
                firstFrame = range.startFrame;
                lastFrame = range.endFrame;
            } else {
                range = player->range;
                firstFrame = player->firstFrame;
                lastFrame = player->lastFrame;
            }
            MotionApplyRangeRequest(&range, &player->requestedRange, firstFrame, lastFrame);

            if (other->requestedMotionId != 0) {
                MotionResourceGetRange(&otherRange, other->requestedMotionId);
                firstFrame = otherRange.startFrame;
                lastFrame = otherRange.endFrame;
            } else if (other->stateFlags & MOTION_PLAYER_REQUEST_MOTION) {
                MotionResourceGetRange(&otherRange, 1);
                firstFrame = otherRange.startFrame;
                lastFrame = otherRange.endFrame;
            } else {
                otherRange = other->range;
                firstFrame = other->firstFrame;
                lastFrame = other->lastFrame;
            }
            if (other->stateFlags &
                (MOTION_PLAYER_REQUEST_SPEED | MOTION_PLAYER_REQUEST_START_FRAME |
                 MOTION_PLAYER_REQUEST_END_FRAME | MOTION_PLAYER_REQUEST_CURRENT_FRAME)) {
                MotionApplyRangeRequest(&otherRange, &other->requestedRange, firstFrame, lastFrame);
            }
            /* Unordered durations also propagate pending requests. */
            if (!(range.endFrame - range.startFrame < MOTION_LIMIT_EPSILON)) {
                if (player->stateFlags & MOTION_PLAYER_REQUEST_CURRENT_FRAME) {
                    other->requestedRange.currentFrame =
                        (otherRange.endFrame - otherRange.startFrame) *
                            ((range.currentFrame - range.startFrame) /
                             (range.endFrame - range.startFrame)) +
                        otherRange.startFrame;
                    other->stateFlags |= MOTION_PLAYER_REQUESTED;
                    other->stateFlags |= MOTION_PLAYER_REQUEST_CURRENT_FRAME;
                }
                if (player->stateFlags & MOTION_PLAYER_REQUEST_SPEED) {
                    other->requestedRange.speed =
                        range.speed * ((otherRange.endFrame - otherRange.startFrame) /
                                       (range.endFrame - range.startFrame));
                    other->stateFlags |= MOTION_PLAYER_REQUESTED;
                    other->stateFlags |= MOTION_PLAYER_REQUEST_SPEED;
                }
            }
        }
    }
}

void MotionCaptureNodeStates(_stMtnPlayWork *control, MotionNode *node) {
    MotionNodeStep *step = node->steps;
    int changedRatios = 0;
    int useInverse = 0;
    Matrix34 inverse;
    Matrix34 scaleMatrix;
    Matrix34 matrix;
    float ratios[4];

    //! @bug A single changed ratio triggers restoration of every listed slot, even those
    //! skipped by the conditional save. Preserve the incoming ratios in portable builds.
#ifndef SHADOW_MATCHING
    memcpy(ratios, s_ratios, sizeof(ratios));
#endif

    if (node->definition->type == BONE_NODE_ROOT &&
        (node->definition->curveFlags & BONE_CURVES_TRANSLATION)) {
        useInverse = 1;
        g_motionMatrixStack->Push();
        g_motionMatrixStack->GetTop()->Invert();
        inverse = *g_motionMatrixStack->GetTop();
        g_motionMatrixStack->Pop();
    }
    for (int i = 0; i < control->playerList.count; i++) {
        int index = control->playerList.listedIndices[i];
        if (index == -1) {
            break;
        }
        if (node->entries[index].isRatioChanged != 0) {
            ratios[index] = s_ratios[index];
            s_ratios[index] = node->blends[index].ratio * node->entries[index].ratioFactor +
                              node->entries[index].ratioOffset;
            changedRatios = 1;
        }
    }
    if (node->transform != 0) {
        if (!useInverse) {
            g_motionMatrixStack->GetTop()->SetIdentity();
        }
        if (node->curveFlags & BONE_CURVES_PARENT_SCALE) {
            Vector3 *scale = &step->data.state->scale.value;
            g_motionMatrixStack->Push();
            g_motionMatrixStack->GetTop()->SetIdentity();
            if (step->apply != 0) {
                step->apply(&step->data);
            }
            scaleMatrix = *g_motionMatrixStack->GetTop();
            MotionMatrixGetScale(scale, &scaleMatrix);
            g_motionMatrixStack->Pop();
            step = step->next;
        } else {
            MotionTransformState *state = step->data.state;
            state->scale.value.x = 1.0f;
            state->scale.value.y = 1.0f;
            state->scale.value.z = 1.0f;
        }
        for (; step != 0; step = step->next) {
            if (step->apply != 0) {
                step->apply(&step->data);
            }
        }
        if (useInverse) {
            g_motionMatrixStack->Push();
            matrix = *g_motionMatrixStack->GetTop();
            *g_motionMatrixStack->GetTop() = inverse;
            g_motionMatrixStack->GetTop()->Multiply(matrix);
            node->transform->state.matrix = *g_motionMatrixStack->GetTop();
            g_motionMatrixStack->Pop();
        } else {
            node->transform->state.matrix = *g_motionMatrixStack->GetTop();
        }
    }
    if (node->child != 0) {
        MotionCaptureNodeStates(control, node->child);
    }
    if (changedRatios) {
        for (int i = 0; i < control->playerList.count; i++) {
            int index = control->playerList.listedIndices[i];
            if (index == -1) {
                break;
            }
            s_ratios[index] = ratios[index];
        }
    }
    if (node->sibling != 0) {
        MotionCaptureNodeStates(control, node->sibling);
    }
}

void MotionCaptureBlendSnapshot(_stMtnPlayWork *control) {
    int playerCount = control->playerList.count;
    int i;
    int j;
    int index;
    int otherIndex;
    int pending;

    for (i = 1; i < control->playerList.count * 2; i++) {
        index = control->playerList.listedIndices[i];
        if (index == -1) {
            break;
        }
        if (!(control->players[index].flags & MOTION_PLAYER_ACTIVE) ||
            control->players[index].blend->type == ST_MTN_BLEND_TYPE_TRANS) {
            break;
        }
    }
    control->playerList.count = i;
    for (i = 0; i < control->playerList.count; i++) {
        index = control->playerList.listedIndices[i];
        if (index == -1) {
            break;
        }
        MotionPlayer *player = &control->players[index];
        if (i == 0 && (player->blend->flags & MOTION_BLEND_ACTIVE)) {
            s_matrices[4] = control->snapshotMatrix;
        }
        s_matrices[i] = player->matrix;
    }
    for (i = 0; i < control->playerList.count; i++) {
        index = control->playerList.listedIndices[i];
        if (index == -1) {
            break;
        }
        s_isDone[index] = 0;
        s_hasBlended[index] = 0;
    }
    do {
        for (i = 0, pending = 0; i < control->playerList.count; i++) {
            index = control->playerList.listedIndices[i];
            if (index == -1) {
                break;
            }
            if (pending && control->playerList.blendTargets[index] == -1) {
                s_isWaiting[index] = 1;
                continue;
            }
            for (j = i + 1, s_isWaiting[index] = 0; j < control->playerList.count; j++) {
                otherIndex = control->playerList.listedIndices[j];
                if (otherIndex == -1) {
                    break;
                }
                if (s_isDone[otherIndex] != 0) {
                    continue;
                }
                if (control->playerList.blendTargets[otherIndex] == index) {
                    s_isWaiting[index] = 1;
                    pending = 1;
                    break;
                }
            }
        }
        for (i = 0; i < control->playerList.count; i++) {
            index = control->playerList.listedIndices[i];
            if (index == -1) {
                break;
            }
            if (s_isDone[index] != 0) {
                continue;
            }
            MotionPlayer *player = &control->players[index];
            if (s_isWaiting[index] != 0) {
                if (s_hasBlended[index] == 0) {
                    s_blendedMatrices[index] = player->matrix;
                    s_hasBlended[index] = 1;
                }
                continue;
            }
            s_isDone[index] = 1;
            Matrix34 *value;
            Matrix34 *destination;
            Matrix34 *previous;
            otherIndex = control->playerList.blendTargets[index];
            if (otherIndex == -1) {
                destination = previous = &control->snapshotMatrix;
            } else {
                destination = previous = &s_blendedMatrices[otherIndex];
                s_hasBlended[otherIndex] = 1;
            }
            if (s_hasBlended[index] != 0) {
                value = &s_blendedMatrices[index];
            } else {
                value = &player->matrix;
            }
            if (player->blend->flags & MOTION_BLEND_ACTIVE) {
                if (i == 0) {
                    previous = &control->snapshotMatrix;
                }
                MotionBlendMatrix(destination, value, previous, s_ratios[index]);
            } else {
                *destination = *value;
            }
        }
    } while (pending);

    control->flags |= MOTION_CONTROL_SAVE_SNAPSHOT;
    for (i = 0; i < control->playerList.count; i++) {
        index = control->playerList.listedIndices[i];
        if (index == -1) {
            break;
        }
        s_ratios[index] = control->players[index].blend->ratio;
    }
    g_motionMatrixStack->Push();
    *g_motionMatrixStack->GetTop() = control->snapshotMatrix;
    MotionCaptureNodeStates(control, control->rootNode);
    g_motionMatrixStack->Pop();
    control->playerList.count = playerCount;
}

void MotionProcessBlendTransitions(_stMtnPlayWork *control) {
    int i;
    int j;
    int k;
    int position;
    int index;
    int listedIndex;
    MotionPlayer *player;

    for (i = 0; i < control->playerList.count; i++) {
        index = control->playerList.listedIndices[i];
        if (index == -1) {
            break;
        }
        player = &control->players[index];
        if (player->blend->flags & MOTION_BLEND_PUSHED) {
            MotionCaptureBlendSnapshot(control);
            for (j = 0, position = -1; j < control->playerList.count * 2; j++) {
                listedIndex = control->playerList.listedIndices[j];
                if (listedIndex == -1) {
                    break;
                }
                if (position == -1) {
                    if (j > i) {
                        if (!(control->players[listedIndex].flags & MOTION_PLAYER_ACTIVE)) {
                            position = j;
                        } else if (control->players[listedIndex].blend->type ==
                                   ST_MTN_BLEND_TYPE_TRANS) {
                            position = j;
                        }
                    }
                    if (position == -1) {
                        control->playerList.blendTargets[listedIndex] =
                            control->playerList
                                .blendTargets[listedIndex + control->playerList.count];
                        control->playerList.blendTargets[listedIndex + control->playerList.count] =
                            -1;
                        control->players[listedIndex].blend->flags &= ~MOTION_BLEND_PUSHED;
                        if (!(control->players[listedIndex].stateFlags &
                              MOTION_PLAYER_NOTMOVE_CHANGED)) {
                            control->players[listedIndex].flags &= ~MOTION_PLAYER_NOTMOVE;
                        }
                        if (!(control->players[listedIndex].stateFlags &
                              MOTION_PLAYER_LOOP_CHANGED)) {
                            control->players[listedIndex].flags &= ~MOTION_PLAYER_LOOP;
                        }
                        control->players[listedIndex].flags &= ~MOTION_PLAYER_ACTIVE;
                        if (control->players[listedIndex].flags & MOTION_PLAYER_NODE_RATIOS) {
                            MotionResetNodeBlendRatios(control->rootNode, listedIndex);
                            control->players[listedIndex].flags &= ~MOTION_PLAYER_NODE_RATIOS;
                        }
                        if (control->players[listedIndex].motionId != 0) {
                            MotionResourceReleaseInstance(control->players[listedIndex].motionId);
                        }
                    }
                }
                control->playerList.listedIndices[j] = -1;
                if (position != -1) {
                    control->playerList.listedIndices[j - position] = listedIndex;
                }
            }
            i = -1;
        } else if (player->stateFlags & MOTION_PLAYER_REQUESTED) {
            if (player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) {
                int blend = 1;
                switch (player->blend->requestedType) {
                case ST_MTN_BLEND_TYPE_SYNC:
                case ST_MTN_BLEND_TYPE_PARA:
                    break;
                case ST_MTN_BLEND_TYPE_TRANS:
                default:
                    if (player->blend->frames < MOTION_LIMIT_EPSILON) {
                        blend = 0;
                    }
                    break;
                }
                if (player->requestedMotionId == 0) {
                    player->requestedMotionId = 1;
                }
                if (blend) {
                    player->blend->type = player->blend->requestedType;
                    player->blend->ratio = player->blend->requestedRatio;
                    switch (player->blend->type) {
                    case ST_MTN_BLEND_TYPE_SYNC:
                    case ST_MTN_BLEND_TYPE_PARA:
                        break;
                    case ST_MTN_BLEND_TYPE_TRANS:
                    default:
                        player->blend->elapsedFrames = 0.0f;
                        break;
                    }
                    player->blend->flags |= MOTION_BLEND_ACTIVE;
                } else {
                    player->stateFlags &= ~MOTION_PLAYER_REQUEST_BLEND;
                    player->blend->flags &= ~MOTION_BLEND_PUSHED;
                }
            }
            if (player->requestedMotionId != 0 &&
                !(player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) &&
                !(player->stateFlags & MOTION_PLAYER_KEEP_OTHERS)) {
                for (j = 0, position = -1; j < control->playerList.count * 2; j++) {
                    listedIndex = control->playerList.listedIndices[j];
                    if (listedIndex == -1) {
                        break;
                    }
                    if (position == -1) {
                        if (listedIndex == index) {
                            position = j;
                        } else {
                            control->players[listedIndex].blend->flags &= ~MOTION_BLEND_PUSHED;
                            if (!(control->players[listedIndex].stateFlags &
                                  MOTION_PLAYER_NOTMOVE_CHANGED)) {
                                control->players[listedIndex].flags &= ~MOTION_PLAYER_NOTMOVE;
                            }
                            if (!(control->players[listedIndex].stateFlags &
                                  MOTION_PLAYER_LOOP_CHANGED)) {
                                control->players[listedIndex].flags &= ~MOTION_PLAYER_LOOP;
                            }
                            control->players[listedIndex].flags &= ~MOTION_PLAYER_ACTIVE;
                            if (control->players[listedIndex].flags & MOTION_PLAYER_NODE_RATIOS) {
                                MotionResetNodeBlendRatios(control->rootNode, listedIndex);
                                control->players[listedIndex].flags &= ~MOTION_PLAYER_NODE_RATIOS;
                            }
                            if (control->players[listedIndex].motionId != 0) {
                                MotionResourceReleaseInstance(
                                    control->players[listedIndex].motionId);
                            }
                            for (k = 0; k < control->playerList.count; k++) {
                                if (control->playerList.playerIndexOfId[k] == -1) {
                                    break;
                                }
                                if (listedIndex == control->playerList.playerIndexOfId[k]) {
                                    control->playerList.playerIndexOfId[k] = -1;
                                    for (; k < control->playerList.count - 1; k++) {
                                        control->playerList.playerIndexOfId[k] =
                                            control->playerList.playerIndexOfId[k + 1];
                                        control->playerList.playerIndexOfId[k + 1] = -1;
                                    }
                                    break;
                                }
                            }
                        }
                        control->playerList.blendTargets[listedIndex] = -1;
                        control->players[listedIndex].blend->flags &= ~MOTION_BLEND_ACTIVE;
                    }
                    control->playerList.listedIndices[j] = -1;
                    if (position != -1) {
                        control->playerList.listedIndices[j - position] = listedIndex;
                    }
                }
                i = 0;
            }
        }
    }
}

/* Clears bits 16 to 23 of the flags of a control, steps each listed player (the list ends at -1)
 * and runs MotionProcessBlendTransitions (name inferred; 0x183D30 in the PS2 release and 0x36E2F0
 * in the Xbox release). */
static void UpdatePlayers(_stMtnPlayWork *control) {
    control->flags &= ~0x00FF0000;
    for (int i = 0; i < control->playerList.count; i++) {
        int index = control->playerList.listedIndices[i];

        if (index == -1) {
            break;
        }
        MotionPlayer *player = &control->players[index];
        player->flags &= 0xFFFF;
        MotionSyncBlendRequest(control, index);
        if (!(player->flags & MOTION_PLAYER_ACTIVE)) {
            continue;
        }
        player->previousFrame = player->range.currentFrame;
    }
    MotionProcessBlendTransitions(control);
}

void MotionStartRequestedMotion(_stMtnPlayWork *control, int playerIndex) {
    MotionPlayer *player = &control->players[playerIndex];

    MotionResourceAcquireInstance(player->requestedMotionId);
    if (player->flags & MOTION_PLAYER_ACTIVE) {
        MotionResourceReleaseInstance(player->motionId);
    }
    /* cppcheck-suppress memsetClassFloat ; 0.0f is all zero bits */
    memset(&player->lastRootPosition.value, 0, sizeof(Vector3));
    if (!(player->stateFlags & MOTION_PLAYER_REQUEST_POSITION)) {
        player->startPosition.value = control->position.value;
    } else {
        player->flags |= MOTION_PLAYER_POSITION_GIVEN;
    }
    if (!(player->stateFlags & MOTION_PLAYER_REQUEST_ROTATION)) {
        player->startRotation.value = control->rotation.value;
        player->startMatrix = control->matrix;
    } else {
        player->flags |= MOTION_PLAYER_ROTATION_GIVEN;
    }
    player->flags |= MOTION_PLAYER_ACTIVE;
    player->flags |= MOTION_PLAYER_STARTED;
    player->flags |= MOTION_PLAYER_ZERO_SPEED;
    player->flags |= MOTION_PLAYER_AT_START;
    player->flags |= MOTION_PLAYER_SAVE_MATRIX;
    if (!MotionBindMotion(control, playerIndex, player->requestedMotionId)) {
        MotionResourceReleaseInstance(player->requestedMotionId);
        player->motionId = 0;
    } else {
        player->motionId = player->requestedMotionId;
        if (player->stateFlags & MOTION_PLAYER_REQUEST_MIRROR) {
            if (MotionResourceFindEvent(player->motionId, MOTION_EVENT_MIRROR, 0, 0, 0)) {
                player->flags &= ~MOTION_PLAYER_MIRROR;
            } else {
                player->flags |= MOTION_PLAYER_MIRROR;
            }
        } else {
            if (MotionResourceFindEvent(player->motionId, MOTION_EVENT_MIRROR, 0, 0, 0)) {
                player->flags |= MOTION_PLAYER_MIRROR;
            } else {
                player->flags &= ~MOTION_PLAYER_MIRROR;
            }
        }
        if (!(player->stateFlags & MOTION_PLAYER_LOOP_CHANGED)) {
            if (MotionResourceFindEvent(player->motionId, MOTION_EVENT_LOOP, 0, 0, 0)) {
                player->flags |= MOTION_PLAYER_LOOP;
            } else {
                player->flags &= ~MOTION_PLAYER_LOOP;
            }
        }
    }
}

/* Applies the frames and the speed that were requested for a player to its range (name inferred;
 * 0x184030 in the PS2 release): a speed that was not requested is the current one, and a frame that
 * was not requested is -1. */
static void ApplyRequestedRange(MotionPlayer *player) {
    MotionRange *range = &player->range;
    MotionRange *requested = &player->requestedRange;

    if (!(player->stateFlags & MOTION_PLAYER_REQUEST_SPEED)) {
        requested->speed = range->speed;
    }
    if (!(player->stateFlags & MOTION_PLAYER_REQUEST_START_FRAME)) {
        requested->startFrame = -1.0f;
    }
    if (!(player->stateFlags & MOTION_PLAYER_REQUEST_END_FRAME)) {
        requested->endFrame = -1.0f;
    }
    if (!(player->stateFlags & MOTION_PLAYER_REQUEST_CURRENT_FRAME)) {
        requested->currentFrame = -1.0f;
    }
    int result = MotionApplyRangeRequest(range, requested, player->firstFrame, player->lastFrame);
    if (result & MOTION_RANGE_RESET_CURVES) {
        player->flags |= MOTION_PLAYER_RESET_CURVES;
    }
    if (result & MOTION_RANGE_FRAME_SET) {
        player->flags |= MOTION_PLAYER_ZERO_SPEED;
    }
}

void MotionEvalRootTrack(Vector3 *result, MotionPlayer *player, MotionRange *range, int reset) {
    MotionTranslationTrack *track = (MotionTranslationTrack *)(player->tracks + 1);
    MotionKeyCursor *curves = track->curves;

    if (range->speed >= 0.0f) {
        s_evaluateValue = MotionKeyCursorEvalValueForward;
        s_evaluateSlope = MotionKeyCursorEvalSlopeForward;
        s_evaluateValueAndSlope = MotionKeyCursorEvalBothForward;
    } else if (range->speed < 0.0f) {
        s_evaluateValue = MotionKeyCursorEvalValueBackward;
        s_evaluateSlope = MotionKeyCursorEvalSlopeBackward;
        s_evaluateValueAndSlope = MotionKeyCursorEvalBothBackward;
    }
    MotionPlaybackSetRange(range);
    *result = track->value;
    if (curves[0].position != 0) {
        if (reset) {
            MotionKeyCursorRewind(&curves[0]);
        }
        result->x = s_evaluateValue(&curves[0]);
        if (track->scale > 0.0f) {
            result->x *= track->scale;
        }
        if (player->flags & MOTION_PLAYER_MIRROR) {
            result->x = -result->x;
        }
    }
    if (curves[1].position != 0) {
        if (reset) {
            MotionKeyCursorRewind(&curves[1]);
        }
        result->y = s_evaluateValue(&curves[1]);
        if (track->scale > 0.0f) {
            result->y *= track->scale;
        }
    }
    if (curves[2].position != 0) {
        if (reset) {
            MotionKeyCursorRewind(&curves[2]);
        }
        result->z = s_evaluateValue(&curves[2]);
        if (track->scale > 0.0f) {
            result->z *= track->scale;
        }
    }
}

void MotionSyncBlendRootOffset(_stMtnPlayWork *control, int playerIndex) {
    MotionPlayer *player = &control->players[playerIndex];

    switch (player->blend->type) {
    case ST_MTN_BLEND_TYPE_TRANS:
        break;
    case ST_MTN_BLEND_TYPE_SYNC: {
        int otherIndex = control->playerList.blendTargets[playerIndex];
        if (otherIndex != -1) {
            MotionPlayer *other = &control->players[otherIndex];
            if (other->flags & MOTION_PLAYER_ACTIVE) {
                MotionRange range = player->range;
                MotionRange *otherRange = &other->range;
                Vector3 offset;
                range.currentFrame = player->range.startFrame;
                range.currentFrame += (player->range.endFrame - player->range.startFrame) *
                                      ((otherRange->currentFrame - otherRange->startFrame) /
                                       (otherRange->endFrame - otherRange->startFrame));
                if (other->flags & MOTION_PLAYER_AT_START) {
                    MotionEvalRootTrack(&other->lastRootPosition.value, other, otherRange, 0);
                    MotionEvalRootTrack(&player->lastRootPosition.value, player, &range, 0);
                    if ((other->flags & MOTION_PLAYER_NOTMOVE) ||
                        (other->stateFlags & MOTION_PLAYER_PLACE)) {
                        player->startPosition.value = other->startPosition.value;
                    } else {
                        g_motionMatrixStack->Push();
                        g_motionMatrixStack->GetTop()->SetIdentity();
                        g_motionMatrixStack->GetTop()->Translate(other->startPosition.value);
                        g_motionMatrixStack->GetTop()->Multiply(other->startMatrix);
                        g_motionMatrixStack->GetTop()->Translate(other->lastRootPosition.value);
                        offset.x = -player->lastRootPosition.value.x;
                        offset.y = -player->lastRootPosition.value.y;
                        offset.z = -player->lastRootPosition.value.z;
                        g_motionMatrixStack->GetTop()->Translate(offset);
                        MotionMatrixGetTranslation(&player->startPosition.value, 0);
                        g_motionMatrixStack->Pop();
                    }
                    player->startRotation.value = other->startRotation.value;
                    player->startMatrix = other->startMatrix;
                } else {
                    g_motionMatrixStack->Push();
                    *g_motionMatrixStack->GetTop() = other->matrix;
                    MotionEvalRootTrack(&offset, other, &other->range, 0);
                    g_motionMatrixStack->GetTop()->Translate(offset);
                    MotionEvalRootTrack(&player->lastRootPosition.value, player, &range, 0);
                    offset.x = -player->lastRootPosition.value.x;
                    offset.y = -player->lastRootPosition.value.y;
                    offset.z = -player->lastRootPosition.value.z;
                    g_motionMatrixStack->GetTop()->Translate(offset);
                    player->matrix = *g_motionMatrixStack->GetTop();
                    g_motionMatrixStack->Pop();
                    player->flags &= ~MOTION_PLAYER_AT_START;
                }
            }
        }
        break;
    }
    case ST_MTN_BLEND_TYPE_PARA:
        break;
    }
}

void MotionInstallSingleSteps(MotionNode *node) {
    MotionNodeStep *step = node->steps;
    if (node->curveFlags & BONE_CURVES_PARENT_SCALE) {
        step->apply = MotionStepSingleDynamicScale;
        step = step->next;
    }
    if (node->curveFlags & BONE_CURVES_TRANSLATION) {
        step->apply = MotionStepSingleDynamicTranslate;
    } else {
        step->apply = MotionStepSingleStaticTranslate;
    }
    step = step->next;
    if (!(node->curveFlags & BONE_CURVES_QUATERNION)) {
        if (node->curveFlags & BONE_CURVES_ROTATION) {
            step->apply = MotionStepSingleDynamicRotate;
        } else {
            step->apply = MotionStepSingleStaticRotate;
        }
    }
    step = step->next;
    if (node->curveFlags & BONE_CURVES_SCALE) {
        step->apply = MotionStepSingleDynamicScale;
    } else {
        step->apply = MotionStepSingleStaticScale;
    }
    if (node->child != 0) {
        MotionInstallSingleSteps(node->child);
    }
    if (node->sibling != 0) {
        MotionInstallSingleSteps(node->sibling);
    }
}

void MotionInstallBlendSteps(MotionNode *node) {
    MotionNodeStep *step = node->steps;
    if (node->definition->type == BONE_NODE_ROOT &&
        (node->definition->curveFlags & BONE_CURVES_TRANSLATION)) {
        if (node->curveFlags & BONE_CURVES_PARENT_SCALE) {
            step->apply = MotionStepBlendMatrixDynamicPreScale;
            step = step->next;
        }
        if (node->curveFlags & BONE_CURVES_TRANSLATION) {
            step->apply = MotionStepBlendMatrixDynamicTranslate;
        } else {
            step->apply = MotionStepBlendMatrixStaticTranslate;
        }
        step = step->next;
        if (!(node->curveFlags & BONE_CURVES_QUATERNION)) {
            if (node->curveFlags & BONE_CURVES_ROTATION) {
                step->apply = MotionStepBlendMatrixDynamicRotate;
            } else {
                step->apply = MotionStepBlendMatrixStaticRotate;
            }
        }
        step = step->next;
        if (node->curveFlags & BONE_CURVES_SCALE) {
            step->apply = MotionStepBlendMatrixDynamicScale;
        } else {
            step->apply = MotionStepBlendMatrixStaticScale;
        }
    } else {
        if (node->curveFlags & BONE_CURVES_PARENT_SCALE) {
            step->apply = MotionStepBlendDynamicPreScale;
            step = step->next;
        }
        if (node->curveFlags & BONE_CURVES_TRANSLATION) {
            step->apply = MotionStepBlendDynamicTranslate;
        } else {
            step->apply = MotionStepBlendStaticTranslate;
        }
        step = step->next;
        if (!(node->curveFlags & BONE_CURVES_QUATERNION)) {
            if (node->curveFlags & BONE_CURVES_ROTATION) {
                step->apply = MotionStepBlendDynamicRotate;
            } else {
                step->apply = MotionStepBlendStaticRotate;
            }
        }
        step = step->next;
        if (node->curveFlags & BONE_CURVES_SCALE) {
            step->apply = MotionStepBlendDynamicScale;
        } else {
            step->apply = MotionStepBlendStaticScale;
        }
    }
    if (node->child != 0) {
        MotionInstallBlendSteps(node->child);
    }
    if (node->sibling != 0) {
        MotionInstallBlendSteps(node->sibling);
    }
}

void MotionApplyPlayerRequests(_stMtnPlayWork *control) {
    int i;
    int changedMotion = 0;
    int changedBlend = 0;

    for (i = 0; i < control->playerList.count; i++) {
        int index = control->playerList.listedIndices[i];
        if (index == -1) {
            break;
        }
        MotionPlayer *player = &control->players[index];
        if (player->stateFlags & MOTION_PLAYER_REQUESTED) {
            if (player->requestedMotionId != 0) {
                MotionStartRequestedMotion(control, index);
                if (player->blend->flags & MOTION_BLEND_ACTIVE) {
                    changedBlend = 1;
                }
                changedMotion = 1;
            }
            if (player->flags & MOTION_PLAYER_ACTIVE) {
                if (player->stateFlags &
                    (MOTION_PLAYER_REQUEST_SPEED | MOTION_PLAYER_REQUEST_START_FRAME |
                     MOTION_PLAYER_REQUEST_END_FRAME | MOTION_PLAYER_REQUEST_CURRENT_FRAME)) {
                    ApplyRequestedRange(player);
                }
                if (player->stateFlags & MOTION_PLAYER_REQUEST_NODE_RATIOS) {
                    MotionApplyNodeBlendRatios(control->rootNode, index);
                    player->flags |= MOTION_PLAYER_NODE_RATIOS;
                }
                if (player->flags & MOTION_PLAYER_STARTED) {
                    MotionEvalRootTrack(&player->lastRootPosition.value, player, &player->range, 0);
                    if (player->blend->flags & MOTION_BLEND_ACTIVE) {
                        MotionSyncBlendRootOffset(control, index);
                    }
                }
            }
        }
    }
    if (changedBlend) {
        MotionInstallBlendSteps(control->rootNode);
    } else if (changedMotion) {
        MotionInstallSingleSteps(control->rootNode);
    }
}

void MotionAdvancePlayers(_stMtnPlayWork *control) {
    MotionRange copy;
    Vector3 end;
    Vector3 start;
    Vector3 offset;
    int i;
    int j;
    int resetCurves;
    int index;
    int listedIndex;
    int position;

    for (i = 0; i < control->playerList.count; i++) {
        index = control->playerList.listedIndices[i];
        if (index == -1) {
            break;
        }
        MotionPlayer *player = &control->players[index];
        if (!(player->flags & MOTION_PLAYER_ACTIVE)) {
            continue;
        }
        resetCurves = 0;
        MotionRange *range = &player->range;
        if (player->blend->flags & MOTION_BLEND_ACTIVE) {
            switch (player->blend->type) {
            default:
                if (player->blend->ratio < 0.0f) {
                    player->blend->ratio = 0.0f;
                }
                if (player->blend->ratio > 1.0f) {
                    player->blend->ratio = 1.0f;
                }
                break;
            case ST_MTN_BLEND_TYPE_TRANS:
                player->blend->elapsedFrames += player->blend->speed * s_speedFactor;
                player->blend->ratio = player->blend->elapsedFrames / player->blend->frames;
                if (player->blend->ratio > 0.9999f) {
                    player->flags |= MOTION_PLAYER_BLEND_ENDED;
                    for (j = 0, position = -1; j < control->playerList.count; j++) {
                        listedIndex = control->playerList.listedIndices[j];
                        if (listedIndex == -1) {
                            break;
                        }
                        if (position == -1) {
                            if (listedIndex == index) {
                                position = j;
                            } else {
                                control->players[listedIndex].blend->flags &= ~MOTION_BLEND_PUSHED;
                                control->players[listedIndex].flags &= ~MOTION_PLAYER_NOTMOVE;
                                control->players[listedIndex].flags &= ~MOTION_PLAYER_LOOP;
                                control->players[listedIndex].flags &= ~MOTION_PLAYER_ACTIVE;
                                if (control->players[listedIndex].flags &
                                    MOTION_PLAYER_NODE_RATIOS) {
                                    MotionResetNodeBlendRatios(control->rootNode, listedIndex);
                                    control->players[listedIndex].flags &=
                                        ~MOTION_PLAYER_NODE_RATIOS;
                                }
                                if (control->players[listedIndex].motionId != 0) {
                                    MotionResourceReleaseInstance(
                                        control->players[listedIndex].motionId);
                                }
                                for (int k = 0; k < control->playerList.count; k++) {
                                    if (control->playerList.playerIndexOfId[k] == -1) {
                                        break;
                                    }
                                    if (control->playerList.playerIndexOfId[k] == listedIndex) {
                                        control->playerList.playerIndexOfId[k] = -1;
                                        for (; k < control->playerList.count - 1; k++) {
                                            control->playerList.playerIndexOfId[k] =
                                                control->playerList.playerIndexOfId[k + 1];
                                            control->playerList.playerIndexOfId[k + 1] = -1;
                                        }
                                        break;
                                    }
                                }
                            }
                            control->playerList.blendTargets[listedIndex] = -1;
                            control->players[listedIndex].blend->flags &= ~MOTION_BLEND_ACTIVE;
                        }
                        control->playerList.listedIndices[j] = -1;
                        if (position != -1) {
                            control->playerList.listedIndices[j - position] = listedIndex;
                        }
                    }
                    i = 0;
                    if (control->playerList.listedIndices[1] == -1) {
                        MotionInstallSingleSteps(control->rootNode);
                    }
                }
                break;
            case ST_MTN_BLEND_TYPE_SYNC: {
                if (player->blend->ratio < 0.0f) {
                    player->blend->ratio = 0.0f;
                }
                if (player->blend->ratio > 1.0f) {
                    player->blend->ratio = 1.0f;
                }
                int otherIndex = control->playerList.blendTargets[index];
                if (otherIndex == -1) {
                    break;
                }
                MotionPlayer *other = &control->players[otherIndex];
                if (!(other->flags & MOTION_PLAYER_ACTIVE)) {
                    break;
                }
                MotionRange *otherRange = &other->range;
                if (other->flags & MOTION_PLAYER_NOTMOVE) {
                    player->flags |= MOTION_PLAYER_NOTMOVE;
                } else {
                    player->flags &= ~MOTION_PLAYER_NOTMOVE;
                }
                if (other->flags & MOTION_PLAYER_LOOP) {
                    player->flags |= MOTION_PLAYER_LOOP;
                } else {
                    player->flags &= ~MOTION_PLAYER_LOOP;
                }
                if (other->stateFlags & MOTION_PLAYER_PLACE) {
                    player->stateFlags |= MOTION_PLAYER_PLACE;
                } else {
                    player->stateFlags &= ~MOTION_PLAYER_PLACE;
                }
                float frame =
                    range->startFrame + (range->endFrame - range->startFrame) *
                                            ((otherRange->currentFrame - otherRange->startFrame) /
                                             (otherRange->endFrame - otherRange->startFrame));
                if (otherRange->speed >= 0.0f) {
                    if (frame < range->currentFrame) {
                        range->speed = range->endFrame - range->currentFrame;
                        range->speed += frame - range->startFrame;
                    } else {
                        range->speed = frame - range->currentFrame;
                    }
                } else if (otherRange->speed < 0.0f) {
                    if (frame > range->currentFrame) {
                        range->speed = range->startFrame - range->currentFrame;
                        range->speed += frame - range->endFrame;
                    } else {
                        range->speed = frame - range->currentFrame;
                    }
                }
                if (s_speedFactor > MOTION_LIMIT_EPSILON) {
                    range->speed /= s_speedFactor;
                }
                player->flags &= ~MOTION_PLAYER_ZERO_SPEED;
                break;
            }
            }
        }
        if (player->flags & MOTION_PLAYER_RESET_CURVES) {
            resetCurves = 1;
        }
        if (!(player->flags & MOTION_PLAYER_ZERO_SPEED)) {
            range->currentFrame += range->speed * s_speedFactor;
            if (player->flags & MOTION_PLAYER_LOOP) {
                if (std::fabs(range->endFrame - range->startFrame) < MOTION_LIMIT_EPSILON) {
                    range->currentFrame = range->endFrame;
                } else if (range->speed > 0.0f) {
                    if (range->currentFrame >= range->endFrame) {
                        if (control->rootNode->definition->type == BONE_NODE_ROOT &&
                            (control->rootNode->definition->curveFlags & BONE_CURVES_TRANSLATION)) {
                            copy = *range;
                            copy.currentFrame = copy.endFrame;
                            MotionEvalRootTrack(&end, player, &copy, resetCurves);
                            copy.currentFrame = copy.startFrame;
                            MotionEvalRootTrack(&start, player, &copy, 1);
                            offset = end - start;
                            if (!(control->flags & MOTION_CONTROL_Y_MOVE)) {
                                offset.y = 0.0f;
                            }
                            g_motionMatrixStack->Push();
                            *g_motionMatrixStack->GetTop() = player->matrix;
                            while (range->currentFrame >= range->endFrame) {
                                range->currentFrame -= range->endFrame - range->startFrame;
                                player->lastRootPosition.value =
                                    player->lastRootPosition.value - offset;
                                g_motionMatrixStack->GetTop()->Translate(offset);
                            }
                            player->matrix = *g_motionMatrixStack->GetTop();
                            g_motionMatrixStack->Pop();
                        } else {
                            while (range->currentFrame >= range->endFrame) {
                                range->currentFrame -= range->endFrame - range->startFrame;
                            }
                        }
                        player->flags |= MOTION_PLAYER_ENDED;
                        resetCurves = 1;
                    }
                } else if (range->speed < 0.0f) {
                    if (range->currentFrame <= range->startFrame) {
                        if (control->rootNode->definition->type == BONE_NODE_ROOT &&
                            (control->rootNode->definition->curveFlags & BONE_CURVES_TRANSLATION)) {
                            copy = *range;
                            copy.currentFrame = copy.startFrame;
                            MotionEvalRootTrack(&start, player, &copy, resetCurves);
                            copy.currentFrame = copy.endFrame;
                            MotionEvalRootTrack(&end, player, &copy, 1);
                            offset = start - end;
                            if (!(control->flags & MOTION_CONTROL_Y_MOVE)) {
                                offset.y = 0.0f;
                            }
                            g_motionMatrixStack->Push();
                            *g_motionMatrixStack->GetTop() = player->matrix;
                            while (range->currentFrame <= range->startFrame) {
                                range->currentFrame += range->endFrame - range->startFrame;
                                player->lastRootPosition.value =
                                    player->lastRootPosition.value - offset;
                                g_motionMatrixStack->GetTop()->Translate(offset);
                            }
                            player->matrix = *g_motionMatrixStack->GetTop();
                            g_motionMatrixStack->Pop();
                        } else {
                            while (range->currentFrame <= range->startFrame) {
                                range->currentFrame += range->endFrame - range->startFrame;
                            }
                        }
                        player->flags |= MOTION_PLAYER_ENDED;
                        resetCurves = 1;
                    }
                }
            } else if (range->speed >= 0.0f) {
                if (range->currentFrame >= range->endFrame) {
                    range->currentFrame = range->endFrame;
                    player->flags |= MOTION_PLAYER_ENDED;
                }
            } else if (range->speed < 0.0f) {
                if (range->currentFrame <= range->startFrame) {
                    range->currentFrame = range->startFrame;
                    player->flags |= MOTION_PLAYER_ENDED;
                }
            }
        }
        if (resetCurves) {
            MotionResetPlayerCurves(control, index);
        }
    }
}

/* For each listed active player: selects the curve evaluators for the direction of its speed,
 * hands its range to the curve state (with the current frame truncated to a whole number when the
 * control has MOTION_CONTROL_WHOLE_FRAMES) and runs the callbacks of the tracks of the player. */
void MotionEvaluateTracks(_stMtnPlayWork *control) {
    int i;
    MotionPlayer *player;
    MotionTrackNode *track;

    for (i = 0; i < control->playerList.count; i++) {
        int playerIndex = control->playerList.listedIndices[i];

        if (playerIndex == -1) {
            break;
        }
        player = &control->players[playerIndex];
        if (player->flags & MOTION_PLAYER_ACTIVE) {
            if (player->range.speed >= 0.0f) {
                s_evaluateValue = MotionKeyCursorEvalValueForward;
                s_evaluateSlope = MotionKeyCursorEvalSlopeForward;
                s_evaluateValueAndSlope = MotionKeyCursorEvalBothForward;
            } else if (player->range.speed < 0.0f) {
                s_evaluateValue = MotionKeyCursorEvalValueBackward;
                s_evaluateSlope = MotionKeyCursorEvalSlopeBackward;
                s_evaluateValueAndSlope = MotionKeyCursorEvalBothBackward;
            }

            if (control->flags & MOTION_CONTROL_WHOLE_FRAMES) {
                MotionRange range = player->range;

                range.currentFrame = (float)(int)range.currentFrame;
                MotionPlaybackSetRange(&range);
            } else {
                MotionPlaybackSetRange(&player->range);
            }

            for (track = player->tracks; track != 0; track = track->next) {
                if (track->evaluate != 0) {
                    track->evaluate(track + 1);
                }
            }
            if (player->flags & MOTION_PLAYER_MIRROR) {
                for (track = player->tracks; track != 0; track = track->next) {
                    if (track->mirror != 0) {
                        track->mirror(track + 1);
                    }
                }
            }
        }
    }
}

void MotionEvaluateNodes(_stMtnPlayWork *control, MotionNode *node) {
    int changedRatios = 0;
    MotionNodeStep *step = node->steps;
    float ratios[4];

    //! @bug A single changed ratio triggers restoration of every listed slot, even those
    //! skipped by the conditional save. Preserve the incoming ratios in portable builds.
#ifndef SHADOW_MATCHING
    memcpy(ratios, s_ratios, sizeof(ratios));
#endif

    if (node->sibling != 0) {
        g_motionMatrixStack->Push();
    }
    for (int i = 0; i < control->playerList.count; i++) {
        int index = control->playerList.listedIndices[i];
        if (index == -1) {
            break;
        }
        if (node->entries[index].isRatioChanged != 0) {
            ratios[index] = s_ratios[index];
            s_ratios[index] = node->blends[index].ratio * node->entries[index].ratioFactor +
                              node->entries[index].ratioOffset;
            changedRatios = 1;
        }
    }
    for (; step != 0; step = step->next) {
        if (step->apply != 0) {
            step->apply(&step->data);
        }
    }
    if (node->callback != 0) {
        _stMtnCallbackParam data;
        data.nodeId = node->definition->id;
        data.matrix = g_motionMatrixStack->GetTop();
        data.argument = node->callbackArgument;
        node->callback(&data);
    }
    if (node->transform != 0) {
        node->transform->matrix = *g_motionMatrixStack->GetTop();
    }
    if (control->flags & MOTION_CONTROL_CALCMAT_SKIP) {
        if (node->sibling != 0) {
            g_motionMatrixStack->Pop();
        }
    } else {
        if (node->child != 0) {
            MotionEvaluateNodes(control, node->child);
        }
        if (changedRatios) {
            for (int i = 0; i < control->playerList.count; i++) {
                int index = control->playerList.listedIndices[i];
                if (index == -1) {
                    break;
                }
                s_ratios[index] = ratios[index];
            }
        }
        if (node->sibling != 0) {
            g_motionMatrixStack->Pop();
            MotionEvaluateNodes(control, node->sibling);
        }
    }
}

void MotionUpdateTransforms(_stMtnPlayWork *control) {
    g_motionMatrixStack->GetTop()->Translate(control->position.value);
    g_motionMatrixStack->GetTop()->Multiply(control->matrix);
    if (control->rootNode->definition->type == BONE_NODE_ROOT &&
        (control->rootNode->definition->curveFlags & BONE_CURVES_TRANSLATION)) {
        int changedPosition = 0;
        int changedRotation = 0;
        Vector3 offset;
        Matrix34 result;
        Matrix34 previous;

        for (int i = 0; i < control->playerList.count; i++) {
            int index = control->playerList.listedIndices[i];
            if (index == -1) {
                break;
            }
            MotionPlayer *player = &control->players[index];
            if (player->flags & MOTION_PLAYER_ACTIVE) {
                if (player->flags & MOTION_PLAYER_POSITION_GIVEN) {
                    changedPosition = 1;
                }
                if (player->flags & MOTION_PLAYER_ROTATION_GIVEN) {
                    changedRotation = 1;
                }
                MotionTranslationTrack *track = (MotionTranslationTrack *)(player->tracks + 1);
                player->rootPosition.value = track->value;
                if ((player->flags & MOTION_PLAYER_NOTMOVE) ||
                    (player->stateFlags & MOTION_PLAYER_PLACE)) {
                    g_motionMatrixStack->Push();
                    if (player->flags & MOTION_PLAYER_AT_START) {
                        offset.x = -player->rootPosition.value.x;
                        if (control->flags & MOTION_CONTROL_Y_MOVE) {
                            offset.y = -player->rootPosition.value.y;
                        } else {
                            offset.y = 0.0f;
                        }
                        offset.z = -player->rootPosition.value.z;
                        g_motionMatrixStack->GetTop()->SetIdentity();
                        g_motionMatrixStack->GetTop()->Translate(player->startPosition.value);
                        g_motionMatrixStack->GetTop()->Multiply(player->startMatrix);
                        g_motionMatrixStack->GetTop()->Translate(offset);
                        MotionMatrixGetTranslation(&player->startPosition.value, 0);
                    } else {
                        offset.x = player->lastRootPosition.value.x - player->rootPosition.value.x;
                        if (control->flags & MOTION_CONTROL_Y_MOVE) {
                            offset.y =
                                player->lastRootPosition.value.y - player->rootPosition.value.y;
                        } else {
                            offset.y = 0.0f;
                        }
                        offset.z = player->lastRootPosition.value.z - player->rootPosition.value.z;
                        *g_motionMatrixStack->GetTop() = player->matrix;
                        g_motionMatrixStack->GetTop()->Translate(offset);
                        player->matrix = *g_motionMatrixStack->GetTop();
                    }
                    g_motionMatrixStack->Pop();
                }
            }
        }
        result = *g_motionMatrixStack->GetTop();
        for (int i = 0; i < control->playerList.count; i++) {
            int index = control->playerList.listedIndices[i];
            if (index == -1) {
                break;
            }
            MotionPlayer *player = &control->players[index];
            if (i == 0 || (player->flags & MOTION_PLAYER_ACTIVE)) {
                g_motionMatrixStack->Push();
                if (player->flags & MOTION_PLAYER_AT_START) {
                    g_motionMatrixStack->GetTop()->SetIdentity();
                    g_motionMatrixStack->GetTop()->Translate(player->startPosition.value);
                    g_motionMatrixStack->GetTop()->Multiply(player->startMatrix);
                } else {
                    if (changedPosition || changedRotation) {
                        Matrix34 matrix;
                        Matrix34 rotation;
                        matrix = *g_motionMatrixStack->GetTop();
                        if (changedPosition) {
                            matrix.values[0][3] = control->lastPosition.value.x;
                            matrix.values[1][3] = control->lastPosition.value.y;
                            matrix.values[2][3] = control->lastPosition.value.z;
                        }
                        if (changedRotation) {
                            g_motionMatrixStack->Push();
                            g_motionMatrixStack->GetTop()->SetIdentity();
                            g_motionMatrixStack->GetTop()->Multiply(control->lastMatrix);
                            rotation = *g_motionMatrixStack->GetTop();
                            g_motionMatrixStack->Pop();
                            MotionMatrixCopyUpper3x3(&matrix, &rotation);
                            player->flags |= MOTION_PLAYER_AT_START;
                            player->flags |= MOTION_PLAYER_SAVE_MATRIX;
                        }
                        *g_motionMatrixStack->GetTop() = matrix;
                    }
                    g_motionMatrixStack->GetTop()->Multiply(player->matrix);
                }
                player->matrix = *g_motionMatrixStack->GetTop();
                result = player->matrix;
                s_matrices[i] = result;
                g_motionMatrixStack->Pop();
                if (i == 0) {
                    if (player->blend->flags & MOTION_BLEND_ACTIVE) {
                        g_motionMatrixStack->Push();
                        if (changedPosition || changedRotation) {
                            Matrix34 matrix;
                            Matrix34 rotation;
                            matrix = *g_motionMatrixStack->GetTop();
                            if (changedPosition) {
                                matrix.values[0][3] = control->lastPosition.value.x;
                                matrix.values[1][3] = control->lastPosition.value.y;
                                matrix.values[2][3] = control->lastPosition.value.z;
                            }
                            if (changedRotation) {
                                g_motionMatrixStack->Push();
                                g_motionMatrixStack->GetTop()->SetIdentity();
                                g_motionMatrixStack->GetTop()->Multiply(control->lastMatrix);
                                rotation = *g_motionMatrixStack->GetTop();
                                g_motionMatrixStack->Pop();
                                MotionMatrixCopyUpper3x3(&matrix, &rotation);
                                control->flags |= MOTION_CONTROL_SAVE_SNAPSHOT;
                            }
                            *g_motionMatrixStack->GetTop() = matrix;
                        }
                        g_motionMatrixStack->GetTop()->Multiply(control->snapshotMatrix);
                        control->snapshotMatrix = *g_motionMatrixStack->GetTop();
                        s_matrices[4] = control->snapshotMatrix;
                        g_motionMatrixStack->Pop();
                        MotionBlendMatrix(&result, &result, &control->snapshotMatrix,
                                          player->blend->ratio);
                    }
                } else {
                    MotionBlendMatrix(&result, &result, &previous, player->blend->ratio);
                }
                previous = result;
            }
        }
        *g_motionMatrixStack->GetTop() = result;
    }
    for (int i = 0; i < control->playerList.count; i++) {
        int index = control->playerList.listedIndices[i];
        if (index == -1) {
            break;
        }
        s_ratios[index] = control->players[index].blend->ratio;
    }
    MotionEvaluateNodes(control, control->rootNode);
}

void MotionFinalizeStep(_stMtnPlayWork *control) {
    int combineOffsets = 0;
    int i;
    int listedIndex;
    MotionPlayer *player;

    if (control->rootNode->definition->type == BONE_NODE_ROOT &&
        (control->rootNode->definition->curveFlags & BONE_CURVES_TRANSLATION)) {
        control->rootPosition.value.x = control->transforms->matrix.values[0][3];
        control->rootPosition.value.y = control->transforms->matrix.values[1][3];
        control->rootPosition.value.z = control->transforms->matrix.values[2][3];
        if (control->flags & MOTION_CONTROL_Y_MOVE) {
            control->movement.value.x = control->rootPosition.value.x - control->position.value.x;
            control->movement.value.y = control->rootPosition.value.y - control->position.value.y;
            control->movement.value.z = control->rootPosition.value.z - control->position.value.z;
            control->position.value = control->rootPosition.value;
        } else {
            control->movement.value.x = control->rootPosition.value.x - control->position.value.x;
            control->movement.value.y = 0.0f;
            control->movement.value.z = control->rootPosition.value.z - control->position.value.z;
            control->position.value.x = control->rootPosition.value.x;
            control->position.value.z = control->rootPosition.value.z;
        }
        control->lastPosition.value = control->position.value;
        control->lastRotation.value = control->rotation.value;
        control->lastMatrix = control->matrix;
    }
    g_motionMatrixStack->Push();
    g_motionMatrixStack->GetTop()->SetIdentity();
    g_motionMatrixStack->GetTop()->Translate(control->position.value);
    g_motionMatrixStack->GetTop()->Multiply(control->matrix);
    g_motionMatrixStack->GetTop()->Invert();
    for (i = 0; i < control->playerList.count; i++) {
        listedIndex = control->playerList.listedIndices[i];
        if (listedIndex == -1) {
            break;
        }
        player = &control->players[listedIndex];
        if (i != 0 && !(player->flags & MOTION_PLAYER_ACTIVE)) {
            continue;
        }
        g_motionMatrixStack->Push();
        g_motionMatrixStack->GetTop()->Multiply(player->matrix);
        player->matrix = *g_motionMatrixStack->GetTop();
        g_motionMatrixStack->Pop();
        if (player->flags & MOTION_PLAYER_SAVE_MATRIX) {
            player->savedMatrix = player->matrix;
        } else {
            MotionMatrixCopyUpper3x3(&player->matrix, &player->savedMatrix);
        }
        if (control->rootNode->definition->type == BONE_NODE_ROOT &&
            (control->rootNode->definition->curveFlags & BONE_CURVES_TRANSLATION)) {
            if (control->flags & MOTION_CONTROL_Y_MOVE) {
                player->rootMovement.value.x =
                    player->rootPosition.value.x - player->lastRootPosition.value.x;
                player->rootMovement.value.y =
                    player->rootPosition.value.y - player->lastRootPosition.value.y;
                player->rootMovement.value.z =
                    player->rootPosition.value.z - player->lastRootPosition.value.z;
            } else {
                player->rootMovement.value.x =
                    player->rootPosition.value.x - player->lastRootPosition.value.x;
                player->rootMovement.value.y = 0.0f;
                player->rootMovement.value.z =
                    player->rootPosition.value.z - player->lastRootPosition.value.z;
            }
            player->lastRootPosition.value = player->rootPosition.value;
        }
        if (player->blend->flags & MOTION_BLEND_ACTIVE) {
            if (i == 0) {
                g_motionMatrixStack->Push();
                g_motionMatrixStack->GetTop()->Multiply(control->snapshotMatrix);
                control->snapshotMatrix = *g_motionMatrixStack->GetTop();
                g_motionMatrixStack->Pop();
                if (control->flags & MOTION_CONTROL_SAVE_SNAPSHOT) {
                    control->savedSnapshotMatrix = control->snapshotMatrix;
                } else {
                    MotionMatrixCopyUpper3x3(&control->snapshotMatrix,
                                             &control->savedSnapshotMatrix);
                }
            }
            /* The case without statements is in the original too: the PS2 release compares the type
             * with 2 (0x1868E8), and the GameCube releases have a branch of its own for it
             * (0x80417924 in the USA release). */
            switch (player->blend->type) {
            case ST_MTN_BLEND_TYPE_PARA:
            default:
                break;
            case ST_MTN_BLEND_TYPE_TRANS:
                if ((control->flags & MOTION_CONTROL_REFLECT_LASTMOVED) &&
                    control->rootNode->definition->type == BONE_NODE_ROOT &&
                    (control->rootNode->definition->curveFlags & BONE_CURVES_TRANSLATION)) {
                    combineOffsets = 1;
                }
                break;
            case ST_MTN_BLEND_TYPE_SYNC: {
                int targetIndex = control->playerList.blendTargets[listedIndex];
                if (targetIndex == -1) {
                    break;
                }
                MotionPlayer *target = &control->players[targetIndex];
                if (!(target->flags & MOTION_PLAYER_ACTIVE)) {
                    break;
                }
                Vector3 a;
                Vector3 b;
                Vector3 offset;
                MotionNodeEntry *entry = &control->rootNode->entries[listedIndex];
                float ratio = player->blend->ratio;
                if (entry->isRatioChanged != 0) {
                    ratio = ratio * entry->ratioFactor + entry->ratioOffset;
                }
                a = target->rootMovement.value;
                b = player->rootMovement.value;
                g_motionMatrixStack->Push();
                *g_motionMatrixStack->GetTop() = target->matrix;
                offset.x = ratio * (b.x - a.x);
                offset.y = ratio * (b.y - a.y);
                offset.z = ratio * (b.z - a.z);
                g_motionMatrixStack->GetTop()->Translate(offset);
                target->matrix = *g_motionMatrixStack->GetTop();
                *g_motionMatrixStack->GetTop() = player->matrix;
                ratio = 1.0f - ratio;
                offset.x = ratio * (a.x - b.x);
                offset.y = ratio * (a.y - b.y);
                offset.z = ratio * (a.z - b.z);
                g_motionMatrixStack->GetTop()->Translate(offset);
                player->matrix = *g_motionMatrixStack->GetTop();
                g_motionMatrixStack->Pop();
                player->range.speed =
                    (target->range.speed * (player->range.endFrame - player->range.startFrame)) /
                    (target->range.endFrame - target->range.startFrame);
                break;
            }
            }
        }
    }
    if (combineOffsets) {
        int j;
        int index;
        int otherIndex;
        int pending;
        Vector3 offset;
        Vector3 movement;
        Vector3 reference;

        movement = control->movement.value;
        MotionMatrixTransformDirection(&movement, 0, &movement);
        //! @bug The original does not set reference before the last loop, which reads it unset when
        //! the first active player there has a blend target. Portable builds then leave the matrix
        //! of that player unchanged.
#ifndef SHADOW_MATCHING
        reference = movement;
#endif
        g_motionMatrixStack->Push();
        MotionPlayerList *players = &control->playerList;
        for (i = 0; i < players->count; i++) {
            index = players->listedIndices[i];
            if (index == -1) {
                break;
            }
            s_isDone[index] = 0;
            s_hasBlended[index] = 0;
        }
        do {
            for (i = 0, pending = 0; i < players->count; i++) {
                index = players->listedIndices[i];
                if (index == -1) {
                    break;
                }
                if (pending && players->blendTargets[index] == -1) {
                    s_isWaiting[index] = 1;
                    continue;
                }
                for (j = i + 1, s_isWaiting[index] = 0; j < players->count; j++) {
                    otherIndex = players->listedIndices[j];
                    if (otherIndex == -1) {
                        break;
                    }
                    if (s_isDone[otherIndex] != 0) {
                        continue;
                    }
                    if (players->blendTargets[otherIndex] == index) {
                        s_isWaiting[index] = 1;
                        pending = 1;
                        break;
                    }
                }
            }
            for (i = 0; i < players->count; i++) {
                index = players->listedIndices[i];
                if (index == -1) {
                    break;
                }
                if (s_isDone[index] != 0) {
                    continue;
                }
                player = &control->players[index];
                offset = player->rootMovement.value;
                *g_motionMatrixStack->GetTop() = player->matrix;
                MotionMatrixTransformDirection(&offset, 0, &offset);
                if (s_isWaiting[index] != 0) {
                    if (s_hasBlended[index] == 0) {
                        s_blendedVectors[index] = offset;
                        s_hasBlended[index] = 1;
                    }
                    continue;
                }
                s_isDone[index] = 1;
                Vector3 *value;
                Vector3 *destination;
                Vector3 *previous;
                otherIndex = players->blendTargets[index];
                if (otherIndex == -1) {
                    destination = previous = &s_blendedVectors[index];
                } else {
                    destination = previous = &s_blendedVectors[otherIndex];
                    s_hasBlended[otherIndex] = 1;
                }
                if (s_hasBlended[index] != 0) {
                    value = &s_blendedVectors[index];
                } else {
                    value = &offset;
                }
                if ((player->blend->flags & MOTION_BLEND_ACTIVE) && otherIndex != -1) {
                    MotionNodeEntry *entry = &control->rootNode->entries[index];
                    float ratio = player->blend->ratio;
                    if (entry->isRatioChanged != 0) {
                        ratio = ratio * entry->ratioFactor + entry->ratioOffset;
                    }
                    InterpolateVector(destination, value, previous, ratio);
                } else {
                    *destination = *value;
                }
            }
        } while (pending);
        for (i = 0; i < control->playerList.count; i++) {
            listedIndex = control->playerList.listedIndices[i];
            if (listedIndex == -1) {
                break;
            }
            player = &control->players[listedIndex];
            if (!(player->flags & MOTION_PLAYER_ACTIVE)) {
                continue;
            }
            if (i == 0) {
                g_motionMatrixStack->GetTop()->SetIdentity();
                g_motionMatrixStack->GetTop()->Translate(movement);
                g_motionMatrixStack->GetTop()->Multiply(control->snapshotMatrix);
                control->snapshotMatrix = *g_motionMatrixStack->GetTop();
            }
            if (control->playerList.blendTargets[listedIndex] == -1) {
                reference = s_blendedVectors[listedIndex];
            }
            offset.x = movement.x - reference.x;
            offset.y = movement.y - reference.y;
            offset.z = movement.z - reference.z;
            g_motionMatrixStack->GetTop()->SetIdentity();
            g_motionMatrixStack->GetTop()->Translate(offset);
            g_motionMatrixStack->GetTop()->Multiply(player->matrix);
            player->matrix = *g_motionMatrixStack->GetTop();
        }
        g_motionMatrixStack->Pop();
    }
    g_motionMatrixStack->Pop();
    for (i = 0; i < control->playerList.count; i++) {
        player = &control->players[i];
        player->requestedMotionId = 0;
        player->requestedRange.startFrame = -1.0f;
        player->requestedRange.endFrame = -1.0f;
        player->requestedRange.speed = player->range.speed;
        player->requestedRange.currentFrame = -1.0f;
        if (player->stateFlags & MOTION_PLAYER_REQUEST_NODE_RATIOS) {
            MotionResetRequestedNodeBlendRatios(control->rootNode, i);
        }
        player->stateFlags = 0;
    }
    control->flags &= 0xFFFFFF;
    /* cppcheck-suppress memsetClassFloat ; 0.0f is all zero bits */
    memset(&control->translation.value, 0, sizeof(Vector3));
}

/* stMtnRequestMotion for the player of id 0, without MOTION_PLAYER_KEEP_OTHERS (name inferred). */
void stMtnRequestSingleMotion(_stMtnPlayWork *control, unsigned short motionId) {
    MotionPlayer *player;

    if (control == 0 || motionId == 0) {
        return;
    }
    player = FindPlayer(control, 0);
    if (player == 0) {
        return;
    }
    player->requestedMotionId = motionId;
    player->stateFlags |= MOTION_PLAYER_REQUESTED;
    player->stateFlags |= MOTION_PLAYER_REQUEST_MOTION;
}

void stMtnRequestMotion(_stMtnPlayWork *control, int id, unsigned short motionId) {
    MotionPlayer *player;

    if (control == 0 || motionId == 0) {
        return;
    }
    /* The original tests the control a second time (0x80417504); the Xbox and PS2 releases have the
     * second test too. */
    if (control == 0) {
        return;
    }
    player = FindPlayer(control, id);
    if (player == 0) {
        return;
    }
    player->requestedMotionId = motionId;
    player->stateFlags |= MOTION_PLAYER_REQUESTED;
    player->stateFlags |= MOTION_PLAYER_REQUEST_MOTION;
    player->stateFlags |= MOTION_PLAYER_KEEP_OTHERS;
}

/* Sets the position and the rotation (angles) of the control, and its matrix to the rotation.
 * rotationOrder is not a RotateOrder: the rotation turns a vector in the order ROTATE_ORDER_ZXY for
 * 1 and ROTATE_ORDER_XYZ for every other value. A null rotation stops after the position. */
void stMtnSetPositionAndRotation(_stMtnPlayWork *control, const Vector3 *position,
                                 const Vector3 *rotation, int rotationOrder) {
    if (control == 0) {
        return;
    }
    if (position != 0) {
        control->position.value = *position;
    }
    if (rotation == 0) {
        return;
    }
    control->rotation.value = *rotation;

    g_motionMatrixStack->Push();
    g_motionMatrixStack->GetTop()->SetIdentity();
    if (rotationOrder != 1) {
        g_motionMatrixStack->GetTop()->RotateZ(rotation->z);
        g_motionMatrixStack->GetTop()->RotateY(rotation->y);
        g_motionMatrixStack->GetTop()->RotateX(rotation->x);
    } else {
        g_motionMatrixStack->GetTop()->RotateY(rotation->y);
        g_motionMatrixStack->GetTop()->RotateX(rotation->x);
        g_motionMatrixStack->GetTop()->RotateZ(rotation->z);
    }
    control->matrix = *g_motionMatrixStack->GetTop();
    g_motionMatrixStack->Pop();
}

/* The same as stMtnSetMatrix without setting the position. */
void stMtnSetRotationMatrix(_stMtnPlayWork *control, const Matrix34 *matrix) {
    if (control != 0 && matrix != 0) {
        control->rotation.value.x = 0.0f;
        control->rotation.value.y = 0.0f;
        control->rotation.value.z = 0.0f;
        control->matrix = *matrix;
        control->matrix.values[0][3] = 0.0f;
        control->matrix.values[1][3] = 0.0f;
        control->matrix.values[2][3] = 0.0f;
    }
}

/* Sets the position of the control to the translation of a matrix, zeroes the angles and copies the
 * matrix without its translation. */
void stMtnSetMatrix(_stMtnPlayWork *control, const Matrix34 *matrix) {
    if (control != 0 && matrix != 0) {
        control->position.value.x = matrix->values[0][3];
        control->position.value.y = matrix->values[1][3];
        control->position.value.z = matrix->values[2][3];
        control->rotation.value.x = 0.0f;
        control->rotation.value.y = 0.0f;
        control->rotation.value.z = 0.0f;
        control->matrix = *matrix;
        control->matrix.values[0][3] = 0.0f;
        control->matrix.values[1][3] = 0.0f;
        control->matrix.values[2][3] = 0.0f;
    }
}

/* Lets the next motion of a player start at a position and with a rotation (angles), either of
 * which may be null, and not where the control stands. The rotation is made as in
 * stMtnSetPositionAndRotation.
 *
 * Nothing calls this function and the next two, so the linker removed them from the game. The North
 * American Xbox release has them (0x36C2A0, 0x36C420 and 0x36C4F0). The names are inferred. */
void stMtnRequestPositionAndRotation(_stMtnPlayWork *control, int id, const Vector3 *position,
                                     const Vector3 *rotation, int rotationOrder) {
    MotionPlayer *player;

    if (control == 0) {
        return;
    }
    player = FindPlayer(control, id);
    if (player == 0) {
        return;
    }
    if (position != 0) {
        player->startPosition.value = *position;
        player->stateFlags |= MOTION_PLAYER_REQUEST_POSITION;
    }
    if (rotation == 0) {
        return;
    }
    player->startRotation.value = *rotation;

    g_motionMatrixStack->Push();
    g_motionMatrixStack->GetTop()->SetIdentity();
    if (rotationOrder != 1) {
        g_motionMatrixStack->GetTop()->RotateZ(rotation->z);
        g_motionMatrixStack->GetTop()->RotateY(rotation->y);
        g_motionMatrixStack->GetTop()->RotateX(rotation->x);
    } else {
        g_motionMatrixStack->GetTop()->RotateY(rotation->y);
        g_motionMatrixStack->GetTop()->RotateX(rotation->x);
        g_motionMatrixStack->GetTop()->RotateZ(rotation->z);
    }
    player->startMatrix = *g_motionMatrixStack->GetTop();
    g_motionMatrixStack->Pop();
    player->stateFlags |= MOTION_PLAYER_REQUEST_ROTATION;
}

/* The same with the rotation of a matrix, whose translation is not used, and without a position. */
void stMtnRequestRotationMatrix(_stMtnPlayWork *control, int id, const Matrix34 *matrix) {
    MotionPlayer *player;

    if (control == 0) {
        return;
    }
    player = FindPlayer(control, id);
    if (player == 0 || matrix == 0) {
        return;
    }
    player->startRotation.value.x = 0.0f;
    player->startRotation.value.y = 0.0f;
    player->startRotation.value.z = 0.0f;
    player->startMatrix = *matrix;
    player->startMatrix.values[0][3] = 0.0f;
    player->startMatrix.values[1][3] = 0.0f;
    player->startMatrix.values[2][3] = 0.0f;
    player->stateFlags |= MOTION_PLAYER_REQUEST_ROTATION;
}

/* The same with the translation and the rotation of a matrix. */
void stMtnRequestMatrix(_stMtnPlayWork *control, int id, const Matrix34 *matrix) {
    MotionPlayer *player;

    if (control == 0) {
        return;
    }
    player = FindPlayer(control, id);
    if (player == 0 || matrix == 0) {
        return;
    }
    player->startPosition.value.x = matrix->values[0][3];
    player->startPosition.value.y = matrix->values[1][3];
    player->startPosition.value.z = matrix->values[2][3];
    player->stateFlags |= MOTION_PLAYER_REQUEST_POSITION;
    player->startRotation.value.x = 0.0f;
    player->startRotation.value.y = 0.0f;
    player->startRotation.value.z = 0.0f;
    player->startMatrix = *matrix;
    player->startMatrix.values[0][3] = 0.0f;
    player->startMatrix.values[1][3] = 0.0f;
    player->startMatrix.values[2][3] = 0.0f;
    player->stateFlags |= MOTION_PLAYER_REQUEST_ROTATION;
}

/* Reads, sets or clears one of sixteen flags of a control (11 to 15) or of the player of an id (0
 * to 10) and returns whether the flag was set before. Flags 3 to 6 and 8 to 10 can only be read.
 * Two flags set and clear another bit than the one they read, as the original does:
 * ST_MTN_FLG_PUSH_ALL reads the control's bit 0x4000 but changes MOTION_CONTROL_PUSH_ALL, and
 * ST_MTN_FLG_MIRROR reads MOTION_PLAYER_MIRROR but changes MOTION_PLAYER_REQUEST_MIRROR. */
int stMtnControlWorkFlag(_stMtnPlayWork *control, int id, int flag, int action) {
    int result = 0;
    MotionPlayer *player;

    if (control == 0 || flag >= 16) {
        return 0;
    }
    switch (flag) {
    case ST_MTN_FLG_Y_MOVE:
        result = (control->flags & MOTION_CONTROL_Y_MOVE) != 0;
        switch (action) {
        case ST_MTN_FLAG_CTRL_SET:
            control->flags |= MOTION_CONTROL_Y_MOVE;
            break;
        case ST_MTN_FLAG_CTRL_CLR:
            control->flags &= ~MOTION_CONTROL_Y_MOVE;
            break;
        }
        return result;
    case ST_MTN_FLG_CALCMAT_SKIP:
        result = (control->flags & MOTION_CONTROL_CALCMAT_SKIP) != 0;
        switch (action) {
        case ST_MTN_FLAG_CTRL_SET:
            control->flags |= MOTION_CONTROL_CALCMAT_SKIP;
            break;
        case ST_MTN_FLAG_CTRL_CLR:
            control->flags &= ~MOTION_CONTROL_CALCMAT_SKIP;
            break;
        }
        return result;
    case ST_MTN_FLG_REFLECT_LASTMOVED:
        result = (control->flags & MOTION_CONTROL_REFLECT_LASTMOVED) != 0;
        switch (action) {
        case ST_MTN_FLAG_CTRL_SET:
            control->flags |= MOTION_CONTROL_REFLECT_LASTMOVED;
            break;
        case ST_MTN_FLAG_CTRL_CLR:
            control->flags &= ~MOTION_CONTROL_REFLECT_LASTMOVED;
            break;
        }
        return result;
    case ST_MTN_FLG_PUSH_ALL:
        result = (control->flags & 0x4000) != 0;
        switch (action) {
        case ST_MTN_FLAG_CTRL_SET:
            control->flags |= MOTION_CONTROL_PUSH_ALL;
            break;
        case ST_MTN_FLAG_CTRL_CLR:
            control->flags &= ~MOTION_CONTROL_PUSH_ALL;
            break;
        }
        return result;
    case 15:
        result = (control->flags & MOTION_CONTROL_WHOLE_FRAMES) != 0;
        switch (action) {
        case ST_MTN_FLAG_CTRL_SET:
            control->flags |= MOTION_CONTROL_WHOLE_FRAMES;
            break;
        case ST_MTN_FLAG_CTRL_CLR:
            control->flags &= ~MOTION_CONTROL_WHOLE_FRAMES;
            break;
        }
        return result;
    }

    player = FindPlayer(control, id);
    if (player == 0) {
        return 0;
    }
    switch (flag) {
    case ST_MTN_FLG_NOTMOVE:
        result = (player->flags & MOTION_PLAYER_NOTMOVE) != 0;
        switch (action) {
        case ST_MTN_FLAG_CTRL_SET:
            player->flags |= MOTION_PLAYER_NOTMOVE;
            player->stateFlags |= MOTION_PLAYER_NOTMOVE_CHANGED;
            break;
        case ST_MTN_FLAG_CTRL_CLR:
            player->flags &= ~MOTION_PLAYER_NOTMOVE;
            player->stateFlags |= MOTION_PLAYER_NOTMOVE_CHANGED;
            break;
        }
        break;
    case ST_MTN_FLG_LOOP:
        result = (player->flags & MOTION_PLAYER_LOOP) != 0;
        switch (action) {
        case ST_MTN_FLAG_CTRL_SET:
            player->flags |= MOTION_PLAYER_LOOP;
            player->stateFlags |= MOTION_PLAYER_LOOP_CHANGED;
            break;
        case ST_MTN_FLAG_CTRL_CLR:
            player->flags &= ~MOTION_PLAYER_LOOP;
            player->stateFlags |= MOTION_PLAYER_LOOP_CHANGED;
            break;
        }
        break;
    case ST_MTN_FLG_PLACE:
        result = (player->stateFlags & MOTION_PLAYER_PLACE) != 0;
        switch (action) {
        case ST_MTN_FLAG_CTRL_SET:
            player->stateFlags |= MOTION_PLAYER_PLACE;
            break;
        case ST_MTN_FLAG_CTRL_CLR:
            player->stateFlags &= ~MOTION_PLAYER_PLACE;
            break;
        }
        break;
    case 3:
        result = (player->flags & MOTION_PLAYER_ENDED) != 0;
        break;
    case 4:
        result = (player->flags & MOTION_PLAYER_ACTIVE) != 0;
        break;
    case 5:
        result = player->blend->flags & MOTION_BLEND_ACTIVE;
        break;
    case 6:
        result = (player->flags & MOTION_PLAYER_BLEND_ENDED) != 0;
        break;
    case ST_MTN_FLG_MIRROR:
        result = (player->flags & MOTION_PLAYER_MIRROR) != 0;
        switch (action) {
        case ST_MTN_FLAG_CTRL_SET:
            player->stateFlags |= MOTION_PLAYER_REQUEST_MIRROR;
            break;
        case ST_MTN_FLAG_CTRL_CLR:
            player->stateFlags &= ~MOTION_PLAYER_REQUEST_MIRROR;
            break;
        }
        break;
    case 8:
        result = (player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) != 0;
        break;
    case 9:
        result = (player->stateFlags & MOTION_PLAYER_REQUEST_MOTION) != 0;
        break;
    case 10:
        result = (player->flags & MOTION_PLAYER_STARTED) != 0;
        break;
    }
    return result;
}

void stMtnRequestStartFrame(_stMtnPlayWork *control, int id, float frame) {
    MotionPlayer *player;

    if (control == 0) {
        return;
    }
    player = FindPlayer(control, id);
    if (player == 0) {
        return;
    }
    player->requestedRange.startFrame = frame;
    player->stateFlags |= MOTION_PLAYER_REQUESTED;
    player->stateFlags |= MOTION_PLAYER_REQUEST_START_FRAME;
}

void stMtnRequestEndFrame(_stMtnPlayWork *control, int id, float frame) {
    MotionPlayer *player;

    if (control == 0) {
        return;
    }
    player = FindPlayer(control, id);
    if (player == 0) {
        return;
    }
    player->requestedRange.endFrame = frame;
    player->stateFlags |= MOTION_PLAYER_REQUESTED;
    player->stateFlags |= MOTION_PLAYER_REQUEST_END_FRAME;
}

void stMtnRequestCurrentFrame(_stMtnPlayWork *control, int id, float frame) {
    MotionPlayer *player;

    if (control == 0) {
        return;
    }
    player = FindPlayer(control, id);
    if (player == 0) {
        return;
    }
    player->requestedRange.currentFrame = frame;
    player->stateFlags |= MOTION_PLAYER_REQUESTED;
    player->stateFlags |= MOTION_PLAYER_REQUEST_CURRENT_FRAME;
}

void stMtnRequestFrameSpeed(_stMtnPlayWork *control, int id, float speed) {
    MotionPlayer *player;

    if (control == 0) {
        return;
    }
    player = FindPlayer(control, id);
    if (player == 0) {
        return;
    }
    player->requestedRange.speed = speed;
    player->stateFlags |= MOTION_PLAYER_REQUESTED;
    player->stateFlags |= MOTION_PLAYER_REQUEST_SPEED;
}

/* Takes a player for a motion that is to be blended in and gives it the id 0 (behaviour inferred):
 * one that is not listed, or else a listed one that has MOTION_BLEND_PUSHED in its blend and does
 * not have MOTION_PLAYER_REQUEST_BLEND. When there is none, the first group of listed players gets
 * that flag and loses its ids, and its first player is taken; none is taken when the target is in
 * that group. With MOTION_CONTROL_PUSH_ALL a blend of the type TRANS always takes a listed player
 * in this way, and the group then ends only before a player with MOTION_PLAYER_REQUEST_BLEND.
 *
 * A blend of the type TRANS is listed at the end. The other types blend into the player of the id
 * target (its index goes to blendTargets), and the player is listed behind the one of the id last:
 * the target itself, or a player that is blended into it already. Returns whether a player was
 * taken. */
int stMtnPrepareBlendWithTarget(_stMtnPlayWork *control, MotionBlendType type, int target,
                                int last) {
    int found = 0;
    int needsPlayer = 0;
    int reusePlayer = 0;
    int index;
    MotionBlendType playerType = ST_MTN_BLEND_TYPE_NONE;
    int i;
    int position;
    int listedIndex;
    int reached;
    int carried;
    MotionPlayer *player;

    if (control == 0) {
        return 0;
    }
    if (target < 0) {
        target = 0;
    }
    if (last < 0) {
        last = target;
    }
    for (i = 0, index = -1; i < control->playerList.count; i++) {
        for (position = 0; position < control->playerList.count * 2; position++) {
            if (control->playerList.listedIndices[position] == i ||
                control->playerList.listedIndices[position] == -1) {
                break;
            }
        }
        if (control->playerList.listedIndices[position] == -1) {
            index = i;
            break;
        }
    }
    if (index == -1) {
        for (i = 0; i < control->playerList.count; i++) {
            listedIndex = control->playerList.listedIndices[i];
            if (listedIndex == -1) {
                break;
            }
            player = &control->players[listedIndex];
            if ((player->blend->flags & MOTION_BLEND_PUSHED) &&
                !(player->stateFlags & MOTION_PLAYER_REQUEST_BLEND)) {
                index = listedIndex;
                reusePlayer = 1;
                break;
            }
        }
    }

    switch (type) {
    default:
        return 0;
    case ST_MTN_BLEND_TYPE_SYNC:
    case ST_MTN_BLEND_TYPE_PARA:
        target = control->playerList.playerIndexOfId[target];
        if (target == -1) {
            return 0;
        }
        last = control->playerList.playerIndexOfId[last];
        if (last == -1) {
            return 0;
        }
        if (target != last && target != control->playerList.blendTargets[last]) {
            return 0;
        }
        if (index == -1) {
            needsPlayer = 1;
            for (i = 0, position = -1; i < control->playerList.count * 2; i++) {
                listedIndex = control->playerList.listedIndices[i];
                if (listedIndex == -1) {
                    break;
                }
                if (listedIndex == target) {
                    position = i;
                }
            }
            if (position == -1) {
                return 0;
            }
            for (i = 0, found = 0; i < control->playerList.count * 2; i++) {
                listedIndex = control->playerList.listedIndices[i];
                if (listedIndex == -1) {
                    break;
                }
                player = &control->players[listedIndex];
                if (found) {
                    if (player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) {
                        break;
                    }
                    if (!(player->blend->flags & MOTION_BLEND_ACTIVE)) {
                        break;
                    }
                    /* The original tests the flag again, here and in three places below: the Xbox
                     * release has both tests (0x36CF5B and 0x36CF70). */
                    if ((player->blend->flags & MOTION_BLEND_ACTIVE) &&
                        player->blend->type == ST_MTN_BLEND_TYPE_TRANS) {
                        break;
                    }
                }
                if (player->blend->flags & MOTION_BLEND_PUSHED) {
                    continue;
                }
                if (player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) {
                    break;
                }
                if (!(player->blend->flags & MOTION_BLEND_ACTIVE)) {
                    found = 1;
                } else if ((player->blend->flags & MOTION_BLEND_ACTIVE) &&
                           player->blend->type == ST_MTN_BLEND_TYPE_TRANS) {
                    found = 1;
                }
                if (found && i == position) {
                    needsPlayer = 0;
                    break;
                }
            }
        }
        break;
    case ST_MTN_BLEND_TYPE_TRANS:
        if (control->flags & MOTION_CONTROL_PUSH_ALL) {
            needsPlayer = 1;
        } else if (index == -1) {
            needsPlayer = 1;
        }
        break;
    }

    if (needsPlayer) {
        for (i = 0, found = 0; i < control->playerList.count; i++) {
            listedIndex = control->playerList.listedIndices[i];
            if (listedIndex == -1) {
                break;
            }
            player = &control->players[listedIndex];
            if (found) {
                if (player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) {
                    break;
                }
                if (!(control->flags & MOTION_CONTROL_PUSH_ALL)) {
                    if (!(player->blend->flags & MOTION_BLEND_ACTIVE)) {
                        break;
                    }
                    if ((player->blend->flags & MOTION_BLEND_ACTIVE) &&
                        player->blend->type == ST_MTN_BLEND_TYPE_TRANS) {
                        break;
                    }
                }
            }
            if (player->blend->flags & MOTION_BLEND_PUSHED) {
                continue;
            }
            if (player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) {
                break;
            }
            if (control->flags & MOTION_CONTROL_PUSH_ALL) {
                found = 1;
            } else if (!(player->blend->flags & MOTION_BLEND_ACTIVE)) {
                found = 1;
            } else if ((player->blend->flags & MOTION_BLEND_ACTIVE) &&
                       player->blend->type == ST_MTN_BLEND_TYPE_TRANS) {
                found = 1;
            }
            if (found) {
                player->blend->flags |= MOTION_BLEND_PUSHED;
                player->flags &= ~MOTION_PLAYER_NOTMOVE;
                player->flags &= ~MOTION_PLAYER_LOOP;
                player->stateFlags &= ~MOTION_PLAYER_NOTMOVE_CHANGED;
                player->stateFlags &= ~MOTION_PLAYER_LOOP_CHANGED;
                for (position = 0; position < control->playerList.count; position++) {
                    if (control->playerList.playerIndexOfId[position] == -1) {
                        break;
                    }
                    if (control->playerList.playerIndexOfId[position] == listedIndex) {
                        control->playerList.playerIndexOfId[position] = -1;
                        for (; position < control->playerList.count - 1; position++) {
                            control->playerList.playerIndexOfId[position] =
                                control->playerList.playerIndexOfId[position + 1];
                            control->playerList.playerIndexOfId[position + 1] = -1;
                        }
                        break;
                    }
                }
            }
        }
        if (!found) {
            return 0;
        }
        for (i = 0; i < control->playerList.count; i++) {
            listedIndex = control->playerList.listedIndices[i];
            if (listedIndex == -1) {
                break;
            }
            player = &control->players[listedIndex];
            if ((player->blend->flags & MOTION_BLEND_PUSHED) &&
                !(player->stateFlags & MOTION_PLAYER_REQUEST_BLEND)) {
                index = listedIndex;
                reusePlayer = 1;
                break;
            }
        }
    }
    if (index == -1) {
        return 0;
    }

    switch (type) {
    default:
        return 0;
    case ST_MTN_BLEND_TYPE_SYNC:
    case ST_MTN_BLEND_TYPE_PARA:
        if (type == ST_MTN_BLEND_TYPE_SYNC && target != last) {
            return 0;
        }
        player = &control->players[target];
        if (player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) {
            playerType = player->blend->requestedType;
        } else if (player->blend->flags & MOTION_BLEND_ACTIVE) {
            playerType = player->blend->type;
        }
        if (playerType == ST_MTN_BLEND_TYPE_SYNC) {
            return 0;
        }
        for (i = 0, reached = 0; i < control->playerList.count * 2; i++) {
            listedIndex = control->playerList.listedIndices[i];
            if (listedIndex == -1) {
                break;
            }
            player = &control->players[listedIndex];
            if (player->blend->flags & MOTION_BLEND_PUSHED) {
                continue;
            }
            playerType = ST_MTN_BLEND_TYPE_NONE;
            if (player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) {
                if (control->playerList.blendTargets[listedIndex + control->playerList.count] ==
                    target) {
                    playerType = player->blend->requestedType;
                }
            } else if (player->blend->flags & MOTION_BLEND_ACTIVE) {
                if (control->playerList.blendTargets[listedIndex] == target) {
                    playerType = player->blend->type;
                }
            }
            if (playerType == ST_MTN_BLEND_TYPE_SYNC) {
                if (type == ST_MTN_BLEND_TYPE_SYNC) {
                    return 0;
                }
                if (reached) {
                    break;
                }
            }
            if (listedIndex == last) {
                reached = 1;
            }
        }
        for (i = 0, position = -1; i < control->playerList.count * 2; i++) {
            if (control->playerList.listedIndices[i] == -1) {
                break;
            }
            if (control->playerList.listedIndices[i] == last) {
                position = i;
            }
        }
        for (i = position + 1, carried = index; i < control->playerList.count * 2; i++) {
            listedIndex = control->playerList.listedIndices[i];
            control->playerList.listedIndices[i] = carried;
            carried = listedIndex;
            if (carried == -1) {
                break;
            }
        }
        if (reusePlayer) {
            control->playerList.blendTargets[index + control->playerList.count] = target;
        } else {
            control->playerList.blendTargets[index] = target;
        }
        break;
    case ST_MTN_BLEND_TYPE_TRANS:
        for (i = 0; i < control->playerList.count * 2; i++) {
            if (control->playerList.listedIndices[i] == -1) {
                control->playerList.listedIndices[i] = index;
                break;
            }
        }
        if (reusePlayer) {
            control->playerList.blendTargets[index + control->playerList.count] = -1;
        } else {
            control->playerList.blendTargets[index] = -1;
        }
        break;
    }

    for (i = 0, carried = index; i < control->playerList.count; i++) {
        listedIndex = control->playerList.playerIndexOfId[i];
        control->playerList.playerIndexOfId[i] = carried;
        carried = listedIndex;
        if (carried == -1) {
            break;
        }
    }
    player = &control->players[index];
    player->blend->requestedType = type;
    player->blend->frames = 0.0f;
    player->blend->speed = 1.0f;
    player->stateFlags |= MOTION_PLAYER_REQUESTED;
    player->stateFlags |= MOTION_PLAYER_REQUEST_MOTION;
    player->stateFlags |= MOTION_PLAYER_REQUEST_BLEND;
    return 1;
}

int stMtnAbortBlend(_stMtnPlayWork *control, int id) {
    int index;
    MotionPlayer *player;
    int listedIndex;
    int i, j;
    int position;
    MotionBlendType type = ST_MTN_BLEND_TYPE_NONE;

    if (control == 0) {
        return 0;
    }
    index = control->playerList.playerIndexOfId[id];
    if (index == -1) {
        return 0;
    }
    player = &control->players[index];
    if (player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) {
        type = player->blend->requestedType;
    } else if (player->blend->flags & MOTION_BLEND_ACTIVE) {
        type = player->blend->type;
    }
    for (i = 0, position = -1; i < control->playerList.count * 2; i++) {
        listedIndex = control->playerList.listedIndices[i];
        if (listedIndex == -1) {
            break;
        }
        if (listedIndex == index) {
            position = i;
        }
    }
    if (position == -1) {
        return 0;
    }

    switch (type) {
    default:
        return 0;
    case ST_MTN_BLEND_TYPE_SYNC:
    case ST_MTN_BLEND_TYPE_PARA:
        if (player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) {
            player->stateFlags &= ~MOTION_PLAYER_REQUEST_MOTION;
            player->stateFlags &= ~MOTION_PLAYER_REQUEST_BLEND;
            control->playerList.blendTargets[index + control->playerList.count] = -1;
        } else if (player->blend->flags & MOTION_BLEND_ACTIVE) {
            player->flags &= ~MOTION_PLAYER_ACTIVE;
            player->flags &= ~MOTION_PLAYER_NOTMOVE;
            player->flags &= ~MOTION_PLAYER_LOOP;
            player->stateFlags &= ~MOTION_PLAYER_NOTMOVE_CHANGED;
            player->stateFlags &= ~MOTION_PLAYER_LOOP_CHANGED;
            if (player->flags & MOTION_PLAYER_NODE_RATIOS) {
                MotionResetNodeBlendRatios(control->rootNode, index);
                player->flags &= ~MOTION_PLAYER_NODE_RATIOS;
            }
            if (player->motionId != 0) {
                MotionResourceReleaseInstance(player->motionId);
            }
            control->playerList.blendTargets[index] = -1;
        }
        for (i = 0; i < control->playerList.count * 2; i++) {
            listedIndex = control->playerList.listedIndices[i];
            if (listedIndex == -1) {
                break;
            }
            if (i >= position) {
                control->playerList.listedIndices[i] = -1;
                if (i != position) {
                    control->playerList.listedIndices[i - 1] = listedIndex;
                }
            }
        }
        for (i = 0; i < control->playerList.count; i++) {
            if (control->playerList.playerIndexOfId[i] == -1) {
                break;
            }
            if (index == control->playerList.playerIndexOfId[i]) {
                control->playerList.playerIndexOfId[i] = -1;
                for (; i < control->playerList.count - 1; i++) {
                    control->playerList.playerIndexOfId[i] =
                        control->playerList.playerIndexOfId[i + 1];
                    control->playerList.playerIndexOfId[i + 1] = -1;
                }
                break;
            }
        }
        break;
    case ST_MTN_BLEND_TYPE_TRANS:
        for (i = 0; i < control->playerList.count * 2; i++) {
            listedIndex = control->playerList.listedIndices[i];
            if (listedIndex == -1) {
                break;
            }
            player = &control->players[listedIndex];
            control->playerList.listedIndices[i] = -1;
            if (i >= position) {
                if (i == position) {
                    player->stateFlags &= ~MOTION_PLAYER_REQUEST_BLEND;
                    player->blend->flags &= ~MOTION_BLEND_PUSHED;
                }
                control->playerList.listedIndices[i - position] = listedIndex;
            } else {
                if (!(player->blend->flags & MOTION_BLEND_PUSHED)) {
                    player->flags &= ~MOTION_PLAYER_ACTIVE;
                    player->flags &= ~MOTION_PLAYER_NOTMOVE;
                    player->flags &= ~MOTION_PLAYER_LOOP;
                    player->stateFlags &= ~MOTION_PLAYER_NOTMOVE_CHANGED;
                    player->stateFlags &= ~MOTION_PLAYER_LOOP_CHANGED;
                    if (player->flags & MOTION_PLAYER_NODE_RATIOS) {
                        MotionResetNodeBlendRatios(control->rootNode, listedIndex);
                        player->flags &= ~MOTION_PLAYER_NODE_RATIOS;
                    }
                    if (player->motionId != 0) {
                        MotionResourceReleaseInstance(player->motionId);
                    }
                    for (j = 0; j < control->playerList.count; j++) {
                        if (control->playerList.playerIndexOfId[j] == -1) {
                            break;
                        }
                        if (listedIndex == control->playerList.playerIndexOfId[j]) {
                            control->playerList.playerIndexOfId[j] = -1;
                            for (; j < control->playerList.count - 1; j++) {
                                control->playerList.playerIndexOfId[j] =
                                    control->playerList.playerIndexOfId[j + 1];
                                control->playerList.playerIndexOfId[j + 1] = -1;
                            }
                            break;
                        }
                    }
                }
                player->blend->flags &= ~MOTION_BLEND_PUSHED;
            }
        }
        break;
    }
    return 1;
}

/* Sets the frames of the blend of a player; a negative number is ignored. */
void stMtnRequestBlendFrame(_stMtnPlayWork *control, int id, float frames) {
    MotionPlayer *player;

    if (control == 0) {
        return;
    }
    if (frames < 0.0f) {
        return;
    }
    player = FindPlayer(control, id);
    if (player == 0) {
        return;
    }
    player->blend->frames = frames;
}

/* Sets the speed of the blend of a player; a negative speed is ignored. */
void stMtnRequestBlendSpeed(_stMtnPlayWork *control, int id, float speed) {
    MotionPlayer *player;

    if (control == 0) {
        return;
    }
    if (speed < 0.0f) {
        return;
    }
    player = FindPlayer(control, id);
    if (player == 0) {
        return;
    }
    player->blend->speed = speed;
}

/* Sets the ratio of the blend of a player, limited to 0..1 (names inferred): that of the requested
 * blend when there is one of the type SYNC or PARA, otherwise that of the present blend when it has
 * one of these types. */
void stMtnRequestBlendRatio(_stMtnPlayWork *control, int id, float ratio) {
    MotionPlayer *player;

    if (control == 0) {
        return;
    }
    player = FindPlayer(control, id);
    if (player == 0) {
        return;
    }

    if ((player->stateFlags & MOTION_PLAYER_REQUEST_BLEND) &&
        (player->blend->requestedType == ST_MTN_BLEND_TYPE_SYNC ||
         player->blend->requestedType == ST_MTN_BLEND_TYPE_PARA)) {
        player->blend->requestedRatio = ratio;
        if (player->blend->requestedRatio < 0.0f) {
            player->blend->requestedRatio = 0.0f;
        }
        if (player->blend->requestedRatio > 1.0f) {
            player->blend->requestedRatio = 1.0f;
        }
    } else if (player->blend->type == ST_MTN_BLEND_TYPE_SYNC ||
               player->blend->type == ST_MTN_BLEND_TYPE_PARA) {
        player->blend->ratio = ratio;
        if (player->blend->ratio < 0.0f) {
            player->blend->ratio = 0.0f;
        }
        if (player->blend->ratio > 1.0f) {
            player->blend->ratio = 1.0f;
        }
    }
}

/* Requests a factor and an offset for the blend ratio of one node: MotionRequestNodeBlendRatio
 * stores them in the entry of the player for the node with that id. Sets MOTION_PLAYER_REQUESTED
 * and MOTION_PLAYER_REQUEST_NODE_RATIOS in the state of the player. */
void stMtnRequestNodeBlendRatio(_stMtnPlayWork *control, int id, unsigned int nodeId, float factor,
                                float offset) {
    MotionPlayer *player;

    if (control != 0) {
        player = FindPlayer(control, id);
        if (player != 0) {
            MotionRequestNodeBlendRatio(control->rootNode, control->playerList.playerIndexOfId[id],
                                        nodeId, factor, offset);
            player->stateFlags |= MOTION_PLAYER_REQUESTED;
            player->stateFlags |= MOTION_PLAYER_REQUEST_NODE_RATIOS;
        }
    }
}

/* Advances a control by a step (behaviour inferred): its players and then the control as a whole.
 * All of it happens on a matrix pushed onto the matrix stack and set to the identity by
 * Matrix34::SetIdentity, which is popped at the end. */
void stMtnUpdatePlayWork(_stMtnPlayWork *control) {
    if (control == 0) {
        return;
    }

    g_motionMatrixStack->Push();
    g_motionMatrixStack->GetTop()->SetIdentity();
    UpdatePlayers(control);
    MotionApplyPlayerRequests(control);
    MotionAdvancePlayers(control);
    MotionEvaluateTracks(control);
    MotionUpdateTransforms(control);
    MotionFinalizeStep(control);
    g_motionMatrixStack->Pop();
}

/* The transform of the node with an id in the tree of a control, or null. */
MotionTransform *stMtnGetNodeTransform(_stMtnPlayWork *control, unsigned int nodeId) {
    if (control != 0) {
        return MotionFindNodeTransform(control->rootNode, nodeId);
    }
    return 0;
}

/* stMtnGetPosition, stMtnGetRotation and stMtnGetMovement copy one of the vectors of a control. The
 * rotation holds the angles that stMtnSetPositionAndRotation sets. */
void stMtnGetPosition(_stMtnPlayWork *control, Vector3 *vector) {
    if (control == 0 || vector == 0) {
        return;
    }
    *vector = control->position.value;
}

void stMtnGetRotation(_stMtnPlayWork *control, Vector3 *vector) {
    if (control == 0 || vector == 0) {
        return;
    }
    *vector = control->rotation.value;
}

void stMtnGetMovement(_stMtnPlayWork *control, Vector3 *vector) {
    if (control == 0 || vector == 0) {
        return;
    }
    *vector = control->movement.value;
}

/* Copies the range of an active player. */
void stMtnGetRange(_stMtnPlayWork *control, int id, MotionRange *range) {
    MotionPlayer *player;

    if (control == 0 || range == 0) {
        return;
    }
    player = FindActivePlayer(control, id);
    if (player == 0) {
        return;
    }
    range->startFrame = player->range.startFrame;
    range->endFrame = player->range.endFrame;
    range->speed = player->range.speed;
    range->currentFrame = player->range.currentFrame;
}

/* The motion id of an active player, or 0. */
unsigned short stMtnGetMotionId(_stMtnPlayWork *control, int id) {
    MotionPlayer *player;

    if (control == 0) {
        return 0;
    }
    player = FindActivePlayer(control, id);
    if (player == 0) {
        return 0;
    }
    return player->motionId;
}

/* Moves a control by offset: adds it to the translation of every transform, to the position and to
 * the translation since the last step, and to the last position and the root's position only when
 * its root node is the root of the bones (BONE_NODE_ROOT) and has curves for its translation. */
void stMtnTranslate(_stMtnPlayWork *control, const Vector3 *offset) {
    int i;
    MotionTransform *transform;
    BoneNode *definition;

    if (control == 0 || offset == 0) {
        return;
    }

    transform = control->transforms;
    for (i = 0; i < control->transformCount; i++) {
        transform->matrix.values[0][3] += offset->x;
        transform->matrix.values[1][3] += offset->y;
        transform->matrix.values[2][3] += offset->z;
        transform++;
    }

    MotionVectorAdd(&control->translation.value, &control->translation.value, offset);
    definition = control->rootNode->definition;
    if (definition->type == BONE_NODE_ROOT && (definition->curveFlags & BONE_CURVES_TRANSLATION)) {
        MotionVectorAdd(&control->rootPosition.value, &control->rootPosition.value, offset);
        MotionVectorAdd(&control->position.value, &control->position.value, offset);
        MotionVectorAdd(&control->lastPosition.value, &control->lastPosition.value, offset);
    } else {
        MotionVectorAdd(&control->position.value, &control->position.value, offset);
    }
}

/* Like stMtnGetEvent, but looks for the events of one id and copies the data of the next one to
 * destination (MotionResourceFindEvent). It has its own last player. */
int stMtnGetEventData(_stMtnPlayWork *control, int id, unsigned short eventId, void *destination,
                      int repeats) {
    static MotionPlayer *player;
    unsigned short motionId = 0;
    int stopped = 0;
    MotionRange range;
    int result;

    if (control != 0) {
        player = FindActivePlayer(control, id);
        if (player == 0) {
            return 0;
        }
        motionId = player->motionId;
    }
    if (player == 0) {
        return 0;
    }

    range.startFrame = player->range.startFrame;
    range.endFrame = player->range.endFrame;
    range.speed = player->range.speed;
    range.currentFrame = player->range.currentFrame;
    range.speed *= s_speedFactor;
    if (player->flags & MOTION_PLAYER_ZERO_SPEED) {
        if (std::fabs(range.speed) > 0.0f) {
            stopped = 1;
        }
        range.speed = 0.0f;
    } else if (player->flags & MOTION_PLAYER_ENDED) {
        if (player->flags & MOTION_PLAYER_LOOP) {
            if (range.speed >= 0.0f) {
                if (std::fabs(player->previousFrame - range.endFrame) < MOTION_LIMIT_EPSILON) {
                    range.speed += MOTION_LIMIT_EPSILON;
                }
            } else {
                if (std::fabs(player->previousFrame - range.startFrame) < MOTION_LIMIT_EPSILON) {
                    range.speed -= MOTION_LIMIT_EPSILON;
                }
            }
        } else {
            range.speed = range.currentFrame - player->previousFrame;
        }
    }

    result = MotionResourceFindEvent(motionId, eventId, &range, destination, stopped);
    while (repeats-- != 0 && result != 0) {
        result = MotionResourceFindEvent(0, eventId, &range, destination, stopped);
    }
    return result;
}

/* Finds an event that the motion of an active player reaches in this step, with its id and its data
 * (MotionResourceNextEvent; name and behaviour inferred). With a control it starts at the first
 * event of the motion; with null it uses the last player again and goes on behind the event that it
 * found last. MotionResourceNextEvent gets the range of the player with its speed scaled, or
 * changed when a flag of the player asks for it, and whether a moving speed was replaced by 0.
 * While a call returns nonzero, up to repeats further calls without a motion id follow. Returns the
 * last result. */
int stMtnGetEvent(_stMtnPlayWork *control, int id, unsigned short *eventId, void **payload,
                  int repeats) {
    static MotionPlayer *player;
    unsigned short motionId = 0;
    int stopped = 0;
    MotionRange range;
    int result;

    if (control != 0) {
        player = FindActivePlayer(control, id);
        if (player == 0) {
            return 0;
        }
        motionId = player->motionId;
    }
    if (player == 0) {
        return 0;
    }

    range.startFrame = player->range.startFrame;
    range.endFrame = player->range.endFrame;
    range.speed = player->range.speed;
    range.currentFrame = player->range.currentFrame;
    range.speed *= s_speedFactor;
    if (player->flags & MOTION_PLAYER_ZERO_SPEED) {
        if (std::fabs(range.speed) > 0.0f) {
            stopped = 1;
        }
        range.speed = 0.0f;
    } else if (player->flags & MOTION_PLAYER_ENDED) {
        if (player->flags & MOTION_PLAYER_LOOP) {
            if (range.speed >= 0.0f) {
                if (std::fabs(player->previousFrame - range.endFrame) < MOTION_LIMIT_EPSILON) {
                    range.speed += MOTION_LIMIT_EPSILON;
                }
            } else {
                if (std::fabs(player->previousFrame - range.startFrame) < MOTION_LIMIT_EPSILON) {
                    range.speed -= MOTION_LIMIT_EPSILON;
                }
            }
        } else {
            range.speed = range.currentFrame - player->previousFrame;
        }
    }

    result = MotionResourceNextEvent(motionId, eventId, &range, payload, stopped);
    while (repeats-- != 0 && result != 0) {
        result = MotionResourceNextEvent(0, eventId, &range, payload, stopped);
    }
    return result;
}

/* The number of players of a control. */
int stMtnGetPlayerCount(_stMtnPlayWork *control) {
    if (control != 0) {
        return control->playerList.count;
    }
    return 0;
}

/* Sets the function that a step calls for the node with an id, or removes it (null). Returns
 * whether there is such a node. */
int stMtnSetNodeCallback(_stMtnPlayWork *control, unsigned int nodeId, MotionNodeCallback callback,
                         void *argument) {
    if (control != 0) {
        return MotionSetNodeCallback(control->rootNode, nodeId, callback, argument);
    }
    return 0;
}

/* Sets the factor that the speed of every motion is multiplied by (a negative factor becomes 0) and
 * returns the previous one. The game sets it to the length of a frame in units of 1/60 s. */
float stMtnSetSpeedFactor(float scale) {
    float previous = s_speedFactor;

    if (scale < 0.0f) {
        scale = 0.0f;
    }
    s_speedFactor = scale;
    return previous;
}
