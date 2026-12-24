/* CRI ADXSJE (adx_sje.c): encodes samples of 16 bits as ADX, from a joint for each channel into one
 * joint.
 *
 * ADX stores a block of 32 samples in 18 bytes. The first two are the scale of the block; the
 * others have four bits for each sample, the difference to the value predicted from the two samples
 * before it. The encoder predicts from the samples that the decoder will have and not from the
 * original ones, so that rounding errors do not add up.
 *
 * This game only needs the header (ADXT_InsertHdrSfa). The members of the handle are named after
 * the functions that set or return them, most of which are not in this game. */
#include <string.h>

#include "CRI/adx.h"
#include "CRI/adx_dcd.h"
#include "CRI/adx_sje.h"
#include "CRI/sj.h"
#include "CRI/skg.h"
#include "layout_check.h"

#define ADXSJE_MAX_OBJ 8
#define ADXSJE_MAX_FLT 16
#define ADXSJE_MAX_NCH 2
#define ADXSJE_BLK_NSMPL 32
#define ADXSJE_BLK_LEN 18

#define ADXSJE_NSMPL_INF 0x7FFF0000 /* the length is not known */

/* ADXSJE_OBJ.stat */
#define ADXSJE_STAT_PREP 1 /* writes the header when the first samples are there */
#define ADXSJE_STAT_EXEC 2
#define ADXSJE_STAT_END 3

/* One step of the four bits for a sample that is scaled to 16 bits */
#define ADXSJE_QSTEP (0x7FFF / 7)

/* These evaluate their arguments twice. The order of the arguments is that of the original. */
#define ADXSJE_MAX(a, b) (((a) > (b)) ? (a) : (b))
#define ADXSJE_MIN(a, b) (((a) < (b)) ? (a) : (b))
#define ADXSJE_ABS(a) (((a) < 0) ? -(a) : (a))
#define ADXSJE_CLIP16(a) ADXSJE_MIN(0x7FFF, ADXSJE_MAX(-0x8000, (a)))

/* The filter of the decoder: adds the predicted value to a difference */
typedef struct {
    Sint8 used;  /* 0x00 */
    Sint8 x01;   /* 0x01 */
    Sint16 x02;  /* 0x02 */
    Sint16 k0;   /* 0x04 coefficients, as fixed-point numbers with 12 bits */
    Sint16 k1;   /* 0x06 */
    Sint16 dly1; /* 0x08 the last sample */
    Sint16 dly2; /* 0x0A and the one before */
} ADXSJE_IIRFLT;
CHECK_SIZEOF(ADXSJE_IIRFLT, 0xC);

/* The filter of the encoder: subtracts the predicted value from a sample */
typedef struct {
    Sint8 used;                     /* 0x00 */
    Sint8 x01;                      /* 0x01 */
    Sint16 x02;                     /* 0x02 */
    Sint16 k0;                      /* 0x04 as above */
    Sint16 k1;                      /* 0x06 */
    Sint16 dly1;                    /* 0x08 */
    Sint16 dly2;                    /* 0x0A */
    Sint32 x0c;                     /* 0x0C */
    Sint32 x10;                     /* 0x10 */
    Sint32 nsmpl;                   /* 0x14 samples in a block */
    Sint16 rsig[ADXSJE_BLK_NSMPL];  /* 0x18 differences of the block */
    Sint8 rsig_q[ADXSJE_BLK_NSMPL]; /* 0x58 the same as they are stored; nothing reads them */
    Sint32 maxabs;                  /* 0x78 the largest difference */
    Sint16 scale;                   /* 0x7C */
    Float64 gain;                   /* 0x80 scales the largest difference to 16 bits */
    ADXSJE_IIRFLT *iir;             /* 0x88 */
    Sint32 x8c;                     /* 0x8C */
} ADXSJE_PRDFLT;
CHECK_SIZEOF(ADXSJE_PRDFLT, 0x90);

