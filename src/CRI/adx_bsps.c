/* CRI ADXB SPSD decoder (adx_bsps.c): reads the header of a Dreamcast sound file and copies its
 * 16-bit samples into the decoder's output ring. */
#include <string.h>

#include "CRI/adx_b.h"

/* ADX_BASIC.cdctype for these files. Nothing reads it. */
#define SPSD_CDC_PCM16 0
#define SPSD_CDC_PCM8 1
#define SPSD_CDC_ADPCM4 2

/* Reads the header, whose length goes to *dlen. The encoding only decides *cdc: whatever it is, the
 * data counts as 16-bit samples. */
Sint32 ADX_DecodeInfoSpsd(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen, Sint8 *code, Sint8 *bps,
                          Sint8 *blksize, Sint8 *nch, Sint32 *sfreq, Sint32 *total_nsmpl,
                          Sint32 *nsmpl_blk, Sint16 *cdc) {
    Uint8 *ibufdt = (Uint8 *)ibuf;
    Uint8 bitsize;

    *dlen = ibufdt[7] * 16;
    *nch = (ibufdt[9] & 3) + 1;
    *sfreq = *(Uint16 *)&ibufdt[0x2A];
    bitsize = ibufdt[8];
    switch (bitsize) {
    case 0:
        *bps = 16;
        *blksize = *nch * 2;
        *nsmpl_blk = 1;
        *total_nsmpl = *(Sint32 *)&ibufdt[0xC] / 2;
        *cdc = SPSD_CDC_PCM16;
        break;
    case 1:
        *bps = 8;
        *blksize = *nch;
        *nsmpl_blk = 1;
        *total_nsmpl = *(Sint32 *)&ibufdt[0xC];
        *cdc = SPSD_CDC_PCM8;
        break;
    case 2:
    case 3:
        *bps = 4;
        *blksize = *nch;
        *nsmpl_blk = 2;
        *total_nsmpl = *(Sint32 *)&ibufdt[0xC] * 2;
        *cdc = SPSD_CDC_ADPCM4;
        break;
    default:
        break;
    }
    *blksize = 2;
    *nsmpl_blk = 1;
    *total_nsmpl = *(Sint32 *)&ibufdt[0xC] / 2;
    *bps = 16;
    *code = -1;
    return 0;
}

/* Reads the header for ADXB_DecodeHeader and prepares the decoder. Returns the header's length. */
Sint32 ADXB_DecodeHeaderSpsd(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen) {
    Sint16 dlen;

    adxb->hdcdflag = 1;
    if (ADX_DecodeInfoSpsd(ibuf, ibuflen, &dlen, &adxb->code, &adxb->bps, &adxb->blklen, &adxb->nch,
                           &adxb->sfreq, &adxb->total_nsmpl, &adxb->blknsmpl, &adxb->cdctype) < 0) {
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
    adxb->fmttype = ADXB_TYPE_SPSD;
    return dlen;
}

/* Copies samples into the output ring, as many as the input has and the ring has room for. */
void ADXB_ExecOneSpsd(ADXB adxb) {
    AdxDecPara *dp = &adxb->dp;
    Uint16 *ibuf = (Uint16 *)dp->ibuf;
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
                pcmbuf_l[i] = ibuf[i * 2];
                pcmbuf_r[i] = ibuf[i * 2 + 1];
            }
        } else {
            for (i = 0; i < ndata; i++) {
                pcmbuf_l[i] = ibuf[i];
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

/* Whether the data begins with "SPSD". */
Sint32 ADXB_CheckSpsd(Sint8 *ibuf) {
    return memcmp(ibuf, "SPSD", 4) == 0;
}
