/* CRI ADXSJD (adx_sjd.c): decodes what comes in through one stream joint into a ring buffer for
 * each channel, which are stream joints as well.
 *
 * The names of adxsjd_insert_proc and adxsjd_discard_proc are from Xenoblade Chronicles; those of
 * adxsjd_init_cnt and ADXSJD_SetCbDec are inferred.
 * Only functions of adx_tlk.c that nothing uses call ADXSJD_SetCbDec, ADXSJD_SetExtString,
 * ADXSJD_GetHdrLen and ADXSJD_GetFmtBps, so the linker dropped all of them.
 */
#include <string.h>

#include "CRI/adx.h"
#include "CRI/adx_b.h"
#include "CRI/adx_dcd.h"
#include "CRI/adx_sjd.h"
#include "layout_check.h"

#define ADXSJD_MAX_OBJ 16
#define ADXSJD_MAX_NCH 2

/* formats whose decoder takes the input itself: AHX and four more that this library does not
 * name */
#define ADXSJD_IS_RAW_FMT(fmt)                                                                     \
    ((fmt) == ADXB_TYPE_AHX || (fmt) == 11 || (fmt) == 12 || (fmt) == 20 || (fmt) == 15)

struct ADX_SJDEC {
    Sint8 used;                  /* 0x00 */
    Sint8 stat;                  /* 0x01 ADXSJD_STAT_* */
    Sint8 maxnch;                /* 0x02 */
    Sint8 empty_end;             /* 0x03 the stream ends when the input is empty */
    ADXB adxb;                   /* 0x04 */
    SJ sji;                      /* 0x08 input */
    SJ sjo[ADXSJD_MAX_NCH];      /* 0x0C outputs */
    SJCK cki;                    /* 0x14 input chunk handed to the decoder */
    SJCK cko[ADXSJD_MAX_NCH];    /* 0x1C output chunks being written */
    Sint32 total_decsmpl;        /* 0x2C samples decoded */
    Sint32 total_decdtlen;       /* 0x30 input bytes consumed */
    Sint32 decpos;               /* 0x34 decode position in samples */
    Sint32 maxdecsmpl;           /* 0x38 */
    Sint32 dtrpsmpl;             /* 0x3C trap position in samples (-1: none) */
    Sint32 dtrpcnt;              /* 0x40 samples since the last trap */
    Sint32 dtrpdtlen;            /* 0x44 and input bytes */
    void (*dtrpfunc)(void *obj); /* 0x48 */
    void *dtrpobj;               /* 0x4C */
    void (*dfltfunc)(void *obj, Sint32 chno, Sint8 *data, Sint32 len); /* 0x50 output filter */
    void *dfltobj;                                                     /* 0x54 */
    Sint8 spsdinfo[64];                                                /* 0x58 SPSD header copy */
    Sint32 hdrlen;                                                     /* 0x98 */
    Sint32 lnksw;         /* 0x9C linked (concatenated) files */
    Sint32 insert_nsmpl;  /* 0xA0 silence samples to insert before the output */
    Sint32 discard_nsmpl; /* 0xA4 output samples to discard */
};
CHECK_SIZEOF(struct ADX_SJDEC, 0xA8);
typedef struct ADX_SJDEC ADX_SJDEC;

/* volatile: ADXSJD_Finish loads the new count again before it tests it, in the PlayStation 2
 * release (SLUS-21261, 0x13E9B8) as well. */
static volatile Sint32 adxsjd_init_cnt = 0;

/* The library for Dolby Pro Logic II puts a function into this pointer; this game does not have
 * it. */
void (*pl2setsfreqfunc)(ADXB adxb, Sint32 sfreq) = NULL;

ADX_SJDEC adxsjd_obj[ADXSJD_MAX_OBJ];

void adxsjd_clear(ADXSJD sjd);
void adxsjd_decode_prep(ADXSJD sjd);
void *adxsjd_get_wr(void *obj, Sint32 *wpos, Sint32 *nroom, Sint32 *lp_nsmpl);
void adxsjd_decexec_start(ADXSJD sjd);
void adxsjd_decexec_end(ADXSJD sjd);
void adxsjd_decexec_extra(ADXSJD sjd);
void adxsjd_decode_exec(ADXSJD sjd);
static void adxsjd_insert_proc(ADXSJD sjd);
static void adxsjd_discard_proc(ADXSJD sjd);

