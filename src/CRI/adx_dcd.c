/* CRI ADX (adx_dcd.c): reads the header of ADX data with its records (loop, first samples, AINF)
 * and the codes between linked files, and calculates the coefficients for the prediction. */
#include <string.h>
#include <math.h>

#include "CRI/adx_dcd.h"

/* big-endian numbers in the bytes of a header */
#define ADX_LD16(p) ((((Uint8 *)(p))[0] << 8) | ((Uint8 *)(p))[1])
#define ADX_LD32(p)                                                                                \
    ((((Uint8 *)(p))[0] << 24) | (((Uint8 *)(p))[1] << 16) | (((Uint8 *)(p))[2] << 8) |            \
     ((Uint8 *)(p))[3])

/* Second-order prediction coefficients (12-bit fixed point) of the ADX high-pass for a cut-off
 * frequency of `cof` Hz at `sfreq`: k0 = 2r, k1 = -r^2 with r from the cosine of the normalised
 * cut-off. */
void ADX_GetCoefficient(Sint32 cof, Sint32 sfreq, Sint16 *k0, Sint16 *k1) {
    Float32 z;
    Float32 a;
    Float32 b;
    Float32 d;
    Float32 r;

    z = (Float32)cos(6.2831855f * (Float32)cof / (Float32)sfreq);
    a = sqrtf(2.0f) - z;
    b = sqrtf(2.0f) - 1.0f;
    d = sqrtf((a + b) * (a - b));
    r = (a - d) / b;
    *k0 = (Sint16)(4096.0f * (2.0f * r));
    *k1 = (Sint16)(4096.0f * (-r * r));
}

/* Finds the first 0x8000 header word at an even offset: stores the length of the bytes in front of
 * it in *dlen and returns 0, or stores 0 and returns -1 when there is none. */
Sint32 ADX_ScanInfoCode(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen) {
    Sint32 ptr;
    Sint32 minptr;

    minptr = 0x7FFFFFFF;
    for (ptr = 0; ptr < ibuflen - 1; ptr += 2) {
        if (*(Uint16 *)&ibuf[ptr] == ADX_HDR) {
            minptr = (ptr < minptr) ? ptr : minptr;
            break;
        }
    }
    if (minptr != 0x7FFFFFFF) {
        *dlen = minptr;
        return 0;
    }
    *dlen = 0;
    return -1;
}

/* Parses the fixed 16-byte ADX header: header length (offset field + 4), encoding type, block size
 * in bytes, bits per sample, channels, sampling rate, total samples and the derived samples per
 * block. -1 short, -2 not 0x8000. */
Sint32 ADX_DecodeInfo(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen, Sint8 *code, Sint8 *bps,
                      Sint8 *blksize, Sint8 *nch, Sint32 *sfreq, Sint32 *total_nsmpl,
                      Sint32 *nsmpl_blk) {
    if (ibuflen < 0x10) {
        return -1;
    }
    if ((Uint16)ADX_LD16(ibuf) != ADX_HDR) {
        return -2;
    }
    *dlen = ADX_LD16(ibuf + 2) + 4;
    *code = ibuf[4];
    *blksize = ibuf[5];
    *bps = ibuf[6];
    *nch = ibuf[7];
    *sfreq = ADX_LD32(ibuf + 8);
    *total_nsmpl = ADX_LD32(ibuf + 12);
    if (*bps == 0) {
        *nsmpl_blk = 0;
    } else {
        *nsmpl_blk = (*blksize - 2) * 8 / *bps;
    }
    return 0;
}

/* The encoder's high-pass cut-off frequency (Hz) at offset 0x10, used to derive the prediction
 * coefficients. */
Sint32 ADX_DecodeInfoExADPCM2(Sint8 *ibuf, Sint32 ibuflen, Sint16 *cof) {
    if (ibuflen < 0x12) {
        return -1;
    }
    if (*(Uint16 *)ibuf != ADX_HDR) {
        return -2;
    }
    if (*(Sint16 *)&ibuf[2] < 0xE) {
        return -1;
    }
    *cof = *(Uint16 *)&ibuf[0x10];
    return 0;
}

/* The version of the header (byte 0x12) and the byte behind it. Versions 3 and 4 have their loop
 * records at different places. */
Sint32 ADX_DecodeInfoExVer(Sint8 *ibuf, Sint32 ibuflen, Uint8 *ver, Uint8 *rev) {
    if (ibuflen < 0x14) {
        return -1;
    }
    if (*(Uint16 *)ibuf != ADX_HDR) {
        return -2;
    }
    if (*(Sint16 *)&ibuf[2] < 0x10) {
        return -1;
    }
    *ver = *(Uint8 *)&ibuf[0x12];
    *rev = *(Uint8 *)&ibuf[0x13];
    return 0;
}

/* The last two samples in front of the data for both channels; 0 before version 4. */
Sint32 ADX_DecodeInfoExIdly(Sint8 *ibuf, Sint32 ibuflen, Sint16 *idly, Sint16 *idly2) {
    Uint8 ver;
    Uint8 rev;

    if (ADX_DecodeInfoExVer(ibuf, ibuflen, &ver, &rev) != 0) {
        return -1;
    }
    if (ver >= 4) {
        if (ibuflen < 0x20) {
            return -1;
        }
        if (*(Uint16 *)ibuf != ADX_HDR) {
            return -2;
        }
        if (*(Sint16 *)&ibuf[2] < 0x1C) {
            return -1;
        }
        idly[0] = *(Uint16 *)&ibuf[0x18];
        idly2[0] = *(Uint16 *)&ibuf[0x1A];
        idly[1] = *(Uint16 *)&ibuf[0x1C];
        idly2[1] = *(Uint16 *)&ibuf[0x1E];
    } else {
        idly2[1] = 0;
        idly[1] = 0;
        idly2[0] = 0;
        idly[0] = 0;
    }
    return 0;
}

