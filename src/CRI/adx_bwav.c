/* CRI ADXB WAVE decoder (adx_bwav.c): reads the header of a WAVE file and copies its samples into
 * the decoder's output ring. */
#include <string.h>

#include "CRI/adx_b.h"
#include "layout_check.h"

/* ADX_BASIC.cdctype of this file's decoders. */
#define WAV_CDC_PCM16 0
#define WAV_CDC_PCM8 1
#define WAV_CDC_ADPCM4 2

/* The "fmt " chunk (little-endian), with the names of the Windows headers. */
typedef struct tWAVEFORMATEX {
    Uint16 wFormatTag;      /* 0x00 1: PCM */
    Uint16 nChannels;       /* 0x02 */
    Uint32 nSamplesPerSec;  /* 0x04 */
    Uint32 nAvgBytesPerSec; /* 0x08 */
    Uint16 nBlockAlign;     /* 0x0C bytes per sample of all channels */
    Uint16 wBitsPerSample;  /* 0x0E */
    Uint16 cbSize;          /* 0x10 */
} WAVEFORMATEX;
CHECK_SIZEOF(WAVEFORMATEX, 0x14);

/* Reads the header, whose length up to the first sample goes to *dlen and its encoding (WAV_CDC_*)
 * to *cdc. The chunks are searched byte by byte. */
Sint32 ADX_DecodeInfoWav(Sint8 *ibuf, Sint32 ibuflen, Sint16 *dlen, Sint8 *code, Sint8 *bps,
                         Sint8 *blksize, Sint8 *nch, Sint32 *sfreq, Sint32 *total_nsmpl,
                         Sint32 *nsmpl_blk, Sint16 *cdc) {
    static Char8 *fmt_id = "fmt ";
    static Char8 *data_id = "data";
    WAVEFORMATEX *wfex;
    Sint32 i;
    Sint32 wavsize;

    for (i = 0; i < ibuflen; i++) {
        if (memcmp(&ibuf[i], fmt_id, 4) == 0) {
            break;
        }
    }
    if (i == ibuflen) {
        return -1;
    }
    if (i % 4 != 0) {
        return -1;
    }
    wfex = (WAVEFORMATEX *)&ibuf[i + 8];
    if ((Sint16)SWAP16(wfex->wFormatTag) > 1) {
        return -1;
    }
    for (i = 0; i < ibuflen; i++) {
        if (memcmp(&ibuf[i], data_id, 4) == 0) {
            break;
        }
    }
    if (i == ibuflen) {
        return -1;
    }
    wavsize = SWAP32(*(Uint32 *)&ibuf[i + 4]);
    *dlen = i + 8;
    *code = -1;
    *sfreq = SWAP32(wfex->nSamplesPerSec);
    *nch = SWAP16(wfex->nChannels);
    *bps = SWAP16(wfex->wBitsPerSample);
    *blksize = SWAP16(wfex->nBlockAlign);
    /* (sic) The block size and the number of channels are checked after the divisions. */
    *total_nsmpl = wavsize / *blksize;
    *nsmpl_blk = 1;
    if (*bps == 16) {
        *cdc = WAV_CDC_PCM16;
    } else if (*bps == 8) {
        *cdc = WAV_CDC_PCM8;
    } else if (*bps == 4) {
        *blksize = *nch * 2;
        *nsmpl_blk = 4;
        *total_nsmpl = wavsize / 2 / *nch;
        *bps = 16;
        *cdc = WAV_CDC_ADPCM4;
    }
    if (*bps == 0) {
        return -1;
    }
    if (*blksize == 0) {
        return -1;
    }
    if (*nch <= 0 || *nch > 2) {
        return -1;
    }
    if (*sfreq == 0) {
        return -1;
    }
    return 0;
}

/* Reads the header for ADXB_DecodeHeader and prepares the decoder. Returns the header's length, 0
 * if it cannot be read. */
Sint32 ADXB_DecodeHeaderWav(ADXB adxb, Sint8 *ibuf, Sint32 ibuflen) {
    Sint16 dlen;

    adxb->hdcdflag = 1;
    if (ADX_DecodeInfoWav(ibuf, ibuflen, &dlen, &adxb->code, &adxb->bps, &adxb->blklen, &adxb->nch,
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
    adxb->fmttype = ADXB_TYPE_WAV;
    return dlen;
}

/* Copies 16-bit samples into the output ring, as many as the input has and the ring has room
 * for. */
void ADXB_ExecOneWav16(ADXB adxb) {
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
                pcmbuf_l[i] = SWAP16(ibuf[i * 2]);
                pcmbuf_r[i] = SWAP16(ibuf[i * 2 + 1]);
            }
        } else {
            for (i = 0; i < ndata; i++) {
                pcmbuf_l[i] = SWAP16(ibuf[i]);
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

/* The same for 8-bit samples, which are unsigned in the file. */
void ADXB_ExecOneWav8(ADXB adxb) {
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
                pcmbuf_l[i] = (ibuf[i * 2] - 0x80) << 8;
                pcmbuf_r[i] = (ibuf[i * 2 + 1] - 0x80) << 8;
            }
        } else {
            for (i = 0; i < ndata; i++) {
                pcmbuf_l[i] = (ibuf[i] - 0x80) << 8;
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

/* The same for the 4-bit encoding, though nothing is decoded here: each pair of bytes becomes a
 * sample. In stereo the first two bytes of a group of four are the lower halves of the left and the
 * right sample. */
void ADXB_ExecOneWav4(ADXB adxb) {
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
                pcmbuf_l[i] = ibuf[i * 4] | (ibuf[i * 4 + 2] << 8);
                pcmbuf_r[i] = ibuf[i * 4 + 1] | (ibuf[i * 4 + 3] << 8);
            }
        } else {
            for (i = 0; i < ndata; i++) {
                pcmbuf_l[i] = ibuf[i * 2] | (ibuf[i * 2 + 1] << 8);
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

/* Whether the data begins with "RIFF" .... "WAVE". */
Sint32 ADXB_CheckWav(Sint8 *ibuf) {
    if (memcmp(ibuf, "RIFF", 4) == 0 && memcmp(&ibuf[8], "WAVE", 4) == 0) {
        return 1;
    }
    return 0;
}

void ADXB_ExecOneWav(ADXB adxb) {
    if (adxb->cdctype == WAV_CDC_ADPCM4) {
        ADXB_ExecOneWav4(adxb);
    } else if (adxb->cdctype == WAV_CDC_PCM8) {
        ADXB_ExecOneWav8(adxb);
    } else if (adxb->cdctype == WAV_CDC_PCM16) {
        ADXB_ExecOneWav16(adxb);
    }
}