/* Counts its users; only the first call does something. */
void ADXSJD_Init(void) {
    if (adxsjd_init_cnt == 0) {
        ADXB_Init();
        memset(adxsjd_obj, 0, sizeof(adxsjd_obj));
    }
    adxsjd_init_cnt++;
}

void ADXSJD_Finish(void) {
    adxsjd_init_cnt--;
    if (adxsjd_init_cnt == 0) {
        memset(adxsjd_obj, 0, sizeof(adxsjd_obj));
    }
}

/* What starts anew with each playback. */
void adxsjd_clear(ADXSJD sjd) {
    sjd->hdrlen = 0;
    sjd->total_decsmpl = 0;
    sjd->total_decdtlen = 0;
    sjd->decpos = 0;
    sjd->maxdecsmpl = 0x7FFFFFFF;
    sjd->dtrpsmpl = -1;
    sjd->dtrpcnt = 0;
    sjd->dtrpdtlen = 0;
    sjd->empty_end = 0;
    sjd->insert_nsmpl = 0;
    sjd->discard_nsmpl = 0;
}

/* Null when all handles are in use. The outputs have to be ring buffers of one size that lie one
 * behind the other: the decoder gets the first one and the distance. */
ADXSJD ADXSJD_Create(SJ sji, Sint32 maxnch, SJ *sjo) {
    ADXSJD sjd;
    Sint32 i;
    void *obuf;
    SJ sjrbf;
    Sint32 bsize;
    Sint32 xsize;

    sjrbf = sjo[0];
    for (i = 0; i < ADXSJD_MAX_OBJ; i++) {
        if (adxsjd_obj[i].used == 0) {
            break;
        }
    }
    if (i == ADXSJD_MAX_OBJ) {
        return NULL;
    }
    sjd = &adxsjd_obj[i];
    obuf = SJRBF_GetBufPtr(sjrbf);
    bsize = SJRBF_GetBufSize(sjrbf) / 2;
    xsize = SJRBF_GetXtrSize(sjrbf) / 2;
    sjd->adxb = ADXB_Create(maxnch, obuf, bsize, bsize + xsize);
    if (sjd->adxb == NULL) {
        return NULL;
    }
    ADXB_EntryGetWrFunc(sjd->adxb, adxsjd_get_wr, sjd);
    sjd->sji = sji;
    sjd->maxnch = maxnch;
    for (i = 0; i < maxnch; i++) {
        sjd->sjo[i] = sjo[i];
    }
    sjd->stat = ADXSJD_STAT_STOP;
    adxsjd_clear(sjd);
    sjd->dtrpfunc = NULL;
    sjd->dtrpobj = NULL;
    sjd->dfltfunc = NULL;
    sjd->dfltobj = NULL;
    sjd->used = 1;
    return sjd;
}

void ADXSJD_Destroy(ADXSJD sjd) {
    ADXB adxb;

    if (sjd == NULL) {
        return;
    }
    adxb = sjd->adxb;
    if (adxb != NULL) {
        sjd->adxb = NULL;
        ADXB_Destroy(adxb);
    }
    ADXCRS_Lock();
    memset(sjd, 0, sizeof(ADX_SJDEC));
    ADXCRS_Unlock();
}

Sint32 ADXSJD_GetStat(ADXSJD sjd) {
    return sjd->stat;
}

void ADXSJD_SetInSj(ADXSJD sjd, SJ sj) {
    sjd->sji = sj;
    ADXB_SetAhxInSj(sjd->adxb, sj);
}

/* Sets how many samples of each channel one call of ADXSJD_ExecHndl decodes at most. */
void ADXSJD_SetMaxDecSmpl(ADXSJD sjd, Sint32 nsmpl) {
    sjd->maxdecsmpl = nsmpl;
    ADXB_SetAhxDecSmpl(sjd->adxb, nsmpl);
}

