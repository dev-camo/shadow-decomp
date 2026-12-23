/* RenderWare UV animation plugin (plugin ID 0x135): the linear keyframe scheme. */
#include "rw/rpuvanim.h"

void RpUVAnimLinearKeyFrameApply(void *result, void *voidIFrame) {
    UVAnimLinearKeyFrameApply(result, voidIFrame);
}

void RpUVAnimLinearKeyFrameInterpolate(void *voidOut, void *voidIn1, void *voidIn2, RwReal time,
                                       void *customData) {
    RpUVAnimInterpFrame *out = voidOut;
    RpUVAnimKeyFrame *in1 = voidIn1;
    RpUVAnimKeyFrame *in2 = voidIn2;
    RwReal alpha = (time - in1->time) / (in2->time - in1->time);
    RwInt32 i;

    for (i = 0; i < 6; i++) {
        out->data.linear.uv[i] =
            in1->data.linear.uv[i] + alpha * (in2->data.linear.uv[i] - in1->data.linear.uv[i]);
    }
}

void RpUVAnimLinearKeyFrameBlend(void *voidOut, void *voidIn1, void *voidIn2, RwReal alpha) {
    RpUVAnimInterpFrame *out = voidOut;
    RpUVAnimInterpFrame *in1 = voidIn1;
    RpUVAnimInterpFrame *in2 = voidIn2;
    RwInt32 i;

    for (i = 0; i < 6; i++) {
        out->data.linear.uv[i] =
            in1->data.linear.uv[i] + alpha * (in2->data.linear.uv[i] - in1->data.linear.uv[i]);
    }
}

/* Takes the start keyframe's transform out of a keyframe: multiplies by its inverse 2x2 matrix
 * and subtracts its translation */
void RpUVAnimLinearKeyFrameMulRecip(void *voidFrame, void *voidStart) {
    RpUVAnimKeyFrame *frame = voidFrame;
    RpUVAnimKeyFrame *start = voidStart;
    RwReal *uv = frame->data.linear.uv;
    const RwReal *startUV = start->data.linear.uv;
    RwReal determinant = startUV[0] * startUV[3] - startUV[1] * startUV[2];

    if (determinant) {
        RwReal oldUV[4];
        RwReal inverse[4];
        RwReal recip = 1.0f / determinant;

        oldUV[0] = uv[0];
        oldUV[1] = uv[1];
        oldUV[2] = uv[2];
        oldUV[3] = uv[3];

        inverse[0] = startUV[3] * recip;
        inverse[1] = -startUV[1] * recip;
        inverse[2] = -startUV[2] * recip;
        inverse[3] = startUV[0] * recip;

        /* The original's second row takes inverse[2] twice, where the product needs inverse[3] in
         * the second term. The PS2 release (SLUS-21261) does the same and stores the unused
         * inverse[3] at 0x001E3604. */
        uv[0] = inverse[0] * oldUV[0] + inverse[1] * oldUV[2];
        uv[1] = inverse[0] * oldUV[1] + inverse[1] * oldUV[3];
        uv[2] = inverse[2] * oldUV[0] + inverse[2] * oldUV[2];
        uv[3] = inverse[2] * oldUV[1] + inverse[2] * oldUV[3];
    }
    uv[4] -= startUV[4];
    uv[5] -= startUV[5];
}

/* Applies a keyframe's transform after an interpolated frame's */
void RpUVAnimLinearKeyFrameAdd(void *voidOut, void *voidIn1, void *voidIn2) {
    RpUVAnimInterpFrame *out = voidOut;
    RpUVAnimInterpFrame *in1 = voidIn1;
    RpUVAnimKeyFrame *in2 = voidIn2;

    out->data.linear.uv[0] = in1->data.linear.uv[0] * in2->data.linear.uv[0] +
                             in1->data.linear.uv[1] * in2->data.linear.uv[2];
    out->data.linear.uv[1] = in1->data.linear.uv[0] * in2->data.linear.uv[1] +
                             in1->data.linear.uv[1] * in2->data.linear.uv[3];
    out->data.linear.uv[2] = in1->data.linear.uv[2] * in2->data.linear.uv[0] +
                             in1->data.linear.uv[3] * in2->data.linear.uv[2];
    out->data.linear.uv[3] = in1->data.linear.uv[2] * in2->data.linear.uv[1] +
                             in1->data.linear.uv[3] * in2->data.linear.uv[3];
    out->data.linear.uv[4] = in1->data.linear.uv[4] + in2->data.linear.uv[4];
    out->data.linear.uv[5] = in1->data.linear.uv[5] + in2->data.linear.uv[5];
}

/* Sets linear keyframe data from a matrix's right and up axes and position */
RpUVAnimLinearKeyFrameData *
RpUVAnimLinearKeyFrameDataInitFromMatrix(RpUVAnimLinearKeyFrameData *data, const RwMatrix *matrix) {
    data->uv[0] = matrix->right.x;
    data->uv[1] = matrix->right.y;
    data->uv[2] = matrix->up.x;
    data->uv[3] = matrix->up.y;
    data->uv[4] = matrix->pos.x;
    data->uv[5] = matrix->pos.y;
    return data;
}