typedef struct ADXSJE_OBJ {
    Sint8 used;                                   /* 0x00 */
    Sint8 stat;                                   /* 0x01 ADXSJE_STAT_* */
    Sint8 maxnch;                                 /* 0x02 */
    Sint8 stopflg;                                /* 0x03 only the end code is missing */
    SJ sji[ADXSJE_MAX_NCH];                       /* 0x04 */
    SJ sjo;                                       /* 0x0C */
    Sint32 x10[6];                                /* 0x10 */
    Sint32 x28;                                   /* 0x28 */
    Sint32 enc_dtlen;                             /* 0x2C bytes written */
    Sint32 enc_nsmpl;                             /* 0x30 samples encoded */
    Sint32 x34;                                   /* 0x34 */
    Sint32 x38;                                   /* 0x38 */
    Sint32 nsmpl;                                 /* 0x3C samples to encode */
    Sint32 x40;                                   /* 0x40 total_nsmpl, rounded up to whole blocks */
    Sint32 blksmpl;                               /* 0x44 samples in a block */
    Sint32 hdinfo_size;                           /* 0x48 */
    Sint32 code;                                  /* 0x4C */
    Sint32 blklen;                                /* 0x50 bytes in a block */
    Sint32 bps;                                   /* 0x54 bits for a sample */
    Sint32 nch;                                   /* 0x58 */
    Sint32 sfreq;                                 /* 0x5C */
    Sint32 total_nsmpl;                           /* 0x60 for the header */
    Sint32 cof;                                   /* 0x64 cut-off frequency */
    Sint32 lpins_nsmpl;                           /* 0x68 silence in front of the sound */
    Sint32 nloop;                                 /* 0x6C */
    Sint32 lpstart_pos;                           /* 0x70 in samples */
    Sint32 lpstart_ofst;                          /* 0x74 in bytes */
    Sint32 lpend_pos;                             /* 0x78 */
    Sint32 lpend_ofst;                            /* 0x7C */
    ADXSJE_PRDFLT *pflt[ADXSJE_MAX_NCH];          /* 0x80 */
    Sint16 dly1[ADXSJE_MAX_NCH];                  /* 0x88 last samples of the decoder */
    Sint16 dly2[ADXSJE_MAX_NCH];                  /* 0x8C */
    Sint16 pcm[ADXSJE_MAX_NCH][ADXSJE_BLK_NSMPL]; /* 0x90 */
    Sint16 rsig[ADXSJE_MAX_NCH][ADXSJE_BLK_NSMPL]; /* 0x110 differences */
    Sint16 ssig[ADXSJE_MAX_NCH][ADXSJE_BLK_NSMPL]; /* 0x190 differences, scaled to 16 bits */
    Sint16 qsig[ADXSJE_MAX_NCH][ADXSJE_BLK_NSMPL]; /* 0x210 the same after the rounding */
    Sint16 scale[ADXSJE_MAX_NCH];                  /* 0x290 */
    Float64 gain[ADXSJE_MAX_NCH];                  /* 0x298 */
    Uint8 data[ADXSJE_MAX_NCH][16];                /* 0x2A8 what is written behind the scale */
    Sint16 idly[ADXSJE_MAX_NCH];                   /* 0x2C8 dly1 at the start, for the header */
    Sint16 idly2[ADXSJE_MAX_NCH];                  /* 0x2CC */
    Sint16 key;                                    /* 0x2D0 for encrypted files, 0 for others */
    Sint16 km;                                     /* 0x2D2 */
    Sint16 ka;                                     /* 0x2D4 */
    Sint8 ainf_flg;                                /* 0x2D6 the header has an AINF record */
    Uint8 ainf_dataid[16];                         /* 0x2D7 */
    Sint16 ainf_outvol;                            /* 0x2E8 */
    Sint16 ainf_outpan[ADXSJE_MAX_NCH];            /* 0x2EA */
    Sint8 cinf_flg;                                /* 0x2EE the header has a CINF record */
    void *cinf;                                    /* 0x2F0 */
    Sint32 cinf_len;                               /* 0x2F4 */
} ADXSJE_OBJ;
CHECK_SIZEOF(ADXSJE_OBJ, 0x2F8);

static Sint32 AdxGainDataMax = 0x1000;
static Char8 *cri_str = "(c)CRI";

/* number of users (name inferred)
 * volatile: ADXSJE_Finish loads the new count again before it tests it. It does the same in the
 * PlayStation 2 release (SLUS-21261, 0x141DC8). */
static volatile Sint32 adxsje_init_cnt = 0;

ADXSJE_OBJ adxsje_obj[ADXSJE_MAX_OBJ];
ADXSJE_IIRFLT adxsje_iirflt_obj[ADXSJE_MAX_FLT];
ADXSJE_PRDFLT adxsje_prdflt_obj[ADXSJE_MAX_FLT];

Sint32 adxsje_write68(void *buf, Sint32 size, Sint32 n, SJ sj);
ADXSJE_IIRFLT *iirflt_create(void);
void iirflt_set_coef(ADXSJE_IIRFLT *iir, Sint16 k0, Sint16 k1);
void iirflt_set_delay(ADXSJE_IIRFLT *iir, Sint16 dly1, Sint16 dly2);
void iirflt_get_delay(ADXSJE_IIRFLT *iir, Sint16 *dly1, Sint16 *dly2);
Sint16 iirflt_put_sig(ADXSJE_IIRFLT *iir, Sint16 sig);
ADXSJE_PRDFLT *pflt_create(Sint32 nsmpl);
void pflt_destroy(ADXSJE_PRDFLT *pflt);
void pflt_set_coef(ADXSJE_PRDFLT *pflt, Sint16 k0, Sint16 k1);
void pflt_calc_coef(ADXSJE_PRDFLT *pflt, Sint16 cof, Sint32 sfreq);
void pflt_set_delay(ADXSJE_PRDFLT *pflt, Sint16 dly1, Sint16 dly2);
void pflt_put_sig(ADXSJE_PRDFLT *pflt, Sint32 no, Sint16 sig);
void pflt_calc_gain(ADXSJE_PRDFLT *pflt);
Sint16 pflt_get_rsig(ADXSJE_PRDFLT *pflt, Sint32 no);
void pflt_set_rsig_q(ADXSJE_PRDFLT *pflt, Sint32 no, Sint8 rsig_q);
Sint32 adxsje_get_pcm_data(ADXSJE sje, Sint32 pos, Sint32 nsmpl, Sint16 **bufs);
Sint32 adxsje_calc_rsig(ADXSJE sje, Sint32 chno);
void adxsje_set_rsig(ADXSJE sje, Sint32 chno);
Sint32 adxsje_encode_blk(ADXSJE sje);
Sint32 adxsje_output_sdata(ADXSJE sje);
Sint32 adxsje_encode_data(ADXSJE sje);
Sint32 adxsje_write_end_code(ADXSJE sje);
Sint32 adxsje_output_header(ADXSJE sje, SJ sjo);
void adxsje_encode_prep(ADXSJE sje);
void adxsje_encode_exec(ADXSJE sje);

