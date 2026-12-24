/* CRI ADX (adx_dcd5.c): decodes blocks. A block has a scale of 2 bytes and 32 values of 4 bits;
 * each sample is predicted from the two before it with the coefficients k0 and k1 (fixed-point
 * numbers with 12 bits). In an encrypted file the scale is mixed with *key, which changes with
 * every block. The blocks of a stereo sound alternate, left first.
 *
 * The names key, km and ka are inferred. */
#include "CRI/adx_dcd.h"

/* Clamps a prediction result to the 16-bit range. The original tests the whole range first and then
 * each bound (ADX_DecodeMono4 compares the result with 0x7FFF and -0x8000 twice); a single
 * if/else-if clamp gives shorter code in all three decoders (ADX_DecodeMono4 85 to 77 instructions,
 * ADX_DecodeSte4AsSte 152 to 136, ADX_DecodeSte4AsMono 188 to 164). */
#define ADX_CLAMP(v)                                                                               \
    do {                                                                                           \
        if ((v) > 0x7FFF || (v) < -0x8000) {                                                       \
            if ((v) < -0x8000) {                                                                   \
                (v) = -0x8000;                                                                     \
            } else if ((v) > 0x7FFF) {                                                             \
                (v) = 0x7FFF;                                                                      \
            }                                                                                      \
        }                                                                                          \
    } while (0)

/* Signed value of each nibble. */
static const Sint32 AdxQtbl[16] = {
    0, 1, 2, 3, 4, 5, 6, 7, -8, -7, -6, -5, -4, -3, -2, -1,
};

/* Decodes nblk mono blocks. Returns the number of blocks decoded: a scale with the highest bit set
 * ends the data. */
Sint32 ADX_DecodeMono4(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf, Sint16 *dly, Sint16 k0, Sint16 k1,
                       Sint16 *key, Sint16 km, Sint16 ka) {
    Uint8 *ibufdt = (Uint8 *)ibuf;
    Sint32 blkno;
    Sint32 d1;
    Sint32 d0;
    Sint32 sno;
    Sint16 code;
    Sint16 gain;
    Sint32 qsig;
    Sint32 dt;

    d0 = dly[0];
    d1 = dly[1];
    for (blkno = 0; blkno < nblk; blkno++) {
        code = *(Sint16 *)ibufdt;
        if (code & 0x8000) {
            return blkno;
        }
        gain = ((code ^ *key) & 0x1FFF) + 1;
        *key = *key * km + ka;
        *key &= 0x7FFF;
        ibufdt += 2;
        for (sno = 0; sno < 32; sno += 2) {
            qsig = *(Sint8 *)ibufdt++;
            dt = (qsig >> 4) * gain + ((k0 * d0 + k1 * d1) >> 12);
            ADX_CLAMP(dt);
            d1 = d0;
            d0 = dt;
            *obuf++ = dt;
            qsig = AdxQtbl[qsig & 0xF];
            dt = qsig * gain + ((k0 * d0 + k1 * d1) >> 12);
            ADX_CLAMP(dt);
            d1 = d0;
            d0 = dt;
            *obuf++ = dt;
        }
    }
    dly[0] = d0;
    dly[1] = d1;
    return nblk;
}

/* Decodes stereo blocks, nblk counting those of both channels, and writes 0.7 times the sum of the
 * two channels to both outputs. */
Sint32 ADX_DecodeSte4AsMono(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r,
                            Sint16 *dly_r, Sint16 k0, Sint16 k1, Sint16 *key, Sint16 km,
                            Sint16 ka) {
    Uint8 *ibufdt = (Uint8 *)ibuf;
    Sint32 d1_l;
    Sint32 d1_r;
    Sint32 d0_r;
    Sint32 d0_l;
    Sint32 blkno2;
    Sint32 qsig_l;
    Sint32 qsig_r;
    Sint16 gain_l;
    Sint16 gain_r;
    Sint16 code;
    Sint32 dt;
    Sint32 nblk2;
    Sint32 sno;

    nblk2 = nblk / 2;
    d0_l = dly_l[0];
    d1_l = dly_l[1];
    d0_r = dly_r[0];
    d1_r = dly_r[1];
    for (blkno2 = 0; blkno2 < nblk2; blkno2++) {
        code = *(Sint16 *)ibufdt;
        if (code & 0x8000) {
            return blkno2 * 2;
        }
        gain_l = ((code ^ *key) & 0x1FFF) + 1;
        *key = *key * km + ka;
        *key &= 0x7FFF;
        code = *(Sint16 *)(ibufdt + 0x12);
        if (code & 0x8000) {
            return blkno2 * 2;
        }
        gain_r = ((code ^ *key) & 0x1FFF) + 1;
        *key = *key * km + ka;
        *key &= 0x7FFF;
        ibufdt += 2;
        for (sno = 0; sno < 32; sno += 2) {
            qsig_l = *(Sint8 *)ibufdt;
            qsig_r = *(Sint8 *)(ibufdt + 0x12);
            ibufdt++;
            dt = (qsig_l >> 4) * gain_l + ((k0 * d0_l + k1 * d1_l) >> 12);
            ADX_CLAMP(dt);
            d1_l = d0_l;
            d0_l = dt;
            dt = (qsig_r >> 4) * gain_r + ((k0 * d0_r + k1 * d1_r) >> 12);
            ADX_CLAMP(dt);
            d1_r = d0_r;
            d0_r = dt;
            dt = (d0_l + d0_r) * 7 / 10;
            ADX_CLAMP(dt);
            qsig_l = AdxQtbl[qsig_l & 0xF];
            qsig_r = AdxQtbl[qsig_r & 0xF];
            *obuf_l++ = *obuf_r++ = dt;
            dt = qsig_l * gain_l + ((k0 * d0_l + k1 * d1_l) >> 12);
            ADX_CLAMP(dt);
            d1_l = d0_l;
            d0_l = dt;
            dt = qsig_r * gain_r + ((k0 * d0_r + k1 * d1_r) >> 12);
            ADX_CLAMP(dt);
            d1_r = d0_r;
            d0_r = dt;
            dt = (d0_l + d0_r) * 7 / 10;
            ADX_CLAMP(dt);
            *obuf_l++ = *obuf_r++ = dt;
        }
        ibufdt += 0x12;
    }
    dly_l[0] = d0_l;
    dly_l[1] = d1_l;
    dly_r[0] = d0_r;
    dly_r[1] = d1_r;
    return nblk;
}

