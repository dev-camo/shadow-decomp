/* RenderWare hierarchical animation (plugin ID 0x11E): the standard keyframe scheme, which turns a
 * keyframe into a matrix, interpolates and blends keyframes (spherical interpolation of their
 * rotations, linear of their translations), streams them and offsets them. */
#include "rw/rphanim.h"
#include "rw/rwmath.h"

/* Sets result to sin(x) by the degree-13 fdlibm kernel polynomial (odd terms through x^13).
 *
 * Matching workaround: a macro instead of a function, so that its temporaries are the caller's.
 * An equivalent static inline function changes 37 words each in RpHAnimKeyFrameInterpolate and
 * RpHAnimKeyFrameBlend. Keeping the sine and its reciprocal in separate locals changes 22 words in
 * each function. Revisit if the original sine implementation is found. */
#define RwSinMacro(result, x)                                                                      \
    do {                                                                                           \
        RwReal x_ = (x);                                                                           \
        RwReal x2_ = x_ * x_;                                                                      \
                                                                                                   \
        (result) =                                                                                 \
            x_ + x2_ * x_ *                                                                        \
                     (-0.16666667f +                                                               \
                      x2_ * (0.008333334f +                                                        \
                             x2_ * (-0.0001984127f + x2_ * (0.0000027557314f +                     \
                                                            x2_ * (-0.00000002505076f +            \
                                                                   x2_ * 0.0000000001589691f))))); \
    } while (0)

/* Interpolates the rotation (spherically) and translation (linearly) of two keyframes by weight.
 * When the rotations are more than half a turn apart, in2's is negated in place first. The weight
 * is overwritten: it ends as the factor of in2's rotation (the factor of in1's is scale1). */
#define HAnimKeyFrameLerpMacro(out, in1, in2, weight)                                              \
    do {                                                                                           \
        RwReal cosOmega;                                                                           \
        RwReal scale1;                                                                             \
                                                                                                   \
        cosOmega = (in1)->q.imag.x * (in2)->q.imag.x + (in1)->q.imag.y * (in2)->q.imag.y +         \
                   (in1)->q.imag.z * (in2)->q.imag.z + (in1)->q.real * (in2)->q.real;              \
                                                                                                   \
        (out)->t.x = (weight) * ((in2)->t.x - (in1)->t.x) + (in1)->t.x;                            \
        (out)->t.y = (weight) * ((in2)->t.y - (in1)->t.y) + (in1)->t.y;                            \
        (out)->t.z = (weight) * ((in2)->t.z - (in1)->t.z) + (in1)->t.z;                            \
        if (cosOmega < 0.0f) {                                                                     \
            cosOmega = -cosOmega;                                                                  \
            (in2)->q.imag.x = -(in2)->q.imag.x;                                                    \
            (in2)->q.imag.y = -(in2)->q.imag.y;                                                    \
            (in2)->q.imag.z = -(in2)->q.imag.z;                                                    \
            (in2)->q.real = -(in2)->q.real;                                                        \
        }                                                                                          \
                                                                                                   \
        scale1 = 1.0f - (weight);                                                                  \
        if (!(cosOmega >= 0.999f)) { /* NaN takes this path too */                                 \
            RwReal omega;                                                                          \
            RwReal sineFactor;                                                                     \
                                                                                                   \
            RwACosMacro(omega, cosOmega);                                                          \
            scale1 *= omega;                                                                       \
            (weight) *= omega;                                                                     \
            RwSinMacro(sineFactor, omega);                                                         \
            sineFactor = 1.0f / sineFactor;                                                        \
            RwSinMacro(scale1, scale1);                                                            \
            scale1 *= sineFactor;                                                                  \
            RwSinMacro(weight, weight);                                                            \
            (weight) *= sineFactor;                                                                \
        }                                                                                          \
                                                                                                   \
        (out)->q.imag.x = scale1 * (in1)->q.imag.x + (weight) * (in2)->q.imag.x;                   \
        (out)->q.imag.y = scale1 * (in1)->q.imag.y + (weight) * (in2)->q.imag.y;                   \
        (out)->q.imag.z = scale1 * (in1)->q.imag.z + (weight) * (in2)->q.imag.z;                   \
        (out)->q.real = scale1 * (in1)->q.real + (weight) * (in2)->q.real;                         \
    } while (0)