/* Writes n values of size bytes, in the byte order of the 68000, which is that of the GameCube too.
 * Returns n, or 0 when the joint has no room. */
Sint32 adxsje_write68(void *buf, Sint32 size, Sint32 n, SJ sj) {
    SJCK ck;
    Sint32 nbyte = size * n;
    Sint32 i;

    SJ_GetChunk(sj, SJ_LIN_FREE, nbyte, &ck);
    if (ck.len < nbyte) {
        SJ_UngetChunk(sj, SJ_LIN_FREE, &ck);
        return 0;
    }
    if (size == 4) {
        Uint32 *src = (Uint32 *)buf;
        Uint32 *dst = (Uint32 *)ck.data;
        for (i = 0; i < n; i++) {
            *dst++ = *src++;
        }
    } else if (size == 2) {
        Sint16 *src = (Sint16 *)buf;
        Sint16 *dst = (Sint16 *)ck.data;
        for (i = 0; i < n; i++) {
            *dst++ = *src++;
        }
    } else if (size == 1) {
        memcpy(ck.data, buf, (Uint16)n);
    } else {
        for (;;) {
        }
    }
    SJ_PutChunk(sj, SJ_LIN_DATA, &ck);
    return n;
}

/* (sic) Nothing sets `used`, so all filters of the encoder get the first of these. */
ADXSJE_IIRFLT *iirflt_create(void) {
    ADXSJE_IIRFLT *iir;
    Sint32 i;

    for (i = 0; i < ADXSJE_MAX_FLT; i++) {
        iir = &adxsje_iirflt_obj[i];
        if (iir->used == 0) {
            break;
        }
    }
    return (i < ADXSJE_MAX_FLT) ? iir : NULL;
}

void iirflt_set_coef(ADXSJE_IIRFLT *iir, Sint16 k0, Sint16 k1) {
    iir->k0 = k0;
    iir->k1 = k1;
}

void iirflt_set_delay(ADXSJE_IIRFLT *iir, Sint16 dly1, Sint16 dly2) {
    iir->dly1 = dly1;
    iir->dly2 = dly2;
}

void iirflt_get_delay(ADXSJE_IIRFLT *iir, Sint16 *dly1, Sint16 *dly2) {
    *dly1 = iir->dly1;
    *dly2 = iir->dly2;
}

/* sig is the next difference. Returns the sample. */
Sint16 iirflt_put_sig(ADXSJE_IIRFLT *iir, Sint16 sig) {
    Sint32 val;
    Sint16 smpl;

    if (iir == NULL) {
        return sig;
    }
    val = sig + ((iir->k0 * iir->dly1 + iir->k1 * iir->dly2) >> 12);
    smpl = ADXSJE_MIN(ADXSJE_MAX(val, -0x8000), 0x7FFF);
    iir->dly2 = iir->dly1;
    iir->dly1 = smpl;
    return smpl;
}

/* (sic) When all filters are in use, this overwrites two members of the last one before it returns
 * NULL. */
ADXSJE_PRDFLT *pflt_create(Sint32 nsmpl) {
    ADXSJE_PRDFLT *pflt;
    ADXSJE_IIRFLT *iir;
    Sint32 i;

    iir = iirflt_create();
    if (iir == NULL) {
        return NULL;
    }
    for (i = 0; i < ADXSJE_MAX_FLT; i++) {
        pflt = &adxsje_prdflt_obj[i];
        if (pflt->used == 0) {
            break;
        }
    }
    pflt->nsmpl = nsmpl;
    pflt->iir = iir;
    if (i < ADXSJE_MAX_FLT) {
        pflt->used = 1;
    } else {
        pflt = NULL;
    }
    return pflt;
}

void pflt_destroy(ADXSJE_PRDFLT *pflt) {
    if (pflt == NULL) {
        return;
    }
    pflt->used = 0;
    memset(pflt, 0, sizeof(ADXSJE_PRDFLT));
}

void pflt_set_coef(ADXSJE_PRDFLT *pflt, Sint16 k0, Sint16 k1) {
    pflt->k0 = k0;
    pflt->k1 = k1;
}

void pflt_calc_coef(ADXSJE_PRDFLT *pflt, Sint16 cof, Sint32 sfreq) {
    Sint16 k0;
    Sint16 k1;

    ADX_GetCoefficient(cof, sfreq, &k0, &k1);
    pflt_set_coef(pflt, k0, k1);
    iirflt_set_coef(pflt->iir, k0, k1);
}

