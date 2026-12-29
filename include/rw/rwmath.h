#ifndef RW_RWMATH_H
#define RW_RWMATH_H

#include "rw/rwcore.h"
#include "layout_check.h"

/* RenderWare's single precision maths helpers */

/* The bits of a float, as the C library (fdlibm) reads and writes them */
typedef union _rwIEEEFloatShapeType {
    RwReal value;
    RwUInt32 word;
} _rwIEEEFloatShapeType;
CHECK_SIZEOF(_rwIEEEFloatShapeType, 0x4);

#define GET_FLOAT_WORD(i, d)                                                                       \
    do {                                                                                           \
        _rwIEEEFloatShapeType gf_u;                                                                \
                                                                                                   \
        gf_u.value = (d);                                                                          \
        (i) = gf_u.word;                                                                           \
    } while (0)

#define SET_FLOAT_WORD(d, i)                                                                       \
    do {                                                                                           \
        _rwIEEEFloatShapeType sf_u;                                                                \
                                                                                                   \
        sf_u.word = (i);                                                                           \
        (d) = sf_u.value;                                                                          \
    } while (0)

/* The absolute value of a real; evaluates its argument twice. The result is converted back to
 * RwReal: the IntersectSegments of this library's vectors (0x80025EDC in all three regions) rounds
 * an absolute value it keeps in a register with frsp before comparing it, which only the conversion
 * gives. */
#define RwRealAbs(a) ((RwReal)((a) >= 0.0f ? (a) : -(a)))

/* acos(x): the single precision acos of fdlibm, adapted from newlib's ef_acos.c, which carries
 * these notices:
 *
 * ef_acos.c -- float version of e_acos.c.
 * Conversion to float by Ian Lance Taylor, Cygnus Support, ian@cygnus.com.
 *
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */
/* Sets result to acos(x), which may be the same variable as x. It is a macro in the original too:
 * the debug information (see rwcore.h) lists its variables in each function that uses it. */
#define RwACosMacro(result, x)                                                                     \
    do {                                                                                           \
        RwReal z;                                                                                  \
        RwReal p;                                                                                  \
        RwReal q;                                                                                  \
        RwReal r;                                                                                  \
        RwReal w;                                                                                  \
        RwReal s;                                                                                  \
        RwReal c;                                                                                  \
        RwReal df;                                                                                 \
        RwInt32 hx;                                                                                \
        RwInt32 ix;                                                                                \
                                                                                                   \
        GET_FLOAT_WORD(hx, (x));                                                                   \
        ix = hx & 0x7FFFFFFF;                                                                      \
        if (ix >= 0x3F800000) {                                                                    \
            /* |x| >= 1 */                                                                         \
            if (hx > 0) {                                                                          \
                (result) = 0.0f;                                                                   \
            } else {                                                                               \
                (result) = 3.1415927f;                                                             \
            }                                                                                      \
        } else if (ix < 0x3F000000) {                                                              \
            /* |x| < 0.5 */                                                                        \
            if (ix <= 0x23000000) {                                                                \
                (result) = 1.5707964f;                                                             \
            } else {                                                                               \
                z = (x) * (x);                                                                     \
                p = z * (0.16666667f +                                                             \
                         z * (-0.32556581f +                                                       \
                              z * (0.20121253f + z * (-0.040055536f +                              \
                                                      z * (0.000791535f + z * 0.00003479331f))))); \
                q = 1.0f +                                                                         \
                    z * (-2.403395f + z * (2.0209458f + z * (-0.688284f + z * 0.077038154f)));     \
                r = p / q;                                                                         \
                (result) = 1.5707963f - ((x) - (0.000000075497894f - (x) * r));                    \
            }                                                                                      \
        } else if (hx < 0) {                                                                       \
            /* x < -0.5 */                                                                         \
            z = (1.0f + (x)) * 0.5f;                                                               \
            s = _rwSqrt(z);                                                                        \
            p = z * (0.16666667f +                                                                 \
                     z * (-0.32556581f +                                                           \
                          z * (0.20121253f +                                                       \
                               z * (-0.040055536f + z * (0.000791535f + z * 0.00003479331f)))));   \
            q = 1.0f + z * (-2.403395f + z * (2.0209458f + z * (-0.688284f + z * 0.077038154f)));  \
            r = p / q;                                                                             \
            w = r * s - 0.000000075497894f;                                                        \
            (result) = 3.1415925f - 2.0f * (s + w);                                                \
        } else {                                                                                   \
            /* x > 0.5 */                                                                          \
            RwInt32 idf;                                                                           \
                                                                                                   \
            z = (1.0f - (x)) * 0.5f;                                                               \
            s = _rwSqrt(z);                                                                        \
            df = s;                                                                                \
            GET_FLOAT_WORD(idf, df);                                                               \
            SET_FLOAT_WORD(df, idf & 0xFFFFF000);                                                  \
            c = (z - df * df) / (s + df);                                                          \
            p = z * (0.16666667f +                                                                 \
                     z * (-0.32556581f +                                                           \
                          z * (0.20121253f +                                                       \
                               z * (-0.040055536f + z * (0.000791535f + z * 0.00003479331f)))));   \
            q = 1.0f + z * (-2.403395f + z * (2.0209458f + z * (-0.688284f + z * 0.077038154f)));  \
            r = p / q;                                                                             \
            w = r * s + c;                                                                         \
            (result) = 2.0f * (df + w);                                                            \
        }                                                                                          \
    } while (0)

#endif