/* No more input comes. Only the AHX decoder has to know. */
void ADXSJD_TermSupply(ADXSJD sjd) {
    ADXB_AhxTermSupply(sjd->adxb);
}

void ADXSJD_Start(ADXSJD sjd) {
    adxsjd_clear(sjd);
    sjd->stat = ADXSJD_STAT_PREP;
}

void ADXSJD_Stop(ADXSJD sjd) {
    ADXB_Stop(sjd->adxb);
    sjd->stat = ADXSJD_STAT_STOP;
}

/* Waits for the whole header and decodes it. Zeros in front of it are dropped, an even number of
 * them only. */
void adxsjd_decode_prep(ADXSJD sjd) {
    SJCK ck;
    SJCK ck2;
    ADXB adxb;
    SJ sji;
    Sint32 len;
    Sint32 i;
    Sint32 fmt;

    sji = sjd->sji;
    adxb = sjd->adxb;
    SJ_GetChunk(sji, SJ_LIN_DATA, 0xC800, &ck);
    for (i = 0; i < ck.len; i++) {
        if (ck.data[i] != 0) {
            break;
        }
    }
    if (i % 2 == 1) {
        SJ_UngetChunk(sji, SJ_LIN_DATA, &ck);
        if (ADXB_GetDecErrMode() == 0) {
            ADXERR_CallErrFunc2("E04102501 adxsjd_decode_prep: ", "The data alignment is illegal.");
        }
        sjd->stat = ADXSJD_STAT_ERROR;
        return;
    }
    SJ_SplitChunk(&ck, i, &ck2, &ck);
    SJ_PutChunk(sji, SJ_LIN_FREE, &ck2);
    if (ck.len < 16) {
        SJ_UngetChunk(sji, SJ_LIN_DATA, &ck);
        return;
    }
    len = ADXB_DecodeHeader(adxb, ck.data, ck.len);
    if (len == 0 || len > ck.len) {
        SJ_UngetChunk(sji, SJ_LIN_DATA, &ck);
        return;
    }
    if (len < 0) {
        if (adxb->def_fmttype != 0) {
            ADXB_SetDefPrm(adxb);
            len = 0;
        } else {
            SJ_UngetChunk(sji, SJ_LIN_DATA, &ck);
            if (ADXB_GetDecErrMode() == 0) {
                ADXERR_CallErrFunc2("E03010901 ADXB_DecodeHeader: ",
                                    "Can not decode this file format.");
            }
            sjd->stat = ADXSJD_STAT_ERROR;
            return;
        }
    }
    sjd->hdrlen = len;
    if (ADXB_GetFormat(adxb) == ADXB_TYPE_AU) {
        sjd->empty_end = 1;
    }
    if (ADXB_GetFormat(adxb) == ADXB_TYPE_SPSD) {
        memcpy(sjd->spsdinfo, ck.data, (ck.len < 0x40) ? ck.len : 0x40);
    }
    fmt = ADXB_GetFormat(adxb);
    if (ADXSJD_IS_RAW_FMT(fmt)) {
        SJ_UngetChunk(sji, SJ_LIN_DATA, &ck);
    } else {
        SJ_SplitChunk(&ck, len, &ck, &ck2);
        SJ_PutChunk(sji, SJ_LIN_FREE, &ck);
        SJ_UngetChunk(sji, SJ_LIN_DATA, &ck2);
    }
    if (adxb->pl2 != NULL && pl2setsfreqfunc != NULL) {
        pl2setsfreqfunc(adxb, adxb->sfreq);
    }
    sjd->stat = ADXSJD_STAT_DECODE;
}

/* Gives the decoder the free parts of the outputs. It stops at the trap, if there is one. */
void *adxsjd_get_wr(void *obj, Sint32 *wpos, Sint32 *nroom, Sint32 *lp_nsmpl) {
    ADXSJD sjd = obj;
    SJ sjrbf;
    Sint32 i;
    Sint32 n;

    sjrbf = sjd->sjo[0];
    for (i = 0; i < ADXB_GetNumChan(sjd->adxb); i++) {
        SJ_GetChunk(sjd->sjo[i], SJ_LIN_FREE, 0x4000, &sjd->cko[i]);
    }
    *wpos = (sjd->cko[0].data - (Sint8 *)SJRBF_GetBufPtr(sjrbf)) / 2;
    n = sjd->maxdecsmpl;
    if (sjd->cko[0].len / 2 < n) {
        n = sjd->cko[0].len / 2;
    }
    *nroom = n;
    if (sjd->dtrpsmpl >= 0) {
        *lp_nsmpl = sjd->dtrpsmpl - sjd->dtrpcnt;
    } else {
        *lp_nsmpl = 0x1FFFFFFF;
    }
    return ADXB_GetPcmBuf(sjd->adxb);
}