/* Writes a keyframe as a matrix: its rotation (a unit quaternion) and its translation */
void RpHAnimKeyFrameApply(RwMatrix *pMatrix, RpHAnimInterpFrame *pVoidIFrame) {
    RwReal x = pVoidIFrame->q.imag.x;
    RwReal y = pVoidIFrame->q.imag.y;
    RwReal z = pVoidIFrame->q.imag.z;
    RwReal w = pVoidIFrame->q.real;
    RwV3d square;
    RwV3d cross;
    RwV3d wimag;

    square.x = x * x;
    square.y = y * y;
    square.z = z * z;
    cross.x = y * z;
    cross.y = z * x;
    cross.z = x * y;
    wimag.x = w * x;
    wimag.y = w * y;
    wimag.z = w * z;

    pMatrix->right.x = 1.0f - 2.0f * (square.y + square.z);
    pMatrix->right.y = 2.0f * (cross.z + wimag.z);
    pMatrix->right.z = 2.0f * (cross.y - wimag.y);
    pMatrix->up.x = 2.0f * (cross.z - wimag.z);
    pMatrix->up.y = 1.0f - 2.0f * (square.x + square.z);
    pMatrix->up.z = 2.0f * (cross.x + wimag.x);
    pMatrix->at.x = 2.0f * (cross.y + wimag.y);
    pMatrix->at.y = 2.0f * (cross.x - wimag.x);
    pMatrix->at.z = 1.0f - 2.0f * (square.x + square.y);
    /* (sic) the position is cleared and then overwritten with the frame's translation below */
    pMatrix->pos.x = 0.0f;
    pMatrix->pos.y = 0.0f;
    pMatrix->pos.z = 0.0f;
    pMatrix->flags = rwMATRIXTYPEORTHONORMAL;

    pMatrix->pos.x = pVoidIFrame->t.x;
    pMatrix->pos.y = pVoidIFrame->t.y;
    pMatrix->pos.z = pVoidIFrame->t.z;
}

/* Interpolates between two keyframes at time */
void RpHAnimKeyFrameInterpolate(RpHAnimInterpFrame *pVoidOut, RpHAnimKeyFrame *pVoidIn1,
                                RpHAnimKeyFrame *pVoidIn2, RwReal time, void *customData) {
    RwReal t = (time - pVoidIn1->time) / (pVoidIn2->time - pVoidIn1->time);

    HAnimKeyFrameLerpMacro(pVoidOut, pVoidIn1, pVoidIn2, t);
}

/* Blends two interpolated frames by fAlpha */
void RpHAnimKeyFrameBlend(RpHAnimInterpFrame *pVoidOut, RpHAnimInterpFrame *pVoidIn1,
                          RpHAnimInterpFrame *pVoidIn2, RwReal fAlpha) {
    HAnimKeyFrameLerpMacro(pVoidOut, pVoidIn1, pVoidIn2, fAlpha);
}

/* Reads the keyframes of an animation: each is its time, rotation and translation, then the byte
 * offset of the frame it follows */
RtAnimAnimation *RpHAnimKeyFrameStreamRead(RwStream *stream, RtAnimAnimation *pAnimation) {
    RpHAnimKeyFrame *frame;
    RwInt32 i;
    RpHAnimKeyFrame *frames;

    frames = pAnimation->pFrames;
    frame = frames;

    for (i = 0; i < pAnimation->numFrames; i++, frame++) {
        RwUInt32 prevOffset;

        if (RwStreamReadReal(stream, &frame->time, 8 * sizeof(RwReal)) == NULL) {
            return NULL;
        }
        if (RwStreamReadInt32(stream, (RwInt32 *)&prevOffset, sizeof(prevOffset)) == NULL) {
            return NULL;
        }
        frame->prevFrame = &frames[prevOffset / sizeof(RpHAnimKeyFrame)];
    }
    return pAnimation;
}

/* Writes the keyframes of an animation */
RwBool RpHAnimKeyFrameStreamWrite(const RtAnimAnimation *pAnimation, RwStream *stream) {
    RwInt32 numFrames;
    RpHAnimKeyFrame *frame;
    RwInt32 i;
    RpHAnimKeyFrame *frames;

    frames = pAnimation->pFrames;
    frame = frames;
    numFrames = pAnimation->numFrames;
    for (i = 0; i < numFrames; frame++, i++) {
        RwInt32 prevOffset;

        if (RwStreamWriteReal(stream, &frame->time, 8 * sizeof(RwReal)) == NULL) {
            return FALSE;
        }
        prevOffset = (RwUInt8 *)frame->prevFrame - (RwUInt8 *)frames;
        if (RwStreamWriteInt32(stream, &prevOffset, sizeof(prevOffset)) == NULL) {
            return FALSE;
        }
    }
    return TRUE;
}

/* The stream size of the keyframes of an animation */
RwInt32 RpHAnimKeyFrameStreamGetSize(const RtAnimAnimation *animation) {
    RwUInt32 size = sizeof(RpHAnimKeyFrame);

    size *= animation->numFrames;
    return size;
}

/* Makes a keyframe relative to a start keyframe: its rotation becomes start^-1 * rotation and its
 * translation the offset from the start's */
