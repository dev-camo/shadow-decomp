/* CRI ADXB AIFF decoder (adx_baif.c): reads the header of an AIFF file and copies its samples, 8 or
 * 16 bits wide, into the decoder's output ring. */
#include <string.h>

#include "CRI/adx_b.h"

/* The chunk names as little-endian numbers. */
#define AIFF_FORM 0x4D524F46 /* "FORM" */
#define AIFF_AIFF 0x46464941 /* "AIFF" */
#define AIFF_COMM 0x4D4D4F43 /* "COMM" */
#define AIFF_SSND 0x444E5353 /* "SSND" */

/* ADX_BASIC.cdctype of this file's decoders. */
#define AIFF_CDC_PCM16 0
#define AIFF_CDC_PCM8 1

/* Reads the COMM and SSND chunks of the header hdr. Returns the first sample, NULL if this is no
 * AIFF header. */
static void *AIFF_GetInfo(void *hdr, Sint32 *sfreq, Sint32 *nch, Sint32 *bps, Sint32 *nsmpl) {
    Uint8 *pdw;
    Uint8 *pdwEnd;
    Uint8 *data;
    Sint32 ck_id;
    Sint32 ck_size;
    Sint32 form_type;
    Sint32 comm_ck_flag;
    Sint32 ssnd_ck_flag;
    Uint16 exp;
    Uint16 mant;
    Uint32 ssnd_ofst;

    comm_ck_flag = 0;
    ssnd_ck_flag = 0;
    data = NULL;
    pdw = hdr;
    ck_id = LE32(pdw);
    pdw += 4;
    ck_size = LE32(pdw);
    ck_size = SWAP32(ck_size);
    pdw += 4;
    form_type = LE32(pdw);
    pdw += 4;
    if (ck_id != AIFF_FORM) {
        return NULL;
    }
    if (form_type != AIFF_AIFF) {
        return NULL;
    }
    pdwEnd = pdw + ck_size - 4;
    while (pdw < pdwEnd) {
        ck_id = LE32(pdw);
        pdw += 4;
        ck_size = LE32(pdw);
        ck_size = SWAP32(ck_size);
        pdw += 4;
        switch (ck_id) {
        case AIFF_COMM:
            if (comm_ck_flag == 0) {
                if (ck_size < 18) {
                    return NULL;
                }
                comm_ck_flag = 1;
                *nch = LE16(pdw);
                *nch = SWAP16(*nch);
                pdw += 2;
                *nsmpl = LE32(pdw);
                *nsmpl = SWAP32(*nsmpl);
                pdw += 4;
                *bps = LE16(pdw);
                *bps = SWAP16(*bps);
                pdw += 2;
                /* The rate is a floating-point number of 80 bits: sign and exponent, then the
                 * mantissa, whose upper 16 bits are enough. */
                exp = LE16(pdw);
                exp = SWAP16(exp);
                pdw += 2;
                mant = LE16(pdw);
                mant = SWAP16(mant);
                pdw += 8;
                *sfreq = (Sint32)mant >> (0x400E - exp);
                if (ssnd_ck_flag != 0) {
                    return data;
                }
            }
            break;
        case AIFF_SSND:
            if (ssnd_ck_flag == 0) {
                ssnd_ck_flag = 1;
                ssnd_ofst = LE32(pdw);
                ssnd_ofst = SWAP32(ssnd_ofst);
                pdw += 4;
                /* (sic) The block size, 4 bytes behind the offset, is taken for sound data. */
                data = pdw + ssnd_ofst;
                if (comm_ck_flag != 0) {
                    return data;
                }
            }
            break;
        default:
            pdw += (ck_size + 1) & ~1;
            break;
        }
    }
    /* (sic) The original accepts a file without a "COMM" chunk and leaves the format unset. */
#ifndef SHADOW_MATCHING
    if (comm_ck_flag == 0) {
        return NULL;
    }
#endif
    return data;
}

/* Whether the data begins with "FORM" .... "AIFF". */
Sint32 ADXB_CheckAiff(Sint8 *ibuf) {
    if (memcmp(ibuf, "FORM", 4) == 0 && memcmp(&ibuf[8], "AIFF", 4) == 0) {
        return 1;
    }
    return 0;
}

/* Reads the header, whose length up to the first sample goes to *dlen. */
Sint32 ADX_DecodeInfoAiff(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen, Sint8 *code, Sint8 *bps,
                          Sint8 *blksize, Sint8 *nch, Sint32 *sfreq, Sint32 *total_nsmpl,
                          Sint32 *nsmpl_blk) {
    Sint8 *dt;
    Sint32 lsfreq;
    Sint32 lnch;
    Sint32 lbps;
    Sint32 lnsmpl;

    if (ibuflen < 0x1000) {
        *dlen = 0;
        return -1;
    }
    dt = AIFF_GetInfo(ibuf, &lsfreq, &lnch, &lbps, &lnsmpl);
    if (dt == NULL) {
        return -1;
    }
    *dlen = dt - ibuf;
    if (*dlen <= 0) {
        return -1;
    }
    *sfreq = lsfreq;
    *nch = lnch;
    *bps = lbps;
    *total_nsmpl = lnsmpl;
    *code = -1;
    *blksize = *nch * *bps / 8;
    *nsmpl_blk = 1;
    return 0;
}

/* Reads the header for ADXB_DecodeHeader and prepares the decoder. Returns the header's length, 0
 * if it cannot be read. */