/* Hands the input to the decoder, if there is room for a block; at the end of the data the state
 * becomes ADXSJD_STAT_END. The input is taken up to the end of the footer then, and with linked
 * files up to the header of the next one. */
void adxsjd_decexec_start(ADXSJD sjd) {
    SJCK ck2;
    Sint16 ftrlen;
    ADXB adxb;
    SJ sji;
    Sint32 blksmpl;
    Sint32 len;
    Sint32 i;
    Sint32 nroom;

    adxb = sjd->adxb;
    sji = sjd->sji;
    if (sjd->dtrpsmpl >= 0 && sjd->dtrpcnt >= sjd->dtrpsmpl && sjd->dtrpfunc != NULL) {
        sjd->dtrpfunc(sjd->dtrpobj);
    }
    if (sjd->empty_end == 1) {
        if (SJ_GetNumData(sji, SJ_LIN_DATA) == 0) {
            sjd->stat = ADXSJD_STAT_END;
            return;
        }
    }
    SJ_GetChunk(sji, SJ_LIN_DATA, SJCK_LEN_MAX, &sjd->cki);
    if (ADXB_GetFormat(adxb) == ADXB_TYPE_ADX && sjd->cki.len >= 4 &&
        (Uint16)(*(Sint16 *)sjd->cki.data) == ADX_FOOTER) {
        sjd->stat = ADXSJD_STAT_END;
        if (ADX_DecodeFooter(sjd->cki.data, sjd->cki.len, &ftrlen) == 0) {
            if (ftrlen > sjd->cki.len) {
                SJ_UngetChunk(sji, SJ_LIN_DATA, &sjd->cki);
                return;
            }
            SJ_SplitChunk(&sjd->cki, ftrlen, &sjd->cki, &ck2);
            SJ_PutChunk(sji, SJ_LIN_FREE, &sjd->cki);
            SJ_UngetChunk(sji, SJ_LIN_DATA, &ck2);
        }
        if (sjd->lnksw != 0) {
            for (;;) {
                SJ_GetChunk(sji, SJ_LIN_DATA, SJCK_LEN_MAX, &sjd->cki);
                if (sjd->cki.len == 0) {
                    return;
                }
                len = sjd->cki.len;
                for (i = 0; i < len; i++) {
                    if (sjd->cki.data[i] != 0) {
                        break;
                    }
                }
                SJ_SplitChunk(&sjd->cki, i, &sjd->cki, &ck2);
                SJ_PutChunk(sji, SJ_LIN_FREE, &sjd->cki);
                SJ_UngetChunk(sji, SJ_LIN_DATA, &ck2);
                if (i < len) {
                    break;
                }
            }
        }
        return;
    }
    if (sjd->decpos >= ADXB_GetTotalNumSmpl(sjd->adxb)) {
        sjd->stat = ADXSJD_STAT_END;
        SJ_UngetChunk(sji, SJ_LIN_DATA, &sjd->cki);
        return;
    }
    blksmpl = ADXB_GetBlkSmpl(sjd->adxb);
    nroom = SJ_GetNumData(sjd->sjo[0], SJ_LIN_FREE);
    if (nroom / 2 < blksmpl) {
        SJ_UngetChunk(sji, SJ_LIN_DATA, &sjd->cki);
        return;
    }
    if (ADXB_GetFormat(adxb) == ADXB_TYPE_AHX) {
        SJ_UngetChunk(sji, SJ_LIN_DATA, &sjd->cki);
    }
    ADXB_EntryData(adxb, sjd->cki.data, sjd->cki.len);
    ADXB_Start(adxb);
}