void pflt_set_delay(ADXSJE_PRDFLT *pflt, Sint16 dly1, Sint16 dly2) {
    pflt->dly1 = dly1;
    pflt->dly2 = dly2;
}

/* sig is sample number no of the block. The first one starts a new block.
 * (sic) pflt is tested after its first use. */
void pflt_put_sig(ADXSJE_PRDFLT *pflt, Sint32 no, Sint16 sig) {
    Sint32 i;
    Sint32 val;
    Sint16 rsig;

    if (no == 0) {
        for (i = 0; i < pflt->nsmpl; i++) {
            pflt->rsig[i] = 0;
        }
        pflt->maxabs = 0;
    }
    if (pflt == NULL) {
        return;
    }
    val = sig - ((pflt->k0 * pflt->dly1) >> 12) - ((pflt->k1 * pflt->dly2) >> 12);
    rsig = ADXSJE_CLIP16(val);
    pflt->rsig[no] = rsig;
    if (ADXSJE_ABS(rsig) > pflt->maxabs) {
        pflt->maxabs = ADXSJE_ABS(rsig);
    }
    pflt->dly2 = pflt->dly1;
    pflt->dly1 = sig;
}

void pflt_calc_gain(ADXSJE_PRDFLT *pflt) {
    Sint32 scale;

    scale = (pflt->maxabs - 1) / 7 + 1;
    pflt->scale = ADXSJE_MAX(ADXSJE_MIN(scale, AdxGainDataMax), 1);
    if (pflt->maxabs == 0) {
        pflt->gain = 32767.0;
    } else {
        pflt->gain = 32767.0 / (Float64)pflt->maxabs;
    }
}

Sint16 pflt_get_rsig(ADXSJE_PRDFLT *pflt, Sint32 no) {
    if (pflt == NULL) {
        return 0;
    }
    return pflt->rsig[no];
}

void pflt_set_rsig_q(ADXSJE_PRDFLT *pflt, Sint32 no, Sint8 rsig_q) {
    pflt->rsig_q[no] = rsig_q;
}

/* Reads the next nsmpl samples of each channel into bufs. Returns 0 when a joint does not have as
 * many. */
Sint32 adxsje_get_pcm_data(ADXSJE sje, Sint32 pos, Sint32 nsmpl, Sint16 **bufs) {
    SJ *sji = sje->sji;
    Sint32 cnt = 0;
    Sint32 chno;
    Sint16 cknsmpl;
    SJCK ck;

    for (chno = 0; chno < sje->nch; chno++) {
        cnt = SJ_GetNumData(sji[chno], SJ_LIN_DATA) / sizeof(Sint16);
        if (cnt < nsmpl) {
            return 0;
        }
    }
    for (chno = 0; chno < sje->nch; chno++) {
        cnt = 0;
        while (cnt < nsmpl) {
            SJ_GetChunk(sji[chno], SJ_LIN_DATA, nsmpl * sizeof(Sint16), &ck);
            memcpy(bufs[chno] + cnt, ck.data, ck.len);
            cknsmpl = ck.len / sizeof(Sint16);
            cnt += cknsmpl;
            SJ_PutChunk(sji[chno], SJ_LIN_FREE, &ck);
        }
    }
    return cnt;
}

/* The differences of a channel's block. The first pass only finds the scale. The second one
 * predicts from what the decoder will have. */
Sint32 adxsje_calc_rsig(ADXSJE sje, Sint32 chno) {
    Sint16 *pcm = sje->pcm[chno];
    Sint32 i;
    ADXSJE_PRDFLT *pflt = sje->pflt[chno];
    ADXSJE_IIRFLT *iir = pflt->iir;
    Sint32 val;
    Sint32 rsig_q;
    Sint32 dval;
    Sint16 ssig;
    Sint16 smpl;
    Sint16 rsig;
    Sint16 dly1;
    Sint16 dly2;

    pflt_set_delay(pflt, sje->dly1[chno], sje->dly2[chno]);
    for (i = 0; i < sje->blksmpl; i++) {
        pflt_put_sig(pflt, i, pcm[i]);
    }
    pflt_calc_gain(pflt);
    iirflt_set_delay(pflt->iir, sje->dly1[chno], sje->dly2[chno]);
    pcm = sje->pcm[chno];
    for (i = 0; i < sje->blksmpl; i++) {
        smpl = pcm[i];
        iirflt_get_delay(iir, &dly1, &dly2);
        pflt_set_delay(pflt, dly1, dly2);
        pflt_put_sig(pflt, i, smpl);
        rsig = pflt_get_rsig(pflt, i);
        val = (Sint32)((Float64)rsig * pflt->gain);
        ssig = ADXSJE_CLIP16(val);
        if (ssig < 0) {
            rsig_q = (ssig - ADXSJE_QSTEP / 2) / ADXSJE_QSTEP;
        } else {
            rsig_q = (ssig + ADXSJE_QSTEP / 2) / ADXSJE_QSTEP;
        }
        rsig_q = ADXSJE_MIN(ADXSJE_MAX(-8, rsig_q), 7);
        pflt_set_rsig_q(pflt, i, rsig_q);
        dval = rsig_q * pflt->scale;
        ssig = ADXSJE_CLIP16(dval);
        iirflt_put_sig(pflt->iir, ssig);
    }
    return 0;
}