Sint32 ADXB_DecodeHeaderAiff(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen) {
    Sint16 dlen;

    adxb->hdcdflag = 1;
    if (ADX_DecodeInfoAiff(ibuf, ibuflen, &dlen, &adxb->code, &adxb->bps, &adxb->blklen, &adxb->nch,
                           &adxb->sfreq, &adxb->total_nsmpl, &adxb->blknsmpl) < 0) {
        return 0;
    }
    adxb->cof = 0;
    adxb->nloop = adxb->lp_type = 0;
    adxb->lp_ins_nsmpl = adxb->lp_spos = adxb->lp_sofst = adxb->lp_epos = adxb->lp_eofst = 0;
    adxb->dp.nch = adxb->nch;
    adxb->dp.blksize = adxb->blklen;
    adxb->dp.blknsmpl = adxb->blknsmpl;
    adxb->dp.pcmbuf = adxb->pcmbuf;
    adxb->dp.pcmbsize = adxb->pcmbsize;
    adxb->dp.pcmbdist = adxb->pcmbdist;
    adxb->curwpos = 0;
    adxb->total_ndecsmpl = 0;
    adxb->fmttype = ADXB_TYPE_AIFF;
    if (adxb->bps == 8) {
        adxb->cdctype = AIFF_CDC_PCM8;
    } else {
        adxb->cdctype = AIFF_CDC_PCM16;
    }
    return dlen;
}

/* Copies 16-bit samples into the output ring, as many as the input has and the ring has room
 * for. */
void ADXB_ExecOneAiff16(ADXB adxb) {
    AdxDecPara *dp = &adxb->dp;
    Uint16 *ibuf = (Uint16 *)dp->ibuf;
    Uint16 *pcmbuf;
    Uint16 *pcmbuf_l;
    Uint16 *pcmbuf_r;
    Uint16 tmp;
    Sint32 i;
    Sint32 ndata;

    if (adxb->stat == ADXB_STAT_DECODE && ADXPD_GetStat(adxb->xpd) == ADXPD_STAT_STOP) {
        adxb->getwrfunc(adxb->getwrobj, &dp->wpos, &dp->nroom, &dp->lp_nsmpl);
        ndata = dp->pcmbsize - dp->wpos;
        if (ndata > dp->nroom) {
            ndata = dp->nroom;
        }
        if (ndata > dp->niblk) {
            ndata = dp->niblk;
        }
        pcmbuf = (Uint16 *)dp->pcmbuf;
        pcmbuf_l = &pcmbuf[dp->wpos];
        if (adxb->nch == 2) {
            pcmbuf_r = &pcmbuf[dp->pcmbdist + dp->wpos];
            for (i = 0; i < ndata; i++) {
                tmp = ibuf[i * 2];
                pcmbuf_l[i] = (tmp << 8) | (tmp >> 8);
                tmp = ibuf[i * 2 + 1];
                pcmbuf_r[i] = (tmp << 8) | (tmp >> 8);
            }
        } else {
            for (i = 0; i < ndata; i++) {
                tmp = ibuf[i];
                pcmbuf_l[i] = (tmp << 8) | (tmp >> 8);
            }
        }
        adxb->total_decsmpl = ndata;
        adxb->total_decdtlen = ndata * 2 * adxb->nch;
        adxb->stat = ADXB_STAT_WRITE;
    }
    if (adxb->stat == ADXB_STAT_WRITE) {
        adxb->addwrfunc(adxb->addwrobj, adxb->total_decdtlen, adxb->total_decsmpl);
        adxb->stat = ADXB_STAT_DONE;
    }
}

/* The same for 8-bit samples. */
void ADXB_ExecOneAiff8(ADXB adxb) {
    AdxDecPara *dp = &adxb->dp;
    Uint8 *ibuf = (Uint8 *)dp->ibuf;
    Uint16 *pcmbuf;
    Uint16 *pcmbuf_l;
    Uint16 *pcmbuf_r;
    Sint32 i;
    Sint32 ndata;

    if (adxb->stat == ADXB_STAT_DECODE && ADXPD_GetStat(adxb->xpd) == ADXPD_STAT_STOP) {
        adxb->getwrfunc(adxb->getwrobj, &dp->wpos, &dp->nroom, &dp->lp_nsmpl);
        ndata = dp->pcmbsize - dp->wpos;
        if (ndata > dp->nroom) {
            ndata = dp->nroom;
        }
        if (ndata > dp->niblk) {
            ndata = dp->niblk;
        }
        pcmbuf = (Uint16 *)dp->pcmbuf;
        pcmbuf_l = &pcmbuf[dp->wpos];
        if (adxb->nch == 2) {
            pcmbuf_r = &pcmbuf[dp->pcmbdist + dp->wpos];
            for (i = 0; i < ndata; i++) {
                pcmbuf_l[i] = ibuf[i * 2] << 8;
                pcmbuf_r[i] = ibuf[i * 2 + 1] << 8;
            }
        } else {
            for (i = 0; i < ndata; i++) {
                pcmbuf_l[i] = ibuf[i] << 8;
            }
        }
        adxb->total_decsmpl = ndata;
        adxb->total_decdtlen = ndata * adxb->nch;
        adxb->stat = ADXB_STAT_WRITE;
    }
    if (adxb->stat == ADXB_STAT_WRITE) {
        adxb->addwrfunc(adxb->addwrobj, adxb->total_decdtlen, adxb->total_decsmpl);
        adxb->stat = ADXB_STAT_DONE;
    }
}

void ADXB_ExecOneAiff(ADXB adxb) {
    if (adxb->cdctype == AIFF_CDC_PCM8) {
        ADXB_ExecOneAiff8(adxb);
    } else {
        ADXB_ExecOneAiff16(adxb);
    }
}
