#ifndef RW_RTQUAT_H
#define RW_RTQUAT_H

#include "rw/rwcore.h"
#include "layout_check.h"

/* RenderWare's quaternion toolkit. The debug build that the names come from (see rwcore.h) has
 * functions for these steps; this build has them in place, so they are macros, which evaluate their
 * arguments more than once. */

/* A quaternion */
typedef struct RtQuat {
    /* 0x0 */ RwV3d imag;
    /* 0xC */ RwReal real;
} RtQuat;
CHECK_SIZEOF(RtQuat, 0x10);

#define RtQuatAssign(to, from) (*(to) = *(from))

#define RtQuatNegate(result, q)                                                                    \
    do {                                                                                           \
        RwV3dNegate(&(result)->imag, &(q)->imag);                                                  \
        (result)->real = -(q)->real;                                                               \
    } while (0)

/* The inverse of a quaternion; result is left as it is when q is zero */
#define RtQuatReciprocal(result, q)                                                                \
    do {                                                                                           \
        RwReal val = RwV3dDotProduct(&(q)->imag, &(q)->imag) + (q)->real * (q)->real;              \
                                                                                                   \
        if (val > 0.0f) {                                                                          \
            val = 1.0f / val;                                                                      \
            (result)->real = (q)->real * val;                                                      \
            val = -val;                                                                            \
            RwV3dScale(&(result)->imag, &(q)->imag, val);                                          \
        }                                                                                          \
    } while (0)

/* The product q1 * q2; result must be neither of them */
#define RtQuatMultiply(result, q1, q2)                                                             \
    do {                                                                                           \
        (result)->real = (q1)->real * (q2)->real - RwV3dDotProduct(&(q1)->imag, &(q2)->imag);      \
        RwV3dCrossProduct(&(result)->imag, &(q1)->imag, &(q2)->imag);                              \
        RwV3dIncrementScaled(&(result)->imag, &(q2)->imag, (q1)->real);                            \
        RwV3dIncrementScaled(&(result)->imag, &(q1)->imag, (q2)->real);                            \
    } while (0)

/* The matrix of a unit quaternion's rotation, without a translation */
#define RtQuatUnitConvertToMatrix(qpQuat, mpMatrix)                                                \
    do {                                                                                           \
        RwReal x = (qpQuat)->imag.x;                                                               \
        RwReal y = (qpQuat)->imag.y;                                                               \
        RwReal z = (qpQuat)->imag.z;                                                               \
        RwReal w = (qpQuat)->real;                                                                 \
        RwV3d square;                                                                              \
        RwV3d cross;                                                                               \
        RwV3d wimag;                                                                               \
                                                                                                   \
        square.x = x * x;                                                                          \
        square.y = y * y;                                                                          \
        square.z = z * z;                                                                          \
        cross.x = y * z;                                                                           \
        cross.y = z * x;                                                                           \
        cross.z = x * y;                                                                           \
        wimag.x = w * x;                                                                           \
        wimag.y = w * y;                                                                           \
        wimag.z = w * z;                                                                           \
                                                                                                   \
        (mpMatrix)->right.x = 1.0f - 2.0f * (square.y + square.z);                                 \
        (mpMatrix)->right.y = 2.0f * (cross.z + wimag.z);                                          \
        (mpMatrix)->right.z = 2.0f * (cross.y - wimag.y);                                          \
        (mpMatrix)->up.x = 2.0f * (cross.z - wimag.z);                                             \
        (mpMatrix)->up.y = 1.0f - 2.0f * (square.x + square.z);                                    \
        (mpMatrix)->up.z = 2.0f * (cross.x + wimag.x);                                             \
        (mpMatrix)->at.x = 2.0f * (cross.y + wimag.y);                                             \
        (mpMatrix)->at.y = 2.0f * (cross.x - wimag.x);                                             \
        (mpMatrix)->at.z = 1.0f - 2.0f * (square.x + square.y);                                    \
        (mpMatrix)->pos.x = 0.0f;                                                                  \
        (mpMatrix)->pos.y = 0.0f;                                                                  \
        (mpMatrix)->pos.z = 0.0f;                                                                  \
        (mpMatrix)->flags = rwMATRIXTYPEORTHONORMAL;                                               \
    } while (0)

#endif