/* Packs the differences of a channel's block. */
void adxsje_set_rsig(ADXSJE sje, Sint32 chno) {
    Sint16 *rsig;
    Sint16 *ssig;
    Sint16 *qsig;
    Sint32 i;
    Sint32 cnt;
    Sint32 nval;
    ADXSJE_PRDFLT *pflt;
    Sint8 *data;
    Sint32 pos;
    Sint32 val;
    Sint32 tmp;
    Sint32 rsig_q;
    Sint8 byte;

    rsig = sje->rsig[chno];
    ssig = sje->ssig[chno];
    qsig = sje->qsig[chno];
    data = (Sint8 *)sje->data[chno];
    pos = -1;
    nval = 8 / sje->bps; /* values in a byte */
    pflt = sje->pflt[chno];
    cnt = 0;
    for (i = 0; i < sje->blksmpl; i++) {
        rsig[i] = pflt_get_rsig(pflt, i);
        tmp = (Sint32)((Float64)rsig[i] * pflt->gain);
        val = ADXSJE_CLIP16(tmp);
        ssig[i] = val;
        if (ssig[i] < 0) {
            rsig_q = (val - ADXSJE_QSTEP / 2) / ADXSJE_QSTEP;
        } else {
            rsig_q = (val + ADXSJE_QSTEP / 2) / ADXSJE_QSTEP;
        }
        rsig_q = ADXSJE_MIN(ADXSJE_MAX(-8, rsig_q), 7);
        tmp = (Sint32)((Float64)(rsig_q * pflt->scale) * pflt->gain);
        qsig[i] = ADXSJE_CLIP16(tmp);
        if (i % nval == 0) {
            cnt = 1;
            pos++;
            data[pos] = 0;
        }
        byte = data[pos];
        data[pos] = byte | (Sint8)((((Uint8)(rsig_q << (8 - sje->bps))) >> (8 - sje->bps))
                                   << ((nval - cnt) * sje->bps));
        cnt++;
    }
}

/* Reads and encodes a block of each channel. A short last block gets silence behind its end.
 * Returns 0 when there are not enough samples. */
Sint32 adxsje_encode_blk(ADXSJE sje) {
    Sint16 *bufs[ADXSJE_MAX_NCH];
    Sint32 nsmpl;
    Sint32 chno;
    Sint32 i;
    Sint16 dly1;
    Sint16 dly2;

    bufs[0] = sje->pcm[0];
    bufs[1] = sje->pcm[1];
    nsmpl = ADXSJE_MIN(sje->blksmpl, sje->nsmpl - sje->enc_nsmpl);
    if (adxsje_get_pcm_data(sje, sje->enc_nsmpl, nsmpl, bufs) == 0) {
        return 0;
    }
    if (nsmpl < sje->blksmpl) {
        for (chno = 0; chno < sje->nch; chno++) {
            if (bufs[chno] != NULL) {
                memset(bufs[chno] + nsmpl, 0, (sje->blksmpl - nsmpl) * sizeof(Sint16));
            }
        }
    }
    sje->enc_nsmpl += sje->blksmpl;
    for (i = 0; i < sje->nch; i++) {
        ADXSJE_PRDFLT *pflt;
        ADXSJE_IIRFLT *iir;

        adxsje_calc_rsig(sje, i);
        pflt = sje->pflt[i];
        iir = pflt->iir;
        sje->scale[i] = pflt->scale;
        sje->gain[i] = pflt->gain;
        iirflt_get_delay(iir, &dly1, &dly2);
        sje->dly1[i] = dly1;
        sje->dly2[i] = dly2;
        adxsje_set_rsig(sje, i);
    }
    return sje->blksmpl;
}

/* Writes a block of each channel. The scale is stored as one less than it is, and as 0 for silence.
 * Returns the number of bytes. */
Sint32 adxsje_output_sdata(ADXSJE sje) {
    Sint32 chno;
    Sint32 nbyte;
    SJ sjo = sje->sjo;
    Sint32 *data;
    Sint32 val;
    Sint16 scale;
    Sint8 byte;

    for (chno = 0, nbyte = 0; chno < sje->nch; chno++) {
        scale = sje->scale[chno] - 1;
        val = scale ^ sje->key;
        sje->key = sje->key * sje->km + sje->ka;
        sje->key &= 0x7FFF;
        data = (Sint32 *)sje->data[chno];
        if (data[0] == 0 && data[1] == 0 && data[2] == 0 && data[3] == 0) {
            val = 0;
        }
        scale = val;
        byte = scale >> 8;
        adxsje_write68(&byte, 1, 1, sjo);
        byte = scale;
        adxsje_write68(&byte, 1, 1, sjo);
        adxsje_write68(sje->data[chno], 1, sizeof(sje->data[chno]), sjo);
        nbyte += ADXSJE_BLK_LEN;
    }
    return nbyte;
}

