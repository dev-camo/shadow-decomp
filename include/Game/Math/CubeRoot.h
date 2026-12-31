/* Float cube root: the algorithm of fdlibm's s_cbrtf.c (float version of s_cbrt.c, conversion
 * to float by Ian Lance Taylor, Cygnus Support), which carries this notice:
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
#ifndef GAME_MATH_CUBEROOT_H
#define GAME_MATH_CUBEROOT_H

#include <dolphin/types.h>

/* Returns the cube root of x (name inferred; the owning header is unknown). The game has no
 * out-of-line copy: the three expansions in SolveCubic, whose infinity tests are at USA (GUPE8P)
 * 0x8003B37C, 0x8003B464 and 0x8003B560, are its only uses. Each word access goes through its own
 * union, as fdlibm's GET_FLOAT_WORD and SET_FLOAT_WORD macros do, which gives every access the
 * separate stack slot the expansions have; the subnormal estimate divides unsigned (divwu) and the
 * normal one signed (divw). The constants are plain locals, so they fold into literals and the pool
 * holds C, G, F, E and D in the order of their use. */
inline float CubeRoot(float x) {
    const u32 B1 = 709958130;           /* (84 + 2/3 - 0.03306235651) * 2**23 */
    const u32 B2 = 642849266;           /* (76 + 2/3 - 0.03306235651) * 2**23 */
    const float C = 5.4285717010e-01f;  /* 19/35 */
    const float D = -7.0530611277e-01f; /* -864/1225 */
    const float E = 1.4142856598e+00f;  /* 99/70 */
    const float F = 1.6071428061e+00f;  /* 45/28 */
    const float G = 3.5714286566e-01f;  /* 5/14 */
    s32 hx;
    u32 sign;
    u32 high;
    float r;
    float s;
    float t;

    {
        union {
            float value;
            s32 word;
        } u;
        u.value = x;
        hx = u.word;
    }
    sign = hx & 0x80000000;
    hx ^= sign;
    if (hx >= 0x7F800000) {
        return x + x; /* NaN and infinity are their own cube roots */
    }
    if (hx == 0) {
        return x; /* so is zero */
    }
    {
        union {
            float value;
            s32 word;
        } u;
        u.word = hx;
        x = u.value; /* x = |x| */
    }
    /* First estimate, good to about 5 bits. */
    if (hx < 0x00800000) {
        /* Subnormal: scale by 2**24 first. */
        {
            union {
                float value;
                s32 word;
            } u;
            u.word = 0x4B800000;
            t = u.value;
        }
        t *= x;
        {
            union {
                float value;
                u32 word;
            } u;
            u.value = t;
            high = u.word;
        }
        {
            union {
                float value;
                u32 word;
            } u;
            u.word = high / 3 + B2;
            t = u.value;
        }
    } else {
        union {
            float value;
            s32 word;
        } u;
        u.word = hx / 3 + B1;
        t = u.value;
    }
    /* One rational step brings it to about 23 bits. */
    r = t * t / x;
    s = C + r * t;
    t *= G + F / (s + E + D / s);
    /* Put the sign back. */
    {
        union {
            float value;
            u32 word;
        } u;
        u.value = t;
        high = u.word;
    }
    {
        union {
            float value;
            u32 word;
        } u;
        u.word = high | sign;
        t = u.value;
    }
    return t;
}

#endif
