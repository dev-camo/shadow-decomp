/*
 * ====================================================
 * Copyright 2004 Sun Microsystems, Inc.  All Rights Reserved.
 *
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 */

/* x + y is the reduced argument, with |x| <= pi/4 and y the reduction tail.
 * iy selects tan (1) or its negative reciprocal (-1). For larger arguments,
 * reduce again about pi/4 to keep the degree-27 polynomial within its interval.
 */
#include "fdlibm.h"

static const double T[] = {
    3.33333333333334091986e-01,  /* 3FD55555, 55555563 */
    1.33333333333201242699e-01,  /* 3FC11111, 1110FE7A */
    5.39682539762260521377e-02,  /* 3FABA1BA, 1BB341FE */
    2.18694882948595424599e-02,  /* 3F9664F4, 8406D637 */
    8.86323982359930005737e-03,  /* 3F8226E3, E96E8493 */
    3.59207910759131235356e-03,  /* 3F6D6D22, C9560328 */
    1.45620945432529025516e-03,  /* 3F57DBC8, FEE08315 */
    5.88041240820264096874e-04,  /* 3F4344D8, F2F26501 */
    2.46463134818469906812e-04,  /* 3F3026F7, 1A8D1068 */
    7.81794442939557092300e-05,  /* 3F147E88, A03792A6 */
    7.14072491382608190305e-05,  /* 3F12B80F, 32F0A7E9 */
    -1.85586374855275456654e-05, /* BEF375CB, DB605373 */
    2.59073051863633712884e-05,  /* 3EFB2A70, 74BF7AD4 */
};
static const double one = 1.0;
static const double pio4 = 7.85398163397448278999e-01;
static const double pio4lo = 3.06161699786838301793e-17;

double __kernel_tan(double x, double y, int iy) {
    double z, r, v, w, s;
    int ix, hx;

    hx = __HI(x);          /* high word of x */
    ix = hx & 0x7fffffff;  /* high word of |x| */
    if (ix < 0x3e300000) { /* |x| < 2**-28 */
        if ((int)x == 0) { /* generate inexact */
            /* Both signs of zero give positive infinity in reciprocal mode. */
            if (((ix | __LO(x)) | (iy + 1)) == 0) {
#ifdef __MWERKS__
                const double magnitude = __fabs(x);
#else
                const double magnitude = fabs(x);
#endif
                return one / magnitude;
            }
            return iy == 1 ? x : -one / x;
        }
    }
    if (ix >= 0x3FE59428) { /* |x| >= 0.6744 */
        if (hx < 0) {
            x = -x;
            y = -y;
        }
        z = pio4 - x;
        w = pio4lo - y;
        x = z + w;
        y = 0.0;
    }
    z = x * x;
    w = z * z;
    /* Evaluate the odd and even coefficient chains separately in x^4. */
    r = T[1] + w * (T[3] + w * (T[5] + w * (T[7] + w * (T[9] + w * T[11]))));
    v = z * (T[2] + w * (T[4] + w * (T[6] + w * (T[8] + w * (T[10] + w * T[12])))));
    s = z * x;
    r = y + z * (s * (r + v) + y);
    r += T[0] * s;
    w = x + r;
    if (ix >= 0x3FE59428) {
        v = (double)iy;
        return (double)(1 - (int)(((unsigned)hx >> 30) & 2)) *
               (v - 2.0 * (x - (w * w / (w + v) - r)));
    }
    if (iy == 1)
        return w;
    else {
        /* Split the denominator and reciprocal to recover the low-order correction. */
        double a, t;
        z = w;
        __LO(z) = 0;
        v = r - (z - x);  /* z+v = r+x */
        t = a = -1.0 / w; /* a = -1.0/w */
        __LO(t) = 0;
        s = 1.0 + t * z;
        return t + a * (s + t * v);
    }
}
