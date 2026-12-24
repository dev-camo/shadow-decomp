/* CRI ADXB AU decoder (adx_bau.c): reads the header of a Sun AU file and copies its samples (u-law,
 * 8 or 16 bits wide) into the decoder's output ring. */
#include <string.h>

#include "CRI/adx_b.h"

/* The magic words as little-endian numbers. */
#define AU_SD 0x0064732E  /* ".sd" */
#define AU_SND 0x646E732E /* ".snd" */

/* Encodings in the header. */
#define AU_ENC_ULAW 1
#define AU_ENC_PCM8 2
#define AU_ENC_PCM16 3

/* ADX_BASIC.cdctype of this file's decoders. */
#define AU_CDC_PCM16 0
#define AU_CDC_PCM8 1
#define AU_CDC_ULAW 2

/* Linear value of each u-law code. */
static Sint16 ulaw_exp_table[256] = {
    -32124, -31100, -30076, -29052, -28028, -27004, -25980, -24956, -23932, -22908, -21884, -20860,
    -19836, -18812, -17788, -16764, -15996, -15484, -14972, -14460, -13948, -13436, -12924, -12412,
    -11900, -11388, -10876, -10364, -9852,  -9340,  -8828,  -8316,  -7932,  -7676,  -7420,  -7164,
    -6908,  -6652,  -6396,  -6140,  -5884,  -5628,  -5372,  -5116,  -4860,  -4604,  -4348,  -4092,
    -3900,  -3772,  -3644,  -3516,  -3388,  -3260,  -3132,  -3004,  -2876,  -2748,  -2620,  -2492,
    -2364,  -2236,  -2108,  -1980,  -1884,  -1820,  -1756,  -1692,  -1628,  -1564,  -1500,  -1436,
    -1372,  -1308,  -1244,  -1180,  -1116,  -1052,  -988,   -924,   -876,   -844,   -812,   -780,
    -748,   -716,   -684,   -652,   -620,   -588,   -556,   -524,   -492,   -460,   -428,   -396,
    -372,   -356,   -340,   -324,   -308,   -292,   -276,   -260,   -244,   -228,   -212,   -196,
    -180,   -164,   -148,   -132,   -120,   -112,   -104,   -96,    -88,    -80,    -72,    -64,
    -56,    -48,    -40,    -32,    -24,    -16,    -8,     0,      32124,  31100,  30076,  29052,
    28028,  27004,  25980,  24956,  23932,  22908,  21884,  20860,  19836,  18812,  17788,  16764,
    15996,  15484,  14972,  14460,  13948,  13436,  12924,  12412,  11900,  11388,  10876,  10364,
    9852,   9340,   8828,   8316,   7932,   7676,   7420,   7164,   6908,   6652,   6396,   6140,
    5884,   5628,   5372,   5116,   4860,   4604,   4348,   4092,   3900,   3772,   3644,   3516,
    3388,   3260,   3132,   3004,   2876,   2748,   2620,   2492,   2364,   2236,   2108,   1980,
    1884,   1820,   1756,   1692,   1628,   1564,   1500,   1436,   1372,   1308,   1244,   1180,
    1116,   1052,   988,    924,    876,    844,    812,    780,    748,    716,    684,    652,
    620,    588,    556,    524,    492,    460,    428,    396,    372,    356,    340,    324,
    308,    292,    276,    260,    244,    228,    212,    196,    180,    164,    148,    132,
    120,    112,    104,    96,     88,     80,     72,     64,     56,     48,     40,     32,
    24,     16,     8,      0,
};

/* Reads the big-endian header hdr. Returns the first sample, NULL if this is no AU header or an
 * unknown encoding. */