void RpHAnimKeyFrameMulRecip(RpHAnimKeyFrame *pVoidFrame, RpHAnimKeyFrame *pVoidStart) {
    RtQuat qInverse;
    RtQuat qFrame;
    RwReal norm =
        pVoidStart->q.imag.x * pVoidStart->q.imag.x + pVoidStart->q.imag.y * pVoidStart->q.imag.y +
        pVoidStart->q.imag.z * pVoidStart->q.imag.z + pVoidStart->q.real * pVoidStart->q.real;

    /* (sic) qInverse stays unset when the norm is not positive, and the rotation below reads it.
     * Matching workaround: setting it adds stores, so only portable builds start from the zero
     * quaternion (a zero start rotation then gives a zero rotation). See cflags_game_guarded. */
#ifndef SHADOW_MATCHING
    qInverse.real = 0.0f;
    qInverse.imag.x = 0.0f;
    qInverse.imag.y = 0.0f;
    qInverse.imag.z = 0.0f;
#endif
    if (norm > 0.0f) {
        RwReal recipNorm = 1.0f / norm;

        qInverse.real = pVoidStart->q.real * recipNorm;
        qInverse.imag.x = pVoidStart->q.imag.x * -recipNorm;
        qInverse.imag.y = pVoidStart->q.imag.y * -recipNorm;
        qInverse.imag.z = pVoidStart->q.imag.z * -recipNorm;
    }

    qFrame = pVoidFrame->q;
    /* cppcheck-suppress [uninitvar, uninitStructMember] ; qInverse can be unset, see above */
    pVoidFrame->q.real = qInverse.real * qFrame.real -
                         (qInverse.imag.x * qFrame.imag.x + qInverse.imag.y * qFrame.imag.y +
                          qInverse.imag.z * qFrame.imag.z);
    pVoidFrame->q.imag.x = qInverse.imag.y * qFrame.imag.z - qInverse.imag.z * qFrame.imag.y;
    pVoidFrame->q.imag.y = qInverse.imag.z * qFrame.imag.x - qInverse.imag.x * qFrame.imag.z;
    pVoidFrame->q.imag.z = qInverse.imag.x * qFrame.imag.y - qInverse.imag.y * qFrame.imag.x;
    pVoidFrame->q.imag.x += qFrame.imag.x * qInverse.real;
    pVoidFrame->q.imag.y += qFrame.imag.y * qInverse.real;
    pVoidFrame->q.imag.z += qFrame.imag.z * qInverse.real;
    pVoidFrame->q.imag.x += qInverse.imag.x * qFrame.real;
    pVoidFrame->q.imag.y += qInverse.imag.y * qFrame.real;
    pVoidFrame->q.imag.z += qInverse.imag.z * qFrame.real;

    pVoidFrame->t.x -= pVoidStart->t.x;
    pVoidFrame->t.y -= pVoidStart->t.y;
    pVoidFrame->t.z -= pVoidStart->t.z;
}

/* Adds two keyframes: multiplies the rotations (the first times the second) and adds the
 * translations */
void RpHAnimKeyFrameAdd(RpHAnimKeyFrame *pVoidOut, RpHAnimKeyFrame *pVoidIn1,
                        RpHAnimKeyFrame *pVoidIn2) {
    pVoidOut->q.real =
        pVoidIn1->q.real * pVoidIn2->q.real -
        (pVoidIn1->q.imag.x * pVoidIn2->q.imag.x + pVoidIn1->q.imag.y * pVoidIn2->q.imag.y +
         pVoidIn1->q.imag.z * pVoidIn2->q.imag.z);
    pVoidOut->q.imag.x =
        pVoidIn1->q.imag.y * pVoidIn2->q.imag.z - pVoidIn1->q.imag.z * pVoidIn2->q.imag.y;
    pVoidOut->q.imag.y =
        pVoidIn1->q.imag.z * pVoidIn2->q.imag.x - pVoidIn1->q.imag.x * pVoidIn2->q.imag.z;
    pVoidOut->q.imag.z =
        pVoidIn1->q.imag.x * pVoidIn2->q.imag.y - pVoidIn1->q.imag.y * pVoidIn2->q.imag.x;
    pVoidOut->q.imag.x += pVoidIn2->q.imag.x * pVoidIn1->q.real;
    pVoidOut->q.imag.y += pVoidIn2->q.imag.y * pVoidIn1->q.real;
    pVoidOut->q.imag.z += pVoidIn2->q.imag.z * pVoidIn1->q.real;
    pVoidOut->q.imag.x += pVoidIn1->q.imag.x * pVoidIn2->q.real;
    pVoidOut->q.imag.y += pVoidIn1->q.imag.y * pVoidIn2->q.real;
    pVoidOut->q.imag.z += pVoidIn1->q.imag.z * pVoidIn2->q.real;

    pVoidOut->t.x = pVoidIn1->t.x + pVoidIn2->t.x;
    pVoidOut->t.y = pVoidIn1->t.y + pVoidIn2->t.y;
    pVoidOut->t.z = pVoidIn1->t.z + pVoidIn2->t.z;
}