/* Gives back the input that the decoder has used and passes the samples on. */
void adxsjd_decexec_end(ADXSJD sjd) {
    SJCK ck;
    SJCK ck2;
    Sint32 total_nsmpl;
    ADXB adxb;
    Sint32 dlen;
    SJ sji;
    Sint32 ndecsmpl;
    Sint32 i;

    adxb = sjd->adxb;
    sji = sjd->sji;
    total_nsmpl = ADXB_GetTotalNumSmpl(adxb);
    dlen = ADXB_GetDecDtLen(adxb);
    ndecsmpl = ADXB_GetDecNumSmpl(adxb);
    total_nsmpl -= sjd->decpos;
    if (ndecsmpl < total_nsmpl) {
        total_nsmpl = ndecsmpl;
    }
    SJ_SplitChunk(&sjd->cki, dlen, &ck, &ck2);
    SJ_PutChunk(sji, SJ_LIN_FREE, &ck);
    SJ_UngetChunk(sji, SJ_LIN_DATA, &ck2);
    for (i = 0; i < ADXB_GetNumChan(sjd->adxb); i++) {
        SJ_SplitChunk(&sjd->cko[i], total_nsmpl * 2, &ck, &ck2);
        if (sjd->dfltfunc != NULL) {
            sjd->dfltfunc(sjd->dfltobj, i, ck.data, ck.len);
        }
        SJ_PutChunk(sjd->sjo[i], SJ_LIN_DATA, &ck);
        SJ_UngetChunk(sjd->sjo[i], SJ_LIN_FREE, &ck2);
    }
    sjd->total_decsmpl += total_nsmpl;
    sjd->total_decdtlen += dlen;
    sjd->decpos += total_nsmpl;
    sjd->dtrpcnt += total_nsmpl;
    sjd->dtrpdtlen += dlen;
    ADXB_Reset(adxb);
}

/* The same for a decoder that takes the input and writes the output itself: only counts. */
void adxsjd_decexec_extra(ADXSJD sjd) {
    ADXB adxb;
    Sint32 total_nsmpl;
    Sint32 dlen;
    Sint32 ndecsmpl;

    adxb = sjd->adxb;
    total_nsmpl = ADXB_GetTotalNumSmpl(adxb);
    dlen = ADXB_GetDecDtLen(adxb);
    ndecsmpl = ADXB_GetDecNumSmpl(adxb);
    total_nsmpl -= sjd->decpos;
    if (ndecsmpl < total_nsmpl) {
        total_nsmpl = ndecsmpl;
    }
    sjd->total_decsmpl += total_nsmpl;
    sjd->total_decdtlen += dlen;
    sjd->decpos += total_nsmpl;
}

void adxsjd_decode_exec(ADXSJD sjd) {
    ADXB adxb = sjd->adxb;

    if (ADXB_GetStat(adxb) == ADXB_STAT_STOP) {
        adxsjd_decexec_start(sjd);
    }
    ADXB_ExecHndl(adxb);
    if (ADXB_GetStat(adxb) == ADXB_STAT_DONE) {
        adxsjd_decexec_end(sjd);
    }
    /* the formats of ADXSJD_IS_RAW_FMT in another order */
    if (adxb->fmttype == ADXB_TYPE_AHX || adxb->fmttype == 20 || adxb->fmttype == 11 ||
        adxb->fmttype == 12 || adxb->fmttype == 15) {
        adxsjd_decexec_extra(sjd);
    }
}

void ADXSJD_ExecHndl(ADXSJD sjd) {
    Sint32 stat;

    if (sjd->insert_nsmpl > 0) {
        ADXCRS_Lock();
        adxsjd_insert_proc(sjd);
        ADXCRS_Unlock();
    }
    stat = sjd->stat;
    if (stat == ADXSJD_STAT_DECODE) {
        adxsjd_decode_exec(sjd);
    } else if (stat == ADXSJD_STAT_PREP) {
        adxsjd_decode_prep(sjd);
    }
    if (sjd->discard_nsmpl > 0) {
        ADXCRS_Lock();
        adxsjd_discard_proc(sjd);
        ADXCRS_Unlock();
    }
}