/* Decodes stereo blocks. Returns the number of blocks of both channels together. */
Sint32 ADX_DecodeSte4AsSte(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r,
                           Sint16 *dly_r, Sint16 k0, Sint16 k1, Sint16 *key, Sint16 km, Sint16 ka) {
    Uint8 *ibufdt = (Uint8 *)ibuf;
    Sint32 d1_l;
    Sint32 d1_r;
    Sint32 d0_r;
    Sint32 d0_l;
    Sint32 blkno2;
    Sint32 qsig_l;
    Sint32 qsig_r;
    Sint16 gain_l;
    Sint16 gain_r;
    Sint16 code;
    Sint32 dt;
    Sint32 nblk2;
    Sint32 sno;

    nblk2 = nblk / 2;
    d0_l = dly_l[0];
    d1_l = dly_l[1];
    d0_r = dly_r[0];
    d1_r = dly_r[1];
    for (blkno2 = 0; blkno2 < nblk2; blkno2++) {
        code = *(Sint16 *)ibufdt;
        if (code & 0x8000) {
            return blkno2 * 2;
        }
        gain_l = ((code ^ *key) & 0x1FFF) + 1;
        *key = *key * km + ka;
        *key &= 0x7FFF;
        code = *(Sint16 *)(ibufdt + 0x12);
        if (code & 0x8000) {
            return blkno2 * 2;
        }
        gain_r = ((code ^ *key) & 0x1FFF) + 1;
        *key = *key * km + ka;
        *key &= 0x7FFF;
        ibufdt += 2;
        for (sno = 0; sno < 32; sno += 2) {
            qsig_l = *(Sint8 *)ibufdt;
            qsig_r = *(Sint8 *)(ibufdt + 0x12);
            ibufdt++;
            dt = (qsig_l >> 4) * gain_l + ((k0 * d0_l + k1 * d1_l) >> 12);
            ADX_CLAMP(dt);
            d1_l = d0_l;
            d0_l = dt;
            dt = (qsig_r >> 4) * gain_r + ((k0 * d0_r + k1 * d1_r) >> 12);
            ADX_CLAMP(dt);
            d1_r = d0_r;
            d0_r = dt;
            qsig_l = AdxQtbl[qsig_l & 0xF];
            qsig_r = AdxQtbl[qsig_r & 0xF];
            *obuf_l++ = d0_l;
            *obuf_r++ = d0_r;
            dt = qsig_l * gain_l + ((k0 * d0_l + k1 * d1_l) >> 12);
            ADX_CLAMP(dt);
            d1_l = d0_l;
            d0_l = dt;
            dt = qsig_r * gain_r + ((k0 * d0_r + k1 * d1_r) >> 12);
            ADX_CLAMP(dt);
            d1_r = d0_r;
            d0_r = dt;
            *obuf_l++ = d0_l;
            *obuf_r++ = d0_r;
        }
        ibufdt += 0x12;
    }
    dly_l[0] = d0_l;
    dly_l[1] = d1_l;
    dly_r[0] = d0_r;
    dly_r[1] = d1_r;
    return nblk;
}

/* Decodes stereo blocks, to mono if adx_decode_output_mono_flag is set. */
Sint32 ADX_DecodeSte4(Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *dly_l, Sint16 *obuf_r,
                      Sint16 *dly_r, Sint16 k0, Sint16 k1, Sint16 *key, Sint16 km, Sint16 ka) {
    if (adx_decode_output_mono_flag == 0) {
        return ADX_DecodeSte4AsSte(ibuf, nblk, obuf_l, dly_l, obuf_r, dly_r, k0, k1, key, km, ka);
    }
    return ADX_DecodeSte4AsMono(ibuf, nblk, obuf_l, dly_l, obuf_r, dly_r, k0, k1, key, km, ka);
}