/* Encodes until the output is full, the input is empty or everything is done. Returns the number of
 * bytes. */
Sint32 adxsje_encode_data(ADXSJE sje) {
    Sint32 nbyte;
    SJ sjo;

    sjo = sje->sjo;
    nbyte = 0;
    do {
        if (SJ_GetNumData(sjo, SJ_LIN_FREE) / ADXSJE_BLK_LEN / sje->nch <= 0) {
            break;
        }
        if (adxsje_encode_blk(sje) == 0) {
            break;
        }
        nbyte += adxsje_output_sdata(sje);
    } while (sje->enc_nsmpl < sje->nsmpl);
    return nbyte;
}

/* Writes the block behind the sound: the code, the length of what follows and zeros, for a sound
 * with a loop up to the next sector. Returns its length, or 0 when the output has no room. */
Sint32 adxsje_write_end_code(ADXSJE sje) {
    Sint32 nzero;
    Sint32 blklen;
    SJ sjo;
    Sint32 dtlen;
    Sint32 i;
    Uint16 val;
    Sint8 zero;

    sjo = sje->sjo;
    dtlen = sje->enc_dtlen;
    if (sje->nloop <= 0) {
        blklen = sje->blklen;
    } else {
        blklen = (dtlen + sje->blklen + 0x7FF) / 0x800 * 0x800 - dtlen;
    }
    nzero = blklen - 4;
    if (SJ_GetNumData(sjo, SJ_LIN_FREE) < blklen) {
        return 0;
    }
    val = ADX_FOOTER;
    adxsje_write68(&val, 2, 1, sjo);
    val = nzero;
    adxsje_write68(&val, 2, 1, sjo);
    zero = 0;
    for (i = 0; i < nzero; i++) {
        adxsje_write68(&zero, 1, 1, sjo);
    }
    return blklen;
}

#define ADXSJE_WRITE(buf, size, n)                                                                 \
    if (adxsje_write68((buf), (size), (n), sjo) != (n)) {                                          \
        goto err;                                                                                  \
    }

/* Writes the header. "(c)CRI" stands at its end, directly in front of the sound. Returns its
 * length, or 0 when the output has no room. */
Sint32 adxsje_output_header(ADXSJE sje, SJ sjo) {
    SJCK ck;
    Sint32 v32;
    Uint16 id;
    Sint16 v16;
    Sint16 hdinfo_size;
    Sint8 v8;
    Sint32 cripos;
    Sint32 crilen;
    Sint32 nroom;
    Sint32 len;
    Sint32 i;

    crilen = strlen(cri_str);
    SJ_GetChunk(sjo, SJ_LIN_FREE, SJCK_LEN_MAX, &ck);
    nroom = ck.len;
    SJ_UngetChunk(sjo, SJ_LIN_FREE, &ck);
    if (nroom < sje->hdinfo_size + 4) {
        return 0;
    }
    id = ADX_HDR;
    ADXSJE_WRITE(&id, 2, 1);
    hdinfo_size = sje->hdinfo_size;
    ADXSJE_WRITE(&hdinfo_size, 2, 1);
    v8 = sje->code;
    ADXSJE_WRITE(&v8, 1, 1);
    v8 = sje->blklen;
    ADXSJE_WRITE(&v8, 1, 1);
    v8 = sje->bps;
    ADXSJE_WRITE(&v8, 1, 1);
    v8 = sje->nch;
    ADXSJE_WRITE(&v8, 1, 1);
    v32 = sje->sfreq;
    ADXSJE_WRITE(&v32, 4, 1);
    v32 = sje->total_nsmpl;
    ADXSJE_WRITE(&v32, 4, 1);
    v16 = sje->cof;
    ADXSJE_WRITE(&v16, 2, 1);
    v8 = 4;
    ADXSJE_WRITE(&v8, 1, 1);
    if (sje->key == 0) {
        v8 = 0;
    } else {
        v8 = 8;
    }
    ADXSJE_WRITE(&v8, 1, 1);
    v32 = 0;
    ADXSJE_WRITE(&v32, 4, 1);
    v16 = sje->idly[0];
    ADXSJE_WRITE(&v16, 2, 1);
    v16 = sje->idly2[0];
    ADXSJE_WRITE(&v16, 2, 1);
    v16 = sje->idly[1];
    ADXSJE_WRITE(&v16, 2, 1);
    v16 = sje->idly2[1];
    ADXSJE_WRITE(&v16, 2, 1);
    len = 0x1C;
    if (sje->nloop > 0) {
        v16 = sje->lpins_nsmpl;
        ADXSJE_WRITE(&v16, 2, 1);
        v16 = sje->nloop;
        ADXSJE_WRITE(&v16, 2, 1);
        for (i = 0, len = 0x20; i < sje->nloop; i++) {
            v16 = i;
            ADXSJE_WRITE(&v16, 2, 1);
            v16 = 1;
            ADXSJE_WRITE(&v16, 2, 1);
            v32 = sje->lpstart_pos;
            ADXSJE_WRITE(&v32, 4, 1);
            v32 = sje->lpstart_ofst;
            ADXSJE_WRITE(&v32, 4, 1);
            v32 = sje->lpend_pos;
            ADXSJE_WRITE(&v32, 4, 1);
            v32 = sje->lpend_ofst;
            ADXSJE_WRITE(&v32, 4, 1);
            len += 0x14;
        }
    }
    if (sje->ainf_flg == 1) {
        if (sje->nloop == 0) {
            v32 = 0;
            ADXSJE_WRITE(&v32, 4, 1);
            len += 4;
        }
        v32 = ADX_AINF;
        ADXSJE_WRITE(&v32, 4, 1);
        v32 = 0x18;
        ADXSJE_WRITE(&v32, 4, 1);
        ADXSJE_WRITE(sje->ainf_dataid, 1, sizeof(sje->ainf_dataid));
        v16 = sje->ainf_outvol;
        ADXSJE_WRITE(&v16, 2, 1);
        v16 = 0;
        ADXSJE_WRITE(&v16, 2, 1);
        v16 = sje->ainf_outpan[0];
        ADXSJE_WRITE(&v16, 2, 1);
        v16 = sje->ainf_outpan[1];
        ADXSJE_WRITE(&v16, 2, 1);
        len += 0x20;
    }
    if (sje->cinf_flg == 1) {
        if (sje->nloop == 0) {
            v32 = 0;
            ADXSJE_WRITE(&v32, 4, 1);
            len += 4;
        }
        v32 = ADX_CINF;
        ADXSJE_WRITE(&v32, 4, 1);
        v32 = sje->cinf_len;
        ADXSJE_WRITE(&v32, 4, 1);
        len += 8;
        if (sje->cinf_len != 0 && sje->cinf != NULL) {
            ADXSJE_WRITE(sje->cinf, 1, sje->cinf_len);
            len += sje->cinf_len;
        }
    }
    v8 = 0;
    cripos = sje->hdinfo_size - crilen;
    while (len < cripos) {
        ADXSJE_WRITE(&v8, 1, 1);
        len++;
    }
    ADXSJE_WRITE(cri_str, 1, crilen);
    len += crilen;
    return len + 4;
err:
    return 0;
}