/* Puts out silence, as much of insert_nsmpl as all outputs have room for. (PS2 0x13F888) */
static void adxsjd_insert_proc(ADXSJD sjd) {
    SJCK ck;
    Sint32 i;
    Sint32 nbyte;
    Sint32 nsmpl;
    Sint32 n;

    nbyte = sjd->insert_nsmpl * 2;
    for (i = 0; i < sjd->maxnch; i++) {
        SJ_GetChunk(sjd->sjo[i], SJ_LIN_FREE, SJCK_LEN_MAX, &ck);
        n = ck.len;
        if (nbyte < n) {
            n = nbyte;
        }
        nbyte = n;
        SJ_UngetChunk(sjd->sjo[i], SJ_LIN_FREE, &ck);
    }
    nsmpl = nbyte / 2;
    nbyte = nsmpl * 2;
    if (nbyte > 0) {
        for (i = 0; i < sjd->maxnch; i++) {
            SJ_GetChunk(sjd->sjo[i], SJ_LIN_FREE, nbyte, &ck);
            memset(ck.data, 0, nbyte);
            SJ_PutChunk(sjd->sjo[i], SJ_LIN_DATA, &ck);
        }
        sjd->insert_nsmpl -= nsmpl;
    }
}

/* Takes back samples from the outputs, as many of discard_nsmpl as all of them hold.
 * (PS2 0x13F9D8) */
static void adxsjd_discard_proc(ADXSJD sjd) {
    SJCK ck;
    Sint32 i;
    Sint32 nbyte;
    Sint32 nsmpl;
    Sint32 n;

    nbyte = sjd->discard_nsmpl * 2;
    for (i = 0; i < sjd->maxnch; i++) {
        SJ_GetChunk(sjd->sjo[i], SJ_LIN_DATA, SJCK_LEN_MAX, &ck);
        n = ck.len;
        if (nbyte < n) {
            n = nbyte;
        }
        nbyte = n;
        SJ_UngetChunk(sjd->sjo[i], SJ_LIN_DATA, &ck);
    }
    nsmpl = nbyte / 2;
    nbyte = nsmpl * 2;
    if (nbyte > 0) {
        for (i = 0; i < sjd->maxnch; i++) {
            SJ_GetChunk(sjd->sjo[i], SJ_LIN_DATA, nbyte, &ck);
            SJ_PutChunk(sjd->sjo[i], SJ_LIN_FREE, &ck);
        }
        sjd->discard_nsmpl -= nsmpl;
    }
}

void ADXSJD_ExecServer(void) {
    Sint32 i;

    for (i = 0; i < ADXSJD_MAX_OBJ; i++) {
        if (adxsjd_obj[i].used == 1) {
            ADXSJD_ExecHndl(&adxsjd_obj[i]);
        }
    }
}

/* Number of bytes of input that have been decoded. */
Sint32 ADXSJD_GetDecDtLen(ADXSJD sjd) {
    return sjd->total_decdtlen;
}

Sint32 ADXSJD_GetDecNumSmpl(ADXSJD sjd) {
    return sjd->total_decsmpl;
}

/* Sets a function that gets the size of the input and the output of each step. (PS2 0x13FB88) */
void ADXSJD_SetCbDec(ADXSJD sjd, ADXB_DECODE_FUNC func, void *obj) {
    ADXB_SetCbDec(sjd->adxb, func, obj);
}

void ADXSJD_SetDecPos(ADXSJD sjd, Sint32 decpos) {
    sjd->decpos = decpos;
}

/* On: the data consists of several files, and decoding goes on behind the end of each. */
void ADXSJD_SetLnkSw(ADXSJD sjd, Sint32 sw) {
    sjd->lnksw = sw;
}

/* Sets the string that the keys of an encrypted file are made from. (PS2 0x13FBC0) */
void ADXSJD_SetExtString(ADXSJD sjd, const Char8 *str) {
    ADXB_SetExtString(sjd->adxb, str);
}

/* Sets a function that is called before the next step when the number of samples set with
 * ADXSJD_SetTrapNumSmpl is reached. */
