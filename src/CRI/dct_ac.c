/* CRI DCT (dct_ac.c): the reference version of the transform: multiplies a block of 8x8 with two
 * cosine matrices, in double precision. dct_fsri.c uses the inverse once, to make a table.
 *
 * <math.h> is MSL's (see configure.py): its sqrtf has two static constants, which come first in
 * .rodata. The linker drops them. */
#include <math.h>

#include "CRI/cri_xpt.h"
#include "CRI/dct.h"

static const Char8 *dctac_version_dummy;
static Float64 dctac_f_const[8][8];

#define DCTAC_PI 3.141592653589793

static Float64 dctac_i_const[8][8];

static Float64 dctac_Cos(Float64 w, Sint32 j);

void dctac_TransDouble(Float64 *in, Float64 *out, Float64 c[8][8]);

/* Fills the inverse cosine matrix and its transpose, the forward matrix. */
void DCT_AcInit(void) {
    Sint32 i;
    Sint32 j;
    Float64 c;
    Float64 w;
    Float64 v;

    dctac_version_dummy = DCT_GetVerStr();
    for (i = 0; i < 8; i++) {
        if (i == 0) {
            c = 0.3535533905932738;
        } else {
            c = 0.5;
        }
        w = (DCTAC_PI / 8.0) * (Float64)i;
        for (j = 0; j < 8; j++) {
            v = c * dctac_Cos(w, j);
            dctac_i_const[i][j] = v;
            dctac_f_const[j][i] = v;
        }
    }
}

/* Forward DCT of the 64 values in `in` (raster order) into `out`. Nothing in this game calls this
 * function, so the linker dropped it; dctac_f_const has no other user. The client of MapleStory 2
 * has a copy. */
void DCT_AcFdctDouble(Float64 *in, Float64 *out) {
    dctac_TransDouble(in, out, dctac_f_const);
}

/* Inverse DCT of the 64 coefficients in `in` (raster order) into `out`. */
void DCT_AcIdctDouble(Float64 *in, Float64 *out) {
    dctac_TransDouble(in, out, dctac_i_const);
}

/* The cosine of column j for the angle step w of a row.
 *
 * Matching workaround: the function is inferred. No copy of it is known, because DCT_AcInit, the
 * only caller, has it inlined. In .rodata its 0.5 and the constant for the conversion of j stand in
 * front of the constants of DCT_AcInit, so a function with them was compiled first. With the
 * expression in DCT_AcInit, directly or as a macro, the code is the same but these two come later.
 * Revisit if another release has a copy. */
static Float64 dctac_Cos(Float64 w, Sint32 j) {
    return cos(w * (0.5 + (Float64)j));
}

/* 8x8 transform by the cosine matrix c: the rows of in, then the columns of the result. */
void dctac_TransDouble(Float64 *in, Float64 *out, Float64 c[8][8]) {
    Float64 tmp[64];
    Float64 s;
    Sint32 i;
    Sint32 j;
    Sint32 k;

    for (i = 0; i < 8; i++) {
        for (j = 0; j < 8; j++) {
            s = 0.0;
            for (k = 0; k < 8; k++) {
                s += c[k][j] * in[i * 8 + k];
            }
            tmp[i * 8 + j] = s;
        }
    }
    for (j = 0; j < 8; j++) {
        for (i = 0; i < 8; i++) {
            s = 0.0;
            for (k = 0; k < 8; k++) {
                s += c[k][i] * tmp[k * 8 + j];
            }
            out[i * 8 + j] = s;
        }
    }
}