/* Reads the loop block (version 3 at 0x14, version 4 at 0x20): samples in front of the first block,
 * number of loops, type, start and end in samples and in bytes. -2 when there is no single loop. */
Sint32 ADX_DecodeInfoExLoop(Sint8 *ibuf, Sint32 ibuflen, Sint32 *lp_ins_nsmpl, Sint16 *nloop,
                            Sint16 *lp_type, Sint32 *lp_spos, Sint32 *lp_sofst, Sint32 *lp_epos,
                            Sint32 *lp_eofst) {
    Uint8 ver;
    Uint8 rev;
    Sint32 err;
    Sint32 lp_inf_len;
    Sint32 ptr;

    *nloop = 0;
    err = ADX_DecodeInfoExVer(ibuf, ibuflen, &ver, &rev);
    if (err != 0) {
        return err;
    }
    lp_inf_len = (ver == 4) ? 0x3C : 0x30;
    if (ibuflen < lp_inf_len) {
        return -1;
    }
    if (*(Uint16 *)ibuf != ADX_HDR) {
        return -2;
    }
    if (*(Sint16 *)&ibuf[2] < lp_inf_len - 4) {
        return -1;
    }
    ptr = 0x14;
    if (ver == 4) {
        ptr = 0x20;
    }
    *lp_ins_nsmpl = *(Sint16 *)&ibuf[ptr];
    ptr += 2;
    *nloop = *(Sint16 *)&ibuf[ptr];
    ptr += 2;
    if (*nloop != 1) {
        return -2;
    }
    ptr += 2;
    *lp_type = *(Sint16 *)&ibuf[ptr];
    ptr += 2;
    *lp_spos = *(Sint32 *)&ibuf[ptr];
    ptr += 4;
    *lp_sofst = *(Sint32 *)&ibuf[ptr];
    ptr += 4;
    *lp_epos = *(Sint32 *)&ibuf[ptr];
    ptr += 4;
    *lp_eofst = *(Sint32 *)&ibuf[ptr];
    return 0;
}

/* Reads the AINF record behind the loop record: its length, 16 bytes of data, the default output
 * volume and the panning of both channels. Returns -1 if ibuf is too short, -2 without a record. */
Sint32 ADX_DecodeInfoAinf(Sint8 *ibuf, Sint32 ibuflen, Sint32 *ainf_len, void *ainf,
                          Sint16 *def_outvol, Sint16 *def_pan) {
    Uint8 ver;
    Uint8 rev;
    Sint32 err;
    Sint32 inf_len;
    Sint32 ptr;
    Sint32 nloop;

    *ainf_len = 0;
    err = ADX_DecodeInfoExVer(ibuf, ibuflen, &ver, &rev);
    if (err != 0) {
        return err;
    }
    inf_len = (ver == 4) ? 0x48 : 0x3C;
    if (ibuflen < inf_len) {
        return -1;
    }
    if (*(Uint16 *)ibuf != ADX_HDR) {
        return -2;
    }
    if (*(Sint16 *)&ibuf[2] < inf_len - 4) {
        return -1;
    }
    ptr = 0x14;
    if (ver == 4) {
        ptr = 0x20;
    }
    ptr += 2;
    nloop = *(Sint16 *)&ibuf[ptr];
    ptr += 2;
    if (nloop != 0) {
        ptr += 0x14; /* the rest of the loop block is there only when there is a loop */
    }
    if (ADX_LD32(&ibuf[ptr]) != ADX_AINF) {
        return -2;
    }
    *ainf_len = *(Sint32 *)&ibuf[ptr + 4];
    memcpy(ainf, &ibuf[ptr + 8], 16);
    *def_outvol = *(Sint16 *)&ibuf[ptr + 0x18];
    def_pan[0] = *(Sint16 *)&ibuf[ptr + 0x1C];
    def_pan[1] = *(Sint16 *)&ibuf[ptr + 0x1E];
    return 0;
}

/* The length of the block with the end code behind the sound: a head of 4 bytes and the filling.
 * Returns -1 if ibuf has fewer than 16 bytes, -2 if this is no such block. */
Sint32 ADX_DecodeFooter(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen) {
    if (ibuflen < 0x10) {
        return -1;
    }
    if (*(Uint16 *)ibuf != ADX_FOOTER) {
        return -2;
    }
    *dlen = *(Sint16 *)&ibuf[2];
    *dlen += 4;
    return 0;
}

/* Returns the length of a header behind its first ofst bytes: 0x1C bytes, or 0x34 with a loop, then
 * infolen bytes of other records and "(c)CRI" at the end. It is rounded up so that the sound begins
 * at a multiple of align, which must not be 0. */
Sint32 ADX_CalcHdrInfoLen(Sint32 loop, Sint32 infolen, Sint32 ofst, Sint32 align) {
    if (loop == 0) {
        return (0x1B + infolen + strlen("(c)CRI") + ofst + align) / align * align - ofst;
    }
    return (0x33 + infolen + strlen("(c)CRI") + ofst + align) / align * align - ofst;
}