void ADXSJD_EntryTrapFunc(ADXSJD sjd, void (*f)(void *obj), void *obj) {
    sjd->dtrpfunc = f;
    sjd->dtrpobj = obj;
}

/* -1: no trap. */
void ADXSJD_SetTrapNumSmpl(ADXSJD sjd, Sint32 nsmpl) {
    sjd->dtrpsmpl = nsmpl;
}

void ADXSJD_SetTrapCnt(ADXSJD sjd, Sint32 nsmpl) {
    sjd->dtrpcnt = nsmpl;
}

void ADXSJD_SetTrapDtLen(ADXSJD sjd, Sint32 nbyte) {
    sjd->dtrpdtlen = nbyte;
}

Sint32 ADXSJD_GetFormat(ADXSJD sjd) {
    return ADXB_GetFormat(sjd->adxb);
}

Sint32 ADXSJD_GetSfreq(ADXSJD sjd) {
    return ADXB_GetSfreq(sjd->adxb);
}

Sint32 ADXSJD_GetNumChan(ADXSJD sjd) {
    return ADXB_GetNumChan(sjd->adxb);
}

Sint32 ADXSJD_GetOutBps(ADXSJD sjd) {
    return ADXB_GetOutBps(sjd->adxb);
}

Sint32 ADXSJD_GetBlkSmpl(ADXSJD sjd) {
    return ADXB_GetBlkSmpl(sjd->adxb);
}

Sint32 ADXSJD_GetTotalNumSmpl(ADXSJD sjd) {
    return ADXB_GetTotalNumSmpl(sjd->adxb);
}

Sint32 ADXSJD_GetNumLoop(ADXSJD sjd) {
    return ADXB_GetNumLoop(sjd->adxb);
}

Sint32 ADXSJD_GetLpStartPos(ADXSJD sjd) {
    return ADXB_GetLpStartPos(sjd->adxb);
}

Sint32 ADXSJD_GetLpStartOfst(ADXSJD sjd) {
    if (sjd == NULL) {
        return 0;
    }
    return ADXB_GetLpStartOfst(sjd->adxb);
}

Sint32 ADXSJD_GetLpEndPos(ADXSJD sjd) {
    return ADXB_GetLpEndPos(sjd->adxb);
}

Sint32 ADXSJD_GetLpEndOfst(ADXSJD sjd) {
    return ADXB_GetLpEndOfst(sjd->adxb);
}

/* The volume from the header; 0 without one or before the header is decoded. */
Sint16 ADXSJD_GetDefOutVol(ADXSJD sjd) {
    if (ADXB_GetAinfLen(sjd->adxb) > 0 &&
        (sjd->stat == ADXSJD_STAT_DECODE || sjd->stat == ADXSJD_STAT_END)) {
        return ADXB_GetDefOutVol(sjd->adxb);
    }
    return 0;
}

/* The panning of a channel from the header; -128 without one or before the header is decoded. */
Sint16 ADXSJD_GetDefPan(ADXSJD sjd, Sint32 chno) {
    if (ADXB_GetAinfLen(sjd->adxb) > 0 &&
        (sjd->stat == ADXSJD_STAT_DECODE || sjd->stat == ADXSJD_STAT_END)) {
        return ADXB_GetDefPan(sjd->adxb, chno);
    }
    return -128;
}

/* (PS2 0x13FF98) */
Sint32 ADXSJD_GetHdrLen(ADXSJD sjd) {
    return sjd->hdrlen;
}

/* (PS2 0x13FFA0) */
Sint32 ADXSJD_GetFmtBps(ADXSJD sjd) {
    return ADXB_GetFmtBps(sjd->adxb);
}

/* The first 64 bytes of an SPSD file. */
void *ADXSJD_GetSpsdInfo(ADXSJD sjd) {
    return sjd->spsdinfo;
}

/* Saves the decoder's last samples and key; ADXSJD_RestoreSnapshot continues from there. */
void ADXSJD_TakeSnapshot(ADXSJD sjd) {
    ADXB_TakeSnapshot(sjd->adxb);
}

void ADXSJD_RestoreSnapshot(ADXSJD sjd) {
    ADXB_RestoreSnapshot(sjd->adxb);
}
