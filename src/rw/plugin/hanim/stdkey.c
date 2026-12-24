/* RenderWare hierarchical animation (plugin ID 0x11E): the standard keyframe scheme, which turns a
 * keyframe into a matrix, interpolates and blends keyframes (spherical interpolation of their
 * rotations, linear of their translations), streams them and offsets them. */
#include "rw/rphanim.h"
#include "rw/rwmath.h"

/* Sets result to sin(x), which may be the same variable as x: the kernel of fdlibm's sinf, the odd
 * terms through x^13. A macro in the original too, as RwACosMacro is. */
#define RwSinMacro(result, x)                                                                      \
    do {                                                                                           \
        RwReal z;                                                                                  \
        RwReal v;                                                                                  \
        RwReal r;                                                                                  \
                                                                                                   \
        z = (x) * (x);                                                                             \
        v = z * (x);                                                                               \
        r = 0.008333334f +                                                                         \
            z * (-0.0001984127f +                                                                  \
                 z * (0.0000027557314f + z * (-0.00000002505076f + z * 0.0000000001589691f)));     \
        (result) = (x) + v * (-0.16666667f + z * r);                                               \
    } while (0)

/* Writes a keyframe as a matrix: its rotation (a unit quaternion) and its translation */
void RpHAnimKeyFrameApply(void *pMatrix, void *pVoidIFrame) {
    RwMatrix *matrix = (RwMatrix *)pMatrix;
    RpHAnimInterpFrame *iFrame = (RpHAnimInterpFrame *)pVoidIFrame;

    RtQuatUnitConvertToMatrix(&iFrame->q, matrix);
    matrix->pos.x = iFrame->t.x;
    matrix->pos.y = iFrame->t.y;
    matrix->pos.z = iFrame->t.z;
}

/* Interpolates between two keyframes at time: the rotations spherically, the translations
 * linearly */
void RpHAnimKeyFrameInterpolate(void *pVoidOut, void *pVoidIn1, void *pVoidIn2, RwReal time,
                                void *customData) {
    RpHAnimInterpFrame *pOut = (RpHAnimInterpFrame *)pVoidOut;
    RpHAnimKeyFrame *pIn1 = (RpHAnimKeyFrame *)pVoidIn1;
    RpHAnimKeyFrame *pIn2 = (RpHAnimKeyFrame *)pVoidIn2;
    RwReal fCosTheta;
    RwReal fAlpha = (time - pIn1->time) / (pIn2->time - pIn1->time);
    RwReal fBeta;
    RwBool bObtuseTheta;
    RwBool bNearlyZeroTheta;

    fCosTheta = RwV3dDotProduct(&pIn1->q.imag, &pIn2->q.imag) + pIn1->q.real * pIn2->q.real;

    pOut->t.x = fAlpha * (pIn2->t.x - pIn1->t.x) + pIn1->t.x;
    pOut->t.y = fAlpha * (pIn2->t.y - pIn1->t.y) + pIn1->t.y;
    pOut->t.z = fAlpha * (pIn2->t.z - pIn1->t.z) + pIn1->t.z;

    /* More than half a turn apart: go the shorter way round (this changes the second frame) */
    bObtuseTheta = (fCosTheta < 0.0f);
    if (bObtuseTheta) {
        fCosTheta = -fCosTheta;
        RtQuatNegate(&pIn2->q, &pIn2->q);
    }

    /* The factors of the two rotations: linear ones when they are nearly the same */
    fBeta = 1.0f - fAlpha;
    bNearlyZeroTheta = (fCosTheta >= 0.999f);
    if (!bNearlyZeroTheta) {
        RwReal fTheta;
        RwReal fCosecTheta;

        RwACosMacro(fTheta, fCosTheta);
        fBeta *= fTheta;
        fAlpha *= fTheta;
        RwSinMacro(fCosecTheta, fTheta);
        fCosecTheta = 1.0f / fCosecTheta;
        RwSinMacro(fBeta, fBeta);
        fBeta *= fCosecTheta;
        RwSinMacro(fAlpha, fAlpha);
        fAlpha *= fCosecTheta;
    }

    pOut->q.imag.x = fBeta * pIn1->q.imag.x + fAlpha * pIn2->q.imag.x;
    pOut->q.imag.y = fBeta * pIn1->q.imag.y + fAlpha * pIn2->q.imag.y;
    pOut->q.imag.z = fBeta * pIn1->q.imag.z + fAlpha * pIn2->q.imag.z;
    pOut->q.real = fBeta * pIn1->q.real + fAlpha * pIn2->q.real;
}

