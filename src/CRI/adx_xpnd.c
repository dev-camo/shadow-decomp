/* CRI ADXPD (adx_xpnd.c): the expander between the basic decoder (adx_bsc.c) and the sample
 * decoders (adx_dcd5.c). A handle holds one job (input blocks and output buffers) and what the
 * prediction needs from job to job: the last two samples of each channel, the coefficients and the
 * key of the scales. */
#include <string.h>

#include "CRI/adx_b.h"
#include "CRI/adx_dcd.h"

#define ADXPD_MAX_OBJ 16

Sint32 adxpd_internal_error = 0;
ADX_XPDOBJ adxpd_obj[ADXPD_MAX_OBJ];

void ADXPD_Init(void) {
    memset(adxpd_obj, 0, sizeof(adxpd_obj));
}

/* Null when all handles are in use. The coefficients start as those of a cut-off frequency of 500
 * Hz at 44.1 kHz. */
ADXPD ADXPD_Create(void) {
    Sint32 no;
    ADXPD xpd;

    for (no = 0; no < ADXPD_MAX_OBJ; no++) {
        if (adxpd_obj[no].used == 0) {
            break;
        }
    }
    if (no == ADXPD_MAX_OBJ) {
        return NULL;
    }
    xpd = &adxpd_obj[no];
    memset(xpd, 0, sizeof(ADX_XPDOBJ));
    xpd->used = 1;
    xpd->xno = no;
    xpd->mode = 0;
    xpd->stat = ADXPD_STAT_STOP;
    ADX_GetCoefficient(500, 44100, &xpd->k[0], &xpd->k[1]);
    memset(xpd->dly, 0, sizeof(xpd->dly));
    return xpd;
}

/* Sets the coefficients for the cut-off frequency cof. */
void ADXPD_SetCoef(ADXPD xpd, Sint32 sfreq, Sint32 cof) {
    ADX_GetCoefficient(cof, sfreq, &xpd->k[0], &xpd->k[1]);
}

/* Sets the last sample (idly) and the one before it (idly2) of each channel. */
void ADXPD_SetDly(ADXPD xpd, Sint16 *idly, Sint16 *idly2) {
    xpd->dly[0][0] = idly[0];
    xpd->dly[0][1] = idly2[0];
    xpd->dly[1][0] = idly[1];
    xpd->dly[1][1] = idly2[1];
}

void ADXPD_GetDly(ADXPD xpd, Sint16 *idly, Sint16 *idly2) {
    idly[0] = xpd->dly[0][0];
    idly2[0] = xpd->dly[0][1];
    idly[1] = xpd->dly[1][0];
    idly2[1] = xpd->dly[1][1];
}

/* Sets the key of the scales, its factor and its addend. */
void ADXPD_SetExtPrm(ADXPD xpd, Sint16 key, Sint16 km, Sint16 ka) {
    xpd->key = key;
    xpd->km = km;
    xpd->ka = ka;
}

void ADXPD_GetExtPrm(ADXPD xpd, Sint16 *key, Sint16 *km, Sint16 *ka) {
    *key = xpd->key;
    *km = xpd->km;
    *ka = xpd->ka;
}

void ADXPD_Destroy(ADXPD xpd) {
    if (xpd != NULL) {
        xpd->used = 0;
        memset(xpd, 0, sizeof(ADX_XPDOBJ));
    }
}

Sint32 ADXPD_GetStat(ADXPD xpd) {
    return xpd->stat;
}

/* Enters a job of nblk mono blocks. Returns 0 while another job is entered. */
Sint32 ADXPD_EntryMono(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *obuf_r) {
    if (xpd->stat == ADXPD_STAT_STOP) {
        xpd->xprm.nch = 1;
        xpd->xprm.ibuf = ibuf;
        xpd->xprm.nblk = nblk;
        xpd->xprm.obuf_l = obuf_l;
        xpd->xprm.obuf_r = obuf_r;
        return 1;
    }
    return 0;
}

/* Enters a job of nblk stereo blocks, counting those of both channels. */
Sint32 ADXPD_EntrySte(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *obuf_r) {
    if (xpd->stat == ADXPD_STAT_STOP) {
        xpd->xprm.nch = 2;
        xpd->xprm.ibuf = ibuf;
        xpd->xprm.nblk = nblk;
        xpd->xprm.obuf_l = obuf_l;
        xpd->xprm.obuf_r = obuf_r;
        return 1;
    }
    return 0;
}

/* Enters a job of mono blocks that are encoded as Dolby Pro Logic II afterwards; the same as
 * ADXPD_EntryMono. The name is known from Xenoblade Chronicles. */
Sint32 ADXPD_EntryPl2(ADXPD xpd, Sint8 *ibuf, Sint32 nblk, Sint16 *obuf_l, Sint16 *obuf_r) {
    if (xpd->stat == ADXPD_STAT_STOP) {
        xpd->xprm.nch = 1;
        xpd->xprm.ibuf = ibuf;
        xpd->xprm.nblk = nblk;
        xpd->xprm.obuf_l = obuf_l;
        xpd->xprm.obuf_r = obuf_r;
        return 1;
    }
    return 0;
}

void ADXPD_Start(ADXPD xpd) {
    if (xpd->stat == ADXPD_STAT_STOP) {
        xpd->ndecblk = 0;
        xpd->stat = ADXPD_STAT_START;
    }
}

/* Drops the job and the last samples. */
void ADXPD_Stop(ADXPD xpd) {
    xpd->stat = ADXPD_STAT_STOP;
    memset(xpd->dly, 0, sizeof(xpd->dly));
}

/* Makes the handle ready for the next job; the last samples stay. */
void ADXPD_Reset(ADXPD xpd) {
    if (xpd->stat == ADXPD_STAT_DONE) {
        xpd->stat = ADXPD_STAT_STOP;
    }
}

/* Number of blocks that the last job decoded, counting those of both channels. */
Sint32 ADXPD_GetNumBlk(ADXPD xpd) {
    return xpd->ndecblk;
}

/* (PS2 0x149AE8) */
void adxpd_error(void) {
    adxpd_internal_error = 1;
}

/* Does the whole job at once. A stereo job must not end between two channels. */
void ADXPD_ExecHndl(ADXPD xpd) {
    if (xpd->stat == ADXPD_STAT_START) {
        xpd->stat = ADXPD_STAT_EXEC;
    }
    if (xpd->stat == ADXPD_STAT_EXEC) {
        if (xpd->xprm.nch == 1) {
            xpd->ndecblk =
                ADX_DecodeMono4(xpd->xprm.ibuf, xpd->xprm.nblk, xpd->xprm.obuf_l, xpd->dly[0],
                                xpd->k[0], xpd->k[1], &xpd->key, xpd->km, xpd->ka);
        } else {
            xpd->ndecblk = ADX_DecodeSte4(xpd->xprm.ibuf, xpd->xprm.nblk, xpd->xprm.obuf_l,
                                          xpd->dly[0], xpd->xprm.obuf_r, xpd->dly[1], xpd->k[0],
                                          xpd->k[1], &xpd->key, xpd->km, xpd->ka);
            if (xpd->ndecblk % 2 == 1) {
                adxpd_error();
            }
        }
        xpd->stat = ADXPD_STAT_DONE;
    }
}