void ADXSJE_Init(void) {
    if (adxsje_init_cnt == 0) {
        SKG_Init();
        memset(adxsje_obj, 0, sizeof(adxsje_obj));
    }
    adxsje_init_cnt++;
}

void ADXSJE_Finish(void) {
    adxsje_init_cnt--;
    if (adxsje_init_cnt == 0) {
        SKG_Finish();
        memset(adxsje_obj, 0, sizeof(adxsje_obj));
    }
}

/* sji are the joints that bring the samples of the maxnch channels. */
ADXSJE ADXSJE_Create(Sint32 maxnch, SJ *sji, SJ sjo) {
    ADXSJE sje;
    Sint32 i;

    for (i = 0; i < ADXSJE_MAX_OBJ; i++) {
        if (adxsje_obj[i].used == 0) {
            break;
        }
    }
    if (i == ADXSJE_MAX_OBJ) {
        return NULL;
    }
    sje = &adxsje_obj[i];
    sje->maxnch = maxnch;
    for (i = 0; i < maxnch; i++) {
        sje->sji[i] = sji[i];
    }
    sje->sjo = sjo;
    sje->stat = 0;
    sje->x28 = 0;
    sje->enc_dtlen = 0;
    sje->enc_nsmpl = 0;
    sje->x34 = ADXSJE_NSMPL_INF;
    sje->hdinfo_size = ADX_CalcHdrInfoLen(0, 0, 4, 4);
    sje->code = 3;
    sje->nch = maxnch;
    sje->sfreq = 44100;
    sje->bps = 4;
    sje->blklen = ADXSJE_BLK_LEN;
    sje->blksmpl = (sje->blklen - 2) * 8 / sje->bps;
    sje->total_nsmpl = ADXSJE_NSMPL_INF;
    sje->cof = 500;
    sje->lpins_nsmpl = 0;
    sje->nloop = 0;
    sje->lpstart_pos = 0;
    sje->lpstart_ofst = 0;
    sje->lpend_pos = 0;
    sje->lpend_ofst = 0;
    sje->x38 = 0;
    sje->nsmpl = 0;
    sje->x40 = ((sje->total_nsmpl - 1) / sje->blksmpl + 1) * sje->blksmpl;
    sje->pflt[0] = pflt_create(sje->blksmpl);
    sje->pflt[1] = pflt_create(sje->blksmpl);
    sje->idly[0] = sje->idly2[0] = 0;
    sje->idly[1] = sje->idly2[1] = 0;
    sje->ainf_flg = 0;
    sje->ainf_outvol = 0;
    sje->ainf_outpan[0] = -128;
    sje->ainf_outpan[1] = -128;
    memset(sje->ainf_dataid, 0, sizeof(sje->ainf_dataid));
    sje->used = 1;
    return sje;
}