static void *AU_GetInfo(void *hdr, Sint32 hdrlen, Sint32 *sfreq, Sint32 *nch, Sint32 *bps,
                        Sint32 *nsmpl, Sint32 *cdc) {
    Uint8 *pdw = hdr;
    Uint32 magic;
    Sint32 hdr_size;
    Sint32 data_size;
    Uint32 encoding;

    magic = LE32(pdw);
    pdw += 4;
    if (magic != AU_SD && magic != AU_SND) {
        return NULL;
    }
    hdr_size = LE32(pdw);
    hdr_size = SWAP32(hdr_size);
    pdw += 4;
    if (hdr_size > hdrlen) {
        return NULL;
    }
    data_size = LE32(pdw);
    data_size = SWAP32(data_size);
    pdw += 4;
    encoding = LE32(pdw);
    encoding = SWAP32(encoding);
    pdw += 4;
    switch (encoding) {
    case AU_ENC_ULAW:
        *cdc = AU_CDC_ULAW;
        *bps = 8;
        break;
    case AU_ENC_PCM8:
        *cdc = AU_CDC_PCM8;
        *bps = 8;
        break;
    case AU_ENC_PCM16:
        *cdc = AU_CDC_PCM16;
        *bps = 16;
        break;
    default:
        return NULL;
    }
    *sfreq = LE32(pdw);
    *sfreq = SWAP32(*sfreq);
    pdw += 4;
    *nch = LE32(pdw);
    *nch = SWAP32(*nch);
    pdw += 4;
    /* (sic) Nothing checks the number of channels, which may be 0 in a bad header. */
    if (*cdc == AU_CDC_ULAW) {
        *nsmpl = data_size / *nch;
    } else if (*cdc == AU_CDC_PCM8) {
        *nsmpl = data_size / *nch;
    } else if (*cdc == AU_CDC_PCM16) {
        *nsmpl = data_size / 2 / *nch;
    } else {
        *nsmpl = 0x7FFF0000;
    }
    return (Uint8 *)hdr + hdr_size;
}

/* Whether the data begins with ".snd" or ".sd". */
Sint32 ADXB_CheckAu(Sint8 *ibuf) {
    if (memcmp(ibuf, ".snd", 4) == 0 || memcmp(ibuf, ".sd", 4) == 0) {
        return 1;
    }
    return 0;
}

/* Reads the header, whose length up to the first sample goes to *dlen and its encoding (AU_CDC_*)
 * to *cdc. */
Sint32 ADX_DecodeInfoAu(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen, Sint8 *code, Sint8 *bps,
                        Sint8 *blksize, Sint8 *nch, Sint32 *sfreq, Sint32 *total_nsmpl,
                        Sint32 *nsmpl_blk, Sint32 *cdc) {
    Sint8 *dt;
    Sint32 lsfreq;
    Sint32 lnch;
    Sint32 lbps;
    Sint32 lnsmpl;

    if (ibuflen < 8) {
        *dlen = 0;
        return -1;
    }
    dt = AU_GetInfo(ibuf, ibuflen, &lsfreq, &lnch, &lbps, &lnsmpl, cdc);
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
Sint32 ADXB_DecodeHeaderAu(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen) {
    Sint16 dlen;
    Sint32 cdc;

    adxb->hdcdflag = 1;
    if (ADX_DecodeInfoAu(ibuf, ibuflen, &dlen, &adxb->code, &adxb->bps, &adxb->blklen, &adxb->nch,
                         &adxb->sfreq, &adxb->total_nsmpl, &adxb->blknsmpl, &cdc) < 0) {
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
    adxb->fmttype = ADXB_TYPE_AU;
    adxb->cdctype = cdc;
    return dlen;
}

/* Copies 16-bit samples into the output ring, as many as the input has and the ring has room
 * for. */
void ADXB_ExecOneAu16(ADXB adxb) {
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
void ADXB_ExecOneAu8(ADXB adxb) {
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

/* The same for u-law samples. */
void ADXB_ExecOneAuUlaw(ADXB adxb) {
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
                pcmbuf_l[i] = ulaw_exp_table[ibuf[i * 2]];
                pcmbuf_r[i] = ulaw_exp_table[ibuf[i * 2 + 1]];
            }
        } else {
            for (i = 0; i < ndata; i++) {
                pcmbuf_l[i] = ulaw_exp_table[ibuf[i]];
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

void ADXB_ExecOneAu(ADXB adxb) {
    if (adxb->cdctype == AU_CDC_ULAW) {
        ADXB_ExecOneAuUlaw(adxb);
    } else if (adxb->cdctype == AU_CDC_PCM8) {
        ADXB_ExecOneAu8(adxb);
    } else {
        ADXB_ExecOneAu16(adxb);
    }
}