/* Blends two interpolated frames by fAlpha */
void RpHAnimKeyFrameBlend(void *pVoidOut, void *pVoidIn1, void *pVoidIn2, RwReal fAlpha) {
    RpHAnimInterpFrame *pOut = (RpHAnimInterpFrame *)pVoidOut;
    RpHAnimInterpFrame *pIn1 = (RpHAnimInterpFrame *)pVoidIn1;
    RpHAnimInterpFrame *pIn2 = (RpHAnimInterpFrame *)pVoidIn2;
    RwReal fBeta;
    RwReal fTheta;
    RwReal fCosTheta;
    RwBool bObtuseTheta;
    RwBool bNearlyZeroTheta;

    fCosTheta = RwV3dDotProduct(&pIn1->q.imag, &pIn2->q.imag) + pIn1->q.real * pIn2->q.real;

    pOut->t.x = fAlpha * (pIn2->t.x - pIn1->t.x) + pIn1->t.x;
    pOut->t.y = fAlpha * (pIn2->t.y - pIn1->t.y) + pIn1->t.y;
    pOut->t.z = fAlpha * (pIn2->t.z - pIn1->t.z) + pIn1->t.z;

    /* More than half a turn apart: go the shorter way round (this changes the second frame) */
    bObtuseTheta = (fCosTheta < 0.0f);
    if (bObtuseTheta) {
        fCosTheta = -fCosTheta;
        RtQuatNegate(&pIn2->q, &pIn2->q);
    }

    /* The factors of the two rotations: linear ones when they are nearly the same */
    fBeta = 1.0f - fAlpha;
    bNearlyZeroTheta = (fCosTheta >= 0.999f);
    if (!bNearlyZeroTheta) {
        RwReal fCosecTheta;

        RwACosMacro(fTheta, fCosTheta);
        fBeta *= fTheta;
        fAlpha *= fTheta;
        RwSinMacro(fCosecTheta, fTheta);
        fCosecTheta = 1.0f / fCosecTheta;
        RwSinMacro(fBeta, fBeta);
        fBeta *= fCosecTheta;
        RwSinMacro(fAlpha, fAlpha);
        fAlpha *= fCosecTheta;
    }

    pOut->q.imag.x = fBeta * pIn1->q.imag.x + fAlpha * pIn2->q.imag.x;
    pOut->q.imag.y = fBeta * pIn1->q.imag.y + fAlpha * pIn2->q.imag.y;
    pOut->q.imag.z = fBeta * pIn1->q.imag.z + fAlpha * pIn2->q.imag.z;
    pOut->q.real = fBeta * pIn1->q.real + fAlpha * pIn2->q.real;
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
void RpHAnimKeyFrameMulRecip(void *pVoidFrame, void *pVoidStart) {
    RpHAnimKeyFrame *pAnimFrame = (RpHAnimKeyFrame *)pVoidFrame;
    RpHAnimKeyFrame *pStartFrame = (RpHAnimKeyFrame *)pVoidStart;
    RtQuat qInverse;
    RtQuat qFrame;

    /* (sic) RtQuatReciprocal leaves qInverse unset when the start's rotation is zero, and the
     * product reads it. Matching workaround: setting it first adds stores, so only portable builds
     * start from the zero quaternion, which gives a zero rotation. See cflags_game_guarded. */
#ifndef SHADOW_MATCHING
    qInverse.real = 0.0f;
    qInverse.imag.x = 0.0f;
    qInverse.imag.y = 0.0f;
    qInverse.imag.z = 0.0f;
#endif
    RtQuatReciprocal(&qInverse, &pStartFrame->q);
    RtQuatAssign(&qFrame, &pAnimFrame->q);
    /* cppcheck-suppress [uninitvar, uninitStructMember] ; qInverse can be unset, see above */
    RtQuatMultiply(&pAnimFrame->q, &qInverse, &qFrame);
    RwV3dSub(&pAnimFrame->t, &pAnimFrame->t, &pStartFrame->t);
}

/* Adds two keyframes: multiplies the rotations (the first times the second) and adds the
 * translations */
void RpHAnimKeyFrameAdd(void *pVoidOut, void *pVoidIn1, void *pVoidIn2) {
    RpHAnimInterpFrame *pOut = (RpHAnimInterpFrame *)pVoidOut;
    RpHAnimInterpFrame *pIn1 = (RpHAnimInterpFrame *)pVoidIn1;
    RpHAnimInterpFrame *pIn2 = (RpHAnimInterpFrame *)pVoidIn2;

    RtQuatMultiply(&pOut->q, &pIn1->q, &pIn2->q);
    RwV3dAdd(&pOut->t, &pIn1->t, &pIn2->t);
}