void ADXSJE_Destroy(ADXSJE sje) {
    if (sje == NULL) {
        return;
    }
    ADXCRS_Lock();
    if (sje->pflt[0] != NULL) {
        pflt_destroy(sje->pflt[0]);
    }
    if (sje->pflt[1] != NULL) {
        pflt_destroy(sje->pflt[1]);
    }
    /* cppcheck-suppress pointerSize ; (sic) four bytes and not the whole handle */
    memset(sje, 0, sizeof(sje));
    ADXCRS_Unlock();
}

/* Puts the silence of lpins_nsmpl samples into the input. Never returns when that has no room. */
void ADXSJE_Start(ADXSJE sje) {
    Sint32 chno;
    Sint32 nbyte;
    SJCK ck;

    for (chno = 0; chno < sje->nch; chno++) {
        nbyte = sje->lpins_nsmpl * sizeof(Sint16);
        if (nbyte <= 0) {
            continue;
        }
        SJ_GetChunk(sje->sji[chno], SJ_LIN_FREE, nbyte, &ck);
        if (ck.len != nbyte) {
            SJ_UngetChunk(sje->sji[chno], SJ_LIN_FREE, &ck);
            for (;;) {
            }
        }
        memset(ck.data, 0, ck.len);
        SJ_PutChunk(sje->sji[chno], SJ_LIN_DATA, &ck);
    }
    sje->x28 = 0;
    sje->enc_dtlen = 0;
    sje->enc_nsmpl = 0;
    sje->stopflg = 0;
    sje->stat = ADXSJE_STAT_PREP;
}

void ADXSJE_Stop(ADXSJE sje) {
    sje->stopflg = 1;
}

/* ADXSJE_SetConfigSfa has its own copies of the next four functions, so the linker dropped them. */
void ADXSJE_SetSfreq(ADXSJE sje, Sint32 sfreq) {
    sje->sfreq = sfreq;
}

void ADXSJE_SetHdInfoSize(ADXSJE sje, Sint32 size) {
    sje->hdinfo_size = size;
}

void ADXSJE_SetNumChan(ADXSJE sje, Sint32 nch) {
    sje->nch = nch;
}

void ADXSJE_SetTotalNumSmpl(ADXSJE sje, Sint32 nsmpl) {
    sje->nsmpl = nsmpl;
    sje->total_nsmpl = nsmpl;
}

/* The settings for the sound of a movie (SFA), which has a header of 0x120 bytes. */
void ADXSJE_SetConfigSfa(ADXSJE sje, Sint32 nch, Sint32 sfreq, Sint32 nsmpl) {
    ADXSJE_SetNumChan(sje, nch);
    ADXSJE_SetSfreq(sje, sfreq);
    ADXSJE_SetTotalNumSmpl(sje, nsmpl);
    ADXSJE_SetHdInfoSize(sje, 0x120 - 4);
}

/* ADXSJE_STAT_PREP: the decoder starts with the first sample as if it had been the same before. */
void adxsje_encode_prep(ADXSJE sje) {
    Sint32 nbyte;
    SJCK ck;
    SJ sjo;
    Sint32 chno;

    sjo = sje->sjo;
    for (chno = 0; chno < sje->nch; chno++) {
        SJ_GetChunk(sje->sji[chno], SJ_LIN_DATA, sizeof(Sint16), &ck);
        if (ck.len == 0) {
            break;
        }
        sje->idly[chno] = sje->idly2[chno] = *(Sint16 *)ck.data;
        SJ_UngetChunk(sje->sji[chno], SJ_LIN_DATA, &ck);
    }
    if (chno < sje->nch) {
        return;
    }
    for (chno = 0; chno < sje->nch; chno++) {
        sje->dly1[chno] = sje->idly[chno];
        sje->dly2[chno] = sje->idly2[chno];
    }
    nbyte = adxsje_output_header(sje, sjo);
    if (nbyte == 0) {
        return;
    }
    sje->enc_dtlen += nbyte;
    for (chno = 0; chno < sje->nch; chno++) {
        pflt_calc_coef(sje->pflt[chno], sje->cof, sje->sfreq);
    }
    sje->stat = ADXSJE_STAT_EXEC;
}

/* ADXSJE_STAT_EXEC */
void adxsje_encode_exec(ADXSJE sje) {
    Sint32 nbyte;

    for (;;) {
        if (sje->stopflg == 0) {
            do {
                nbyte = adxsje_encode_data(sje);
                if (nbyte == 0) {
                    return;
                }
                sje->enc_dtlen += nbyte;
            } while (sje->enc_nsmpl < sje->nsmpl);
            sje->stopflg = 1;
        } else {
            if (adxsje_write_end_code(sje) > 0) {
                sje->stat = ADXSJE_STAT_END;
            }
            return;
        }
    }
}

void ADXSJE_ExecHndl(ADXSJE sje) {
    if (sje->stat == ADXSJE_STAT_PREP) {
        adxsje_encode_prep(sje);
    } else if (sje->stat == ADXSJE_STAT_EXEC) {
        adxsje_encode_exec(sje);
    }
}

void ADXSJE_ExecServer(void) {
    Sint32 i;

    for (i = 0; i < ADXSJE_MAX_OBJ; i++) {
        if (adxsje_obj[i].used == 1) {
            ADXSJE_ExecHndl(&adxsje_obj[i]);
        }
    }
}
