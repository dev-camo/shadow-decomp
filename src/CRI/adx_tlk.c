/* CRI ADXT (adx_tlk.c): the handles for the playback of ADX sound. Most public functions call a
 * function of their own between ADXCRS_Enter and ADXCRS_Leave; that one checks the arguments and
 * does the work.
 *
 * The messages name most functions of that kind. The names of adxt_ExecServer, adxt_GetTimeSfreq2,
 * adxt_InsertSilence and adxt_StopWithoutLsc are known from Xenoblade Chronicles. Inferred, after
 * those of their callers, are the names of adxt_DestroyAll, adxt_DiscardSmpl, adxt_GetTimeReal,
 * adxt_IsIbufSafety, adxt_SetAutoRcvr, adxt_SetCbDec, adxt_SetDefSvrFreq, adxt_SetLnkSw,
 * adxt_SetTimeMode, adxt_SetTimeOfst and adxt_TermSupply. */
#include <string.h>

#include "CRI/adx.h"
#include "CRI/adx_amp.h"
#include "CRI/adx_dcd.h"
#include "CRI/adx_f.h"
#include "CRI/adx_rna.h"
#include "CRI/adx_stm.h"
#include "CRI/adx_t.h"
#include "CRI/lsc.h"
#include "CRI/sj.h"

/* sets the time at the last start or pause to ncount / tscale seconds */
#define ADXT_SET_TIME_POS(adxt, ncount, tscale)                                                    \
    (adxt)->tvofst = (Uint32)((Float32)adxt_time_unit * ((Float32)(ncount) / (Float32)(tscale)))

/* sectors that are loaded before playback starts */
Sint32 adxstm_seteos_sct = ADXT_PREP_RDSCT;

/* 0: the time comes from the number of samples played; 1, 2: from the screen's refreshes, in units
 * of 1 / adxt_time_unit seconds */
Sint32 adxt_time_mode = 0;

/* the part of ADXT_ExecServer that is running */
Sint32 adxt_tsvr_enter_cnt = 0;

Sint32 adxt_def_svrfreq = 0;
Sint32 adxt_last_svrfreq = 0;

/* the libraries for AHX and Dolby Pro Logic II put their functions here; this game does not have
 * them */
void (*ahxdetachfunc)(ADXT adxt) = NULL;
void (*pl2detachfunc)(ADXT adxt) = NULL;

/* how often adxt_GetTime has set the time of the refreshes to that of the samples; it counts only
 * while adxt_time_adjust_sw is 1 */
Sint32 adxt_time_adjust_cnt = 0;
Uint32 adxt_time_adjust_sw = 1;

/* The rest is unused in this game, except adxt_time_unit and adxt_diff_av, which holds the
 * difference between the two times in milliseconds. */
Sint32 adxt_svrcnt = 0;
Sint32 adxt_svrcnt_sjd = 0;
Sint32 adxt_svrcnt_rna = 0;
Sint32 adxt_svrcnt_adxf = 0;
Sint32 adxt_svrcnt_adxstm = 0;
Sint32 adxt_svrcnt_hndl = 0;
Float32 adxt_mviop_f;
Sint32 adxt_mviop_d;
Sint32 adxt_mvtmp_d;
Sint32 adxt_time_unit;
Float32 adxt_diff_av;
static Sint32 adxt_fileid_buf[4];

ADXT adxt_Create(Sint32 maxnch, void *work, Sint32 worksize);
void adxt_detach_ahx(ADXT adxt);
void adxt_detach_pl2(ADXT adxt);
void adxt_Destroy(ADXT adxt);
static void adxt_DestroyAll(void);
static void adxt_StartSj(ADXT adxt, SJ sj);
static void adxt_StopWithoutLsc(ADXT adxt);
static void adxt_Stop(ADXT adxt);
static Sint32 adxt_GetStat(ADXT adxt);
static void adxt_SetTimeMode(Sint32 mode);
static void adxt_GetTimeSfreq2(ADXT adxt, Sint32 *ncount, Sint32 *tscale);
void adxt_time_adjust_trap(void);
void adxt_GetTime(ADXT adxt, Sint32 *ncount, Sint32 *tscale);
static Sint32 adxt_GetTimeReal(ADXT adxt);
static Sint32 adxt_GetNumSmpl(ADXT adxt);
static Sint32 adxt_GetSfreq(ADXT adxt);
static Sint32 adxt_GetNumChan(ADXT adxt);
static Sint32 adxt_GetHdrLen(ADXT adxt);
static Sint32 adxt_GetFmtBps(ADXT adxt);
static void adxt_SetOutPan(ADXT adxt, Sint32 ch, Sint32 pan);
static Sint32 adxt_GetOutPan(ADXT adxt, Sint32 ch);
static void adxt_SetOutBalance(ADXT adxt, Sint32 bal);
static Sint32 adxt_GetOutBalance(ADXT adxt);
static void adxt_SetOutVol(ADXT adxt, Sint32 vol);
static Sint32 adxt_GetOutVol(ADXT adxt);
static void adxt_SetApplyDefFlag(ADXT adxt, Sint32 flag);
static void adxt_SetDefSvrFreq(Sint32 freq);
static void adxt_SetSvrFreq(ADXT adxt, Sint32 freq);
static void adxt_SetReloadTime(ADXT adxt, Float32 time, Sint32 nch, Sint32 sfreq);
static void adxt_ResetReloadTime(ADXT adxt);
static void adxt_SetReloadSct(ADXT adxt, Sint32 minsct);
static Sint32 adxt_GetNumSctIbuf(ADXT adxt);
static Sint32 adxt_GetNumSmplObuf(ADXT adxt, Sint32 chno);
static Float32 adxt_GetIbufRemainTime(ADXT adxt);
static Sint32 adxt_IsIbufSafety(ADXT adxt);
static void adxt_SetAutoRcvr(ADXT adxt, Sint32 rmode);
static Sint32 adxt_IsCompleted(ADXT adxt);
static void adxt_ExecServer(void);
static Sint32 adxt_GetErrCode(ADXT adxt);
static void adxt_ClearErrCode(ADXT adxt);
static Sint32 adxt_GetLpCnt(ADXT adxt);
static void adxt_SetLpFlg(ADXT adxt, Sint32 flg);
static SJ adxt_GetInputSj(ADXT adxt);
static void adxt_SetWaitPlayStart(ADXT adxt, Sint32 flg);
static Sint32 adxt_IsReadyPlayStart(ADXT adxt);
static void adxt_Pause(ADXT adxt, Sint32 sw);
static Sint32 adxt_GetStatPause(ADXT adxt);
static void adxt_TermSupply(ADXT adxt);
static Sint32 adxt_DiscardSmpl(ADXT adxt, Sint32 nsmpl);
static void adxt_SetTimeOfst(ADXT adxt, Sint32 ofst);
static void adxt_SetLnkSw(ADXT adxt, Sint32 sw);
static Sint32 adxt_GetDecNumSmpl(ADXT adxt);
static Sint32 adxt_GetDecDtLen(ADXT adxt);
static void adxt_SetCbDec(ADXT adxt, ADXB_DECODE_FUNC func, void *obj);
static Sint32 adxt_InsertSilence(ADXT adxt, Sint32 nch, Sint32 nsmpl);
static void adxt_SetKeyString(ADXT adxt, const Char8 *str);

/* Sets how many sectors are loaded before playback starts. The name is inferred. (PS2 0x144680) */
void ADXT_SetEosSct(Sint32 sct) {
    adxstm_seteos_sct = sct;
}

ADXT ADXT_Create(Sint32 maxnch, void *work, Sint32 worksize) {
    ADXT ret;

    ADXCRS_Enter();
    ret = adxt_Create(maxnch, work, worksize);
    ADXCRS_Leave();
    return ret;
}

/* Null with bad arguments, when all handles are in use or when the work area is too small. It holds
 * the output buffers of the channels, room for the sound output, which does not use it, and the
 * buffer for the file. */
ADXT adxt_Create(Sint32 maxnch, void *work, Sint32 worksize) {
    ADXT adxt;
    Sint32 i;
    Sint8 *wk64 = (Sint8 *)(((Uint32)work + ADXT_MIN_BUFDATA - 1) & ~(ADXT_MIN_BUFDATA - 1));
    Sint32 wk64size = worksize - ((Sint32)wk64 - (Sint32)work);
    Sint32 obufbytes;

    if (maxnch < 0 || work == NULL || worksize < 0) {
        ADXERR_CallErrFunc1("E02080804 adxt_Create: parameter error");
        return NULL;
    }
    for (i = 0; i < ADXT_MAX_OBJ; i++) {
        if (adxt_obj[i].used == 0) {
            break;
        }
    }
    if (i == ADXT_MAX_OBJ) {
        ADXERR_CallErrFunc1("E03100801 adxt_Create: Too many handles.\n");
        return NULL;
    }
    adxt = &adxt_obj[i];
    memset(adxt, 0, sizeof(ADX_TALK));
    adxt->maxnch = maxnch;
    obufbytes = ADXT_CALC_OBUFSIZE(maxnch);
    adxt->ibuf = wk64 + obufbytes;
    adxt->ibuflen =
        (wk64size - obufbytes - ADXT_IBUF_XLEN - ADXF_FNAME_MAX) / ADXT_SCT_SIZE * ADXT_SCT_SIZE;
    adxt->ibufxlen = ADXT_IBUF_XLEN;
    adxt->fnamebuf = (Char8 *)&adxt->ibuf[adxt->ibuflen + adxt->ibufxlen];
    adxt->obuf = (Sint16 *)wk64;
    adxt->obufsize = ADXT_OBUF_SIZE;
    adxt->obufdist = ADXT_OBUF_DIST;
    adxt->sji = NULL;
    adxt->sjf = SJRBF_Create(adxt->ibuf, adxt->ibuflen, adxt->ibufxlen);
    if (adxt->sjf == NULL) {
        adxt_Destroy(adxt);
        return NULL;
    }
    if ((adxt->stm = ADXSTM_Create(adxt->sjf, 0)) == NULL) {
        adxt_Destroy(adxt);
        return NULL;
    }
    for (i = 0; i < maxnch; i++) {
        adxt->sjo[i] = SJRBF_Create((Sint8 *)&adxt->obuf[adxt->obufdist * i], adxt->obufsize * 2,
                                    (adxt->obufdist - adxt->obufsize) * 2);
        if (adxt->sjo[i] == NULL) {
            adxt_Destroy(adxt);
            return NULL;
        }
    }
    if ((adxt->sjd = ADXSJD_Create(adxt->sjf, maxnch, adxt->sjo)) == NULL) {
        adxt_Destroy(adxt);
        return NULL;
    }
    if ((adxt->rna = ADXRNA_Create(adxt->sjo, maxnch,
                                   wk64 + ADXT_OBUF_DIST * sizeof(Sint16) * maxnch)) == NULL) {
        adxt_Destroy(adxt);
        return NULL;
    }
    if ((adxt->lsc = LSC_Create(adxt->sjf)) == NULL) {
        adxt_Destroy(adxt);
        return NULL;
    }
    LSC_SetStmHndl(adxt->lsc, adxt->stm);
    ADXCRS_Lock();
    adxt->svrfreq = adxt_def_svrfreq;
    adxt->maxsct = adxt->ibuflen / ADXT_SCT_SIZE;
    adxt->minsct = (Sint16)(0.85f * (Float32)adxt->maxsct);
    adxt->outvol = ADXT_DEF_OUTVOL;
    for (i = 0; i < maxnch; i++) {
        adxt->outpan[i] = ADXT_PAN_AUTO;
    }
    adxt->outbal = 0;
    adxt->lpflg = 1;
    adxt->trp = 0;
    adxt->wpos = 0;
    adxt->mofst = 0;
    adxt->ercode = ADXT_ERR_OK;
    adxt->edecpos = 0;
    adxt->edeccnt = 0;
    adxt->eshrtcnt = 0;
    adxt->autorcvr = ADXT_RMODE_STOP;
    adxt->pause_flag = 0;
    adxt->time_ofst = 0;
    adxt_SetLnkSw(adxt, 0);
    adxt_SetApplyDefFlag(adxt, 1);
    adxt->used = 1;
    ADXCRS_Unlock();
    return adxt;
}

/* The PlayStation 2 release has a third function of this kind, for Dolby Digital (0x144C60). */
void adxt_detach_ahx(ADXT adxt) {
    if (ahxdetachfunc != NULL) {
        ahxdetachfunc(adxt);
    }
}

void adxt_detach_pl2(ADXT adxt) {
    if (pl2detachfunc != NULL) {
        pl2detachfunc(adxt);
    }
}

void ADXT_Destroy(ADXT adxt) {
    ADXCRS_Enter();
    adxt_Destroy(adxt);
    ADXCRS_Leave();
}

void adxt_Destroy(ADXT adxt) {
    Sint32 i;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080805 adxt_Destroy: parameter error");
        return;
    }
    adxt_detach_ahx(adxt);
    adxt_detach_pl2(adxt);
    if (adxt->used == 1) {
        adxt_Stop(adxt);
    }
    if (adxt->rna != NULL) {
        ADXRNA rna = adxt->rna;
        adxt->rna = NULL;
        ADXRNA_Destroy(rna);
    }
    if (adxt->sjd != NULL) {
        ADXSJD sjd = adxt->sjd;
        adxt->sjd = NULL;
        ADXSJD_Destroy(sjd);
    }
    if (adxt->stm != NULL) {
        ADXSTM stm = adxt->stm;
        adxt->stm = NULL;
        ADXSTM_EntryEosFunc(stm, NULL, NULL);
        ADXSTM_Destroy(stm);
    }
    if (adxt->lsc != NULL) {
        LSC lsc = adxt->lsc;
        adxt->lsc = NULL;
        LSC_Destroy(lsc);
    }
    ADXCRS_Lock();
    if (adxt->sjf != NULL) {
        SJ sj = adxt->sjf;
        adxt->sjf = NULL;
        SJ_Destroy(sj);
    }
    for (i = 0; i < adxt->maxnch; i++) {
        if (adxt->sjo[i] != NULL) {
            SJ sj = adxt->sjo[i];
            adxt->sjo[i] = NULL;
            SJ_Destroy(sj);
        }
        if (adxt->ampsji[i] != NULL) {
            SJ sj = adxt->ampsji[i];
            adxt->ampsji[i] = NULL;
            SJ_Destroy(sj);
        }
        if (adxt->ampsjo[i] != NULL) {
            SJ sj = adxt->ampsjo[i];
            adxt->ampsjo[i] = NULL;
            SJ_Destroy(sj);
        }
    }
    if (adxt->amp != NULL) {
        ADXAMP amp = adxt->amp;
        adxt->amp = NULL;
        ADXAMP_Destroy(amp);
    }
    memset(adxt, 0, sizeof(ADX_TALK));
    adxt->used = 0;
    ADXCRS_Unlock();
}

void ADXT_DestroyAll(void) {
    ADXCRS_Enter();
    adxt_DestroyAll();
    ADXCRS_Leave();
}

static void adxt_DestroyAll(void) {
    Sint32 i;

    for (i = 0; i < ADXT_MAX_OBJ; i++) {
        if (adxt_obj[i].used == 1) {
            adxt_Destroy(&adxt_obj[i]);
        }
    }
}

/* Starts the decoder with the data of the stream joint sj. */
void adxt_start_sj(ADXT adxt, SJ sj) {
    Sint32 i;

    for (i = 0; i < adxt->maxnch; i++) {
        SJ_Reset(adxt->sjo[i]);
    }
    ADXSJD_SetInSj(adxt->sjd, sj);
    adxt->sji = sj;
    ADXSJD_Start(adxt->sjd);
    adxt->stat = ADXT_STAT_DECINFO;
    adxt->lpcnt = 0;
    adxt->pstready_flag = 0;
    adxt->lesct = ADXSTM_EOS_INF;
    adxt->trpnsmpl = -1;
    adxt->tvofst = 0;
    adxt->decofst = 0;
    adxt->svcnt = adxt_vsync_cnt;
    adxt->lpoffpos = 0;
    if (adxt->amp != NULL) {
        ADXAMP_Start(adxt->amp);
    }
}

/* Starts to load a file, or nsct sectors of it from ofst on, and to decode it. */
void adxt_start_stm(ADXT adxt, void *fname, void *dir, Sint32 ofst, Sint32 nsct) {
    ADXSTM_SetBufSize(adxt->stm, adxt->minsct * ADXT_SCT_SIZE, adxt->maxsct * ADXT_SCT_SIZE);
    ADXSTM_SetEos(adxt->stm, adxstm_seteos_sct);
    ADXSTM_EntryEosFunc(adxt->stm, NULL, NULL);
    ADXSTM_Seek(adxt->stm, 0);
    ADXSTM_StopNw(adxt->stm);
    ADXSTM_ReleaseFileNw(adxt->stm);
    ADXSTM_BindFileNw(adxt->stm, fname, dir, ofst, nsct);
    ADXSTM_Start(adxt->stm);
    adxt_start_sj(adxt, adxt->sjf);
}

void ADXT_StartSj(ADXT adxt, SJ sj) {
    ADXCRS_Enter();
    adxt_StartSj(adxt, sj);
    ADXCRS_Leave();
}

static void adxt_StartSj(ADXT adxt, SJ sj) {
    if (adxt == NULL || sj == NULL) {
        ADXERR_CallErrFunc1("E02080812 adxt_StartSj: parameter error");
        return;
    }
    adxt_Stop(adxt);
    ADXCRS_Lock();
    adxt_start_sj(adxt, sj);
    adxt->pmode = ADXT_PMODE_SJ;
    adxt_SetLnkSw(adxt, 1);
    ADXCRS_Unlock();
}

void ADXT_StopWithoutLsc(ADXT adxt) {
    ADXCRS_Enter();
    adxt_StopWithoutLsc(adxt);
    ADXCRS_Leave();
}

/* Leaves the list of files alone, which ADXT_Stop stops as well. The stream joint of a playback
 * from memory belongs to the handle, so it goes. */
static void adxt_StopWithoutLsc(ADXT adxt) {
    SJ sj;

    ADXCRS_Lock();
    ADXRNA_SetTransSw(adxt->rna, 0);
    ADXRNA_SetPlaySw(adxt->rna, 0);
    ADXSJD_Stop(adxt->sjd);
    if (adxt->pmode == ADXT_PMODE_MEM && adxt->sji != NULL) {
        sj = adxt->sji;
        adxt->sji = NULL;
        SJ_Destroy(sj);
    }
    if (adxt->amp != NULL) {
        ADXAMP_Stop(adxt->amp);
    }
    adxt->sji = NULL;
    adxt->stat = ADXT_STAT_STOP;
    adxt->stmstart = 0;
    ADXCRS_Unlock();
}

void ADXT_Stop(ADXT adxt) {
    ADXCRS_Enter();
    adxt_Stop(adxt);
    ADXCRS_Leave();
}

static void adxt_Stop(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080813 adxt_Stop: parameter error");
        return;
    }
    if (adxt->stm != NULL) {
        ADXSTM_ReleaseFileNw(adxt->stm);
    }
    ADXCRS_Lock();
    if (adxt->pmode == ADXT_PMODE_SLFILE) {
        LSC_Stop(adxt->lsc);
        if (adxt->sji != NULL) {
            SJ_Reset(adxt->sji);
        }
    }
    adxt_StopWithoutLsc(adxt);
    ADXCRS_Unlock();
}

Sint32 ADXT_GetStat(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetStat(adxt);
    ADXCRS_Leave();
    return ret;
}

/* ADXT_STAT_* */
static Sint32 adxt_GetStat(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080814 adxt_GetStat: parameter error");
        return -1;
    }
    return adxt->stat;
}

void ADXT_SetTimeMode(Sint32 mode) {
    ADXCRS_Enter();
    adxt_SetTimeMode(mode);
    ADXCRS_Leave();
}

/* See adxt_time_mode. The screen is refreshed 59.94 times a second in mode 1 and 50 times in
 * mode 2; each refresh counts 100 units. (PS2 0x145468) */
static void adxt_SetTimeMode(Sint32 mode) {
    if (mode == 1) {
        adxt_time_unit = 5994;
    } else if (mode == 2) {
        adxt_time_unit = 5000;
    }
    adxt_time_mode = mode;
}

/* The time by the number of samples: decoded ones without those that still wait for the output, and
 * those of the files in front of this one. */
static void adxt_GetTimeSfreq2(ADXT adxt, Sint32 *ncount, Sint32 *tscale) {
    Sint32 nsmpl;

    if (adxt->stat == ADXT_STAT_PLAYING || adxt->stat == ADXT_STAT_DECEND) {
        *tscale = ADXSJD_GetSfreq(adxt->sjd);
        nsmpl = ADXSJD_GetDecNumSmpl(adxt->sjd);
        *ncount =
            adxt->decofst + (nsmpl - (ADXRNA_GetNumData(adxt->rna) + adxt_GetNumSmplObuf(adxt, 0)));
    } else if (adxt->stat == ADXT_STAT_PLAYEND) {
        *ncount = ADXSJD_GetTotalNumSmpl(adxt->sjd);
        *tscale = ADXSJD_GetSfreq(adxt->sjd);
        *ncount = *ncount * (16 / ADXSJD_GetOutBps(adxt->sjd));
        *ncount = *ncount + adxt->decofst;
    } else {
        *ncount = 0;
        *tscale = 1;
    }
    *ncount = *ncount + adxt->time_ofst;
    if (*ncount < 0) {
        *ncount = 0;
    }
}

void adxt_time_adjust_trap(void) {
    adxt_time_adjust_cnt++;
}

void ADXT_GetTime(ADXT adxt, Sint32 *ncount, Sint32 *tscale) {
    ADXCRS_Enter();
    adxt_GetTime(adxt, ncount, tscale);
    ADXCRS_Leave();
}

/* The time is *ncount / *tscale seconds. If it comes from the refreshes of the screen and is more
 * than 60 milliseconds away from that of the samples, it is set to the latter for the next call. */
void adxt_GetTime(ADXT adxt, Sint32 *ncount, Sint32 *tscale) {
    Sint32 ncount0;
    Sint32 tscale0;
    Sint32 tmode;
    Float32 diff;

    if (adxt == NULL || ncount == NULL || tscale == NULL) {
        ADXERR_CallErrFunc1("E02080815 adxt_GetTime: parameter error");
        return;
    }
    if (adxt_time_mode == 0) {
        adxt_GetTimeSfreq2(adxt, ncount, tscale);
        return;
    }
    adxt_diff_av = 0.0f;
    if (adxt->stat == ADXT_STAT_PLAYING || adxt->stat == ADXT_STAT_DECEND) {
        if (adxt->pause_flag == 0) {
            *ncount = adxt->tvofst + (adxt_vsync_cnt - adxt->svcnt) * 100;
        } else {
            *ncount = adxt->tvofst;
        }
        adxt_GetTimeSfreq2(adxt, &ncount0, &tscale0);
        diff = 1000.0f *
               ((Float32)ncount0 / (Float32)tscale0 - (Float32)*ncount / (Float32)adxt_time_unit);
        adxt_diff_av = diff;
        if (diff > 60.0f || diff < -60.0f) {
            if (adxt_time_adjust_sw == 1) {
                tmode = adxt_time_mode;
                adxt_time_mode = 0;
                adxt_GetTime(adxt, &ncount0, &tscale0);
                adxt_time_mode = tmode;
                adxt_time_adjust_trap();
            }
            ADXT_SET_TIME_POS(adxt, ncount0, tscale0);
            adxt->svcnt = adxt_vsync_cnt;
        }
    } else if (adxt->stat == ADXT_STAT_PLAYEND) {
        ncount0 = ADXSJD_GetTotalNumSmpl(adxt->sjd);
        tscale0 = ADXSJD_GetSfreq(adxt->sjd);
        ncount0 = ncount0 * (16 / ADXSJD_GetOutBps(adxt->sjd));
        *ncount = (Sint32)((Float32)adxt_time_unit * ((Float32)ncount0 / (Float32)tscale0));
        *ncount += adxt->tvofst + 1;
    } else {
        *ncount = 0;
    }
    *ncount = *ncount + adxt->time_ofst;
    *tscale = adxt_time_unit;
}

Sint32 ADXT_GetTimeReal(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetTimeReal(adxt);
    ADXCRS_Leave();
    return ret;
}

/* In hundredths of a second. */
static Sint32 adxt_GetTimeReal(ADXT adxt) {
    Sint32 time;
    Sint32 tunit;

    /* (sic) Without a handle adxt_GetTime only reports the error, and the original divides two
     * unset values. */
#ifndef SHADOW_MATCHING
    time = 0;
    tunit = 1;
#endif
    adxt_GetTime(adxt, &time, &tunit);
    return (Sint32)(100.0f * ((Float32)time / (Float32)tunit));
}

Sint32 ADXT_GetNumSmpl(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetNumSmpl(adxt);
    ADXCRS_Leave();
    return ret;
}

/* Number of samples of each channel; 0 before the header is read. */
static Sint32 adxt_GetNumSmpl(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080817 adxt_GetNumSmpl: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetTotalNumSmpl(adxt->sjd);
    }
    return 0;
}

Sint32 ADXT_GetSfreq(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetSfreq(adxt);
    ADXCRS_Leave();
    return ret;
}

/* 0 before the header is read. */
static Sint32 adxt_GetSfreq(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080819 adxt_GetSfreq: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetSfreq(adxt->sjd);
    }
    return 0;
}

Sint32 ADXT_GetNumChan(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetNumChan(adxt);
    ADXCRS_Leave();
    return ret;
}

/* 0 before the header is read. */
static Sint32 adxt_GetNumChan(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080820 adxt_GetNumChan: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetNumChan(adxt->sjd);
    }
    return 0;
}

Sint32 ADXT_GetHdrLen(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetHdrLen(adxt);
    ADXCRS_Leave();
    return ret;
}

/* 0 before the header is read. (PS2 0x145CF0) */
static Sint32 adxt_GetHdrLen(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080822 adxt_GetHdrLen: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetHdrLen(adxt->sjd);
    }
    return 0;
}

Sint32 ADXT_GetFmtBps(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetFmtBps(adxt);
    ADXCRS_Leave();
    return ret;
}

/* Bits per sample of the data; 0 before the header is read. (PS2 0x145D78) */
static Sint32 adxt_GetFmtBps(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080821 adxt_GetFmtBps: parameter error");
        return -1;
    }
    if (adxt->stat >= ADXT_STAT_PREP) {
        return ADXSJD_GetFmtBps(adxt->sjd);
    }
    return 0;
}

void ADXT_SetOutPan(ADXT adxt, Sint32 ch, Sint32 pan) {
    ADXCRS_Enter();
    adxt_SetOutPan(adxt, ch, pan);
    ADXCRS_Leave();
}

/* ADXT_PAN_*. The panning in the header is added, and with mono output everything is in the
 * middle.
 * (sic) The panning is stored before the number of the channel is checked. */
static void adxt_SetOutPan(ADXT adxt, Sint32 ch, Sint32 pan) {
    Sint32 defpan;
    Sint32 p;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080825 adxt_SetOutPan: parameter error");
        return;
    }
    if (adxt->apply_def_flag == 1) {
        defpan = ADXSJD_GetDefPan(adxt->sjd, ch);
        if (defpan == ADXT_PAN_AUTO) {
            defpan = 0;
        }
    } else {
        defpan = 0;
    }
    if (adxt_output_mono_flag == 0) {
        if (pan == ADXT_PAN_AUTO) {
            if (ADXSJD_GetNumChan(adxt->sjd) == 2) {
                p = (ch == 0) ? ADXT_PAN_LEFT : ADXT_PAN_RIGHT;
            } else {
                p = 0;
            }
            p += defpan;
        } else {
            p = pan + defpan;
        }
    } else {
        p = 0;
    }
    adxt->outpan[ch] = pan;
    if (ch < adxt->maxnch) {
        ADXRNA_SetOutPan(adxt->rna, ch, p);
    } else {
        ADXERR_CallErrFunc1("E8101208 adxt_SetOutPan: parameter error");
    }
}

Sint32 ADXT_GetOutPan(ADXT adxt, Sint32 ch) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetOutPan(adxt, ch);
    ADXCRS_Leave();
    return ret;
}

static Sint32 adxt_GetOutPan(ADXT adxt, Sint32 ch) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080826 adxt_GetOutPan: parameter error");
        return 0;
    }
    return adxt->outpan[ch];
}

/* -15 to 15; with mono output the balance is in the middle. */
static void adxt_SetOutBalance(ADXT adxt, Sint32 bal) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080870 adxt_SetOutBalance: parameter error");
        return;
    }
    if (bal < -15) {
        adxt->outbal = -15;
    } else if (bal > 15) {
        adxt->outbal = 15;
    } else {
        adxt->outbal = bal;
    }
    if (adxt_output_mono_flag == 0) {
        ADXRNA_SetOutBalance(adxt->rna, adxt->outbal);
    } else {
        ADXRNA_SetOutBalance(adxt->rna, -128);
    }
}

static Sint32 adxt_GetOutBalance(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080871 adxt_GetOutBalance: parameter error");
        return 0;
    }
    return adxt->outbal;
}

void ADXT_SetOutVol(ADXT adxt, Sint32 vol) {
    ADXCRS_Enter();
    adxt_SetOutVol(adxt, vol);
    ADXCRS_Leave();
}

/* In tenths of a decibel, 0 to -999. The volume in the header is added. */
static void adxt_SetOutVol(ADXT adxt, Sint32 vol) {
    Sint32 defvol;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080823 adxt_SetOutVol: parameter error");
        return;
    }
    adxt->outvol = vol;
    if (adxt->apply_def_flag == 1) {
        defvol = ADXSJD_GetDefOutVol(adxt->sjd);
    } else {
        defvol = 0;
    }
    ADXRNA_SetOutVol(adxt->rna, adxt->outvol + defvol);
}

Sint32 ADXT_GetOutVol(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetOutVol(adxt);
    ADXCRS_Leave();
    return ret;
}

static Sint32 adxt_GetOutVol(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080824 adxt_GetOutVol: parameter error");
        return 0;
    }
    return adxt->outvol;
}

/* With 1, ADXT_SetOutVol and ADXT_SetOutPan add the volume and the panning in the header. The name
 * is inferred, after the member. (PS2 0x146408, with a public function at 0x146390) */
static void adxt_SetApplyDefFlag(ADXT adxt, Sint32 flag) {
    adxt->apply_def_flag = flag;
}

void ADXT_SetDefSvrFreq(Sint32 freq) {
    ADXCRS_Enter();
    adxt_SetDefSvrFreq(freq);
    ADXCRS_Leave();
}

/* The number of calls of the server per second for new handles. */
static void adxt_SetDefSvrFreq(Sint32 freq) {
    adxt_def_svrfreq = freq;
    adxt_last_svrfreq = freq;
}

void ADXT_SetSvrFreq(ADXT adxt, Sint32 freq) {
    ADXCRS_Enter();
    adxt_SetSvrFreq(adxt, freq);
    ADXCRS_Leave();
}

/* The number of calls of the server per second decides how much one call decodes. It must not be 0
 * (adxt_stat_decinfo). */
static void adxt_SetSvrFreq(ADXT adxt, Sint32 freq) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080840 adxt_SetSvrFreq: parameter error");
        return;
    }
    adxt->svrfreq = freq;
    adxt_last_svrfreq = freq;
}

void ADXT_SetReloadTime(ADXT adxt, Float32 time, Sint32 nch, Sint32 sfreq) {
    ADXCRS_Enter();
    adxt_SetReloadTime(adxt, time, nch, sfreq);
    ADXCRS_Leave();
}

/* Loads again when less than time seconds of sound with nch channels and sfreq samples a second are
 * left. (PS2 0x146538) */
static void adxt_SetReloadTime(ADXT adxt, Float32 time, Sint32 nch, Sint32 sfreq) {
    Sint32 nsct;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080838 adxt_SetReloadTime: parameter error");
        return;
    }
    nsct = (Sint32)(time * (Float32)sfreq) / 32 * nch * 18 / ADXT_SCT_SIZE;
    adxt->minsct = nsct < adxt->maxsct ? nsct : adxt->maxsct;
    if (adxt->stm != NULL) {
        ADXSTM_SetBufSize(adxt->stm, adxt->minsct * ADXT_SCT_SIZE, adxt->maxsct * ADXT_SCT_SIZE);
    }
}

void ADXT_ResetReloadTime(ADXT adxt) {
    ADXCRS_Enter();
    adxt_ResetReloadTime(adxt);
    ADXCRS_Leave();
}

/* Loads again when less than 85 % of the buffer is left, as adxt_Create sets it. (PS2 0x146618) */
static void adxt_ResetReloadTime(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E03111501 adxt_ResetReloadTime: parameter error");
        return;
    }
    adxt->minsct = (Sint16)(0.85f * (Float32)adxt->maxsct);
    if (adxt->stm != NULL) {
        ADXSTM_SetBufSize(adxt->stm, adxt->minsct * ADXT_SCT_SIZE, adxt->maxsct * ADXT_SCT_SIZE);
    }
}

void ADXT_SetReloadSct(ADXT adxt, Sint32 minsct) {
    ADXCRS_Enter();
    adxt_SetReloadSct(adxt, minsct);
    ADXCRS_Leave();
}

/* Loads again when less than minsct sectors are left. (PS2 0x1466D8) */
static void adxt_SetReloadSct(ADXT adxt, Sint32 minsct) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080839 adxt_SetReloadSct: parameter error");
        return;
    }
    adxt->minsct = minsct;
    if (adxt->stm != NULL) {
        ADXSTM_SetBufSize(adxt->stm, adxt->minsct * ADXT_SCT_SIZE, adxt->maxsct * ADXT_SCT_SIZE);
    }
}

Sint32 ADXT_GetNumSctIbuf(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetNumSctIbuf(adxt);
    ADXCRS_Leave();
    return ret;
}

/* Number of sectors that wait for the decoder. (PS2 0x146770) */
static Sint32 adxt_GetNumSctIbuf(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080834 adxt_GetNumSctIbuf: parameter error");
        return -1;
    }
    if (adxt->sji != NULL) {
        return SJ_GetNumData(adxt->sji, SJ_LIN_DATA) / ADXT_SCT_SIZE;
    }
    return 0;
}

Sint32 ADXT_GetNumSmplObuf(ADXT adxt, Sint32 chno) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetNumSmplObuf(adxt, chno);
    ADXCRS_Leave();
    return ret;
}

/* Number of samples of a channel that wait for the output. */
static Sint32 adxt_GetNumSmplObuf(ADXT adxt, Sint32 chno) {
    if (adxt == NULL || chno < 0) {
        ADXERR_CallErrFunc1("E02080837 adxt_GetNumSmplObuf: parameter error");
        return -1;
    }
    if (adxt->sjo[chno] != NULL) {
        return SJ_GetNumData(adxt->sjo[chno], SJ_LIN_DATA) / 2;
    }
    return 0;
}

Float32 ADXT_GetIbufRemainTime(ADXT adxt) {
    Float32 ret;

    ADXCRS_Enter();
    ret = adxt_GetIbufRemainTime(adxt);
    ADXCRS_Leave();
    return ret;
}

/* Playing time in seconds of the data that waits for the decoder. (PS2 0x1468C0) */
static Float32 adxt_GetIbufRemainTime(ADXT adxt) {
    Sint32 nbyte;
    Sint32 nch;
    Float32 time = 0.0f;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080835 adxt_GetIbufRemainTime: parameter error");
        return -1.0f;
    }
    if (adxt_GetStat(adxt) >= ADXT_STAT_PREP && adxt->sji != NULL) {
        nbyte = SJ_GetNumData(adxt->sji, SJ_LIN_DATA);
        nch = adxt_GetNumChan(adxt);
        time = (Float32)(nbyte / (nch * 18) * 32) / (Float32)adxt_GetSfreq(adxt);
    }
    return time;
}

Sint32 ADXT_IsIbufSafety(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_IsIbufSafety(adxt);
    ADXCRS_Leave();
    return ret;
}

/* Whether there is so much data that nothing has to be loaded. (PS2 0x1469E0) */
static Sint32 adxt_IsIbufSafety(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080836 ADXT_IsIbufSafety: parameter error");
        return -1;
    }
    if (adxt->sji != NULL) {
        return SJ_GetNumData(adxt->sji, SJ_LIN_DATA) >= adxt->minsct * ADXT_SCT_SIZE;
    }
    return 0;
}

void ADXT_SetAutoRcvr(ADXT adxt, Sint32 rmode) {
    ADXCRS_Enter();
    adxt_SetAutoRcvr(adxt, rmode);
    ADXCRS_Leave();
}

/* ADXT_RMODE_* */
static void adxt_SetAutoRcvr(ADXT adxt, Sint32 rmode) {
    adxt->autorcvr = rmode;
}

Sint32 ADXT_IsCompleted(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_IsCompleted(adxt);
    ADXCRS_Leave();
    return ret;
}

/* (PS2 0x146AD0) */
static Sint32 adxt_IsCompleted(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080802 adxt_IsCompleted: parameter error");
        return -1;
    }
    return adxt->stat == ADXT_STAT_PLAYEND;
}

void ADXT_ExecServer(void) {
    ADXCRS_Enter();
    adxt_ExecServer();
    ADXCRS_Leave();
}

/* Does nothing when a callback calls it. */
static void adxt_ExecServer(void) {
    Sint32 i;

    ADXCRS_Lock();
    if (adxt_tsvr_enter_cnt != 0) {
        ADXCRS_Unlock();
        return;
    }
    adxt_tsvr_enter_cnt = 1;
    ADXCRS_Unlock();
    ADXSJD_ExecServer();
    adxt_tsvr_enter_cnt = 2;
    for (i = 0; i < ADXT_MAX_OBJ; i++) {
        if (adxt_obj[i].used == 1) {
            ADXT_ExecHndl(&adxt_obj[i]);
        }
    }
    adxt_tsvr_enter_cnt = 3;
    ADXRNA_ExecServer();
    adxt_tsvr_enter_cnt = 0;
}

Sint32 ADXT_GetErrCode(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetErrCode(adxt);
    ADXCRS_Leave();
    return ret;
}

/* ADXT_ERR_* */
static Sint32 adxt_GetErrCode(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080843 adxt_GetErrCode: parameter error");
        return -1;
    }
    return adxt->ercode;
}

void ADXT_ClearErrCode(ADXT adxt) {
    ADXCRS_Enter();
    adxt_ClearErrCode(adxt);
    ADXCRS_Leave();
}

static void adxt_ClearErrCode(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080844 adxt_ClearErrCode: parameter error");
        return;
    }
    adxt->ercode = ADXT_ERR_OK;
    adxt->edecpos = 0;
    adxt->edeccnt = 0;
    adxt->eshrtcnt = 0;
}

Sint32 ADXT_GetLpCnt(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetLpCnt(adxt);
    ADXCRS_Leave();
    return ret;
}

/* How often the loop was played. (PS2 0x146D70) */
static Sint32 adxt_GetLpCnt(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080829 adxt_GetLpCnt: parameter error");
        return -1;
    }
    return adxt->lpcnt;
}

void ADXT_SetLpFlg(ADXT adxt, Sint32 flg) {
    ADXCRS_Enter();
    adxt_SetLpFlg(adxt, flg);
    ADXCRS_Leave();
}

/* Switches the loop on or off. When it is off, playback goes on behind the end of the loop that is
 * being loaded, so that place is kept. (PS2 0x146DE0) */
static void adxt_SetLpFlg(ADXT adxt, Sint32 flg) {
    Sint32 pos;
    Sint32 lpstart;
    Sint32 lplen;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080828 adxt_SetLpFlg: parameter error");
        return;
    }
    adxt->lpflg = flg;
    pos = 0;
    if (adxt->sji != NULL) {
        pos = SJ_GetNumData(adxt->sji, SJ_LIN_DATA);
    }
    pos += ADXSJD_GetDecDtLen(adxt->sjd);
    lpstart =
        (ADXSJD_GetLpStartOfst(adxt->sjd) + ADXT_SCT_SIZE - 1) / ADXT_SCT_SIZE * ADXT_SCT_SIZE;
    lplen = (ADXSJD_GetLpEndOfst(adxt->sjd) + ADXT_SCT_SIZE - 1) / ADXT_SCT_SIZE * ADXT_SCT_SIZE -
            lpstart;
    if (lplen <= 0) {
        adxt->lpoffpos = 0;
    } else {
        adxt->lpoffpos = lpstart + (pos - lpstart) / lplen * lplen;
    }
}

SJ ADXT_GetInputSj(ADXT adxt) {
    SJ ret;

    ADXCRS_Enter();
    ret = adxt_GetInputSj(adxt);
    ADXCRS_Leave();
    return ret;
}

/* (PS2 0x146F20) */
static SJ adxt_GetInputSj(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080833 adxt_GetInputSj: parameter error");
        return NULL;
    }
    return adxt->sji;
}

void ADXT_SetWaitPlayStart(ADXT adxt, Sint32 flg) {
    ADXCRS_Enter();
    adxt_SetWaitPlayStart(adxt, flg);
    ADXCRS_Leave();
}

/* On: playback waits when enough is decoded to start (adxt_IsReadyPlayStart), until this is off
 * again. (PS2 0x146F90) */
static void adxt_SetWaitPlayStart(ADXT adxt, Sint32 flg) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080830 adxt_SetWaitPlayStart: parameter error");
        return;
    }
    adxt->pstwait_flag = flg;
}

Sint32 ADXT_IsReadyPlayStart(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_IsReadyPlayStart(adxt);
    ADXCRS_Leave();
    return ret;
}

/* (PS2 0x146FF8) */
static Sint32 adxt_IsReadyPlayStart(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080831 adxt_IsReadyPlayStart: parameter error");
        return -1;
    }
    return adxt->pstready_flag;
}

void ADXT_Pause(ADXT adxt, Sint32 sw) {
    ADXCRS_Enter();
    adxt_Pause(adxt, sw);
    ADXCRS_Leave();
}

static void adxt_Pause(ADXT adxt, Sint32 sw) {
    Sint32 stat;
    Sint32 tmode;
    Sint32 ncount;
    Sint32 tscale;

    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080846 adxt_Pause: parameter error");
        return;
    }
    stat = adxt->stat;
    if (sw == adxt->pause_flag) {
        return;
    }
    ADXCRS_Lock();
    adxt->pause_flag = sw;
    if (stat == ADXT_STAT_PLAYING || stat == ADXT_STAT_DECEND) {
        if (sw == 1) {
            ADXRNA_SetPlaySw(adxt->rna, 0);
        } else {
            ADXRNA_SetPlaySw(adxt->rna, 1);
            adxt->svcnt = adxt_vsync_cnt;
        }
        tmode = adxt_time_mode;
        adxt_time_mode = 0;
        adxt_GetTime(adxt, &ncount, &tscale);
        adxt_time_mode = tmode;
        ADXT_SET_TIME_POS(adxt, ncount, tscale);
    }
    ADXCRS_Unlock();
}

Sint32 ADXT_GetStatPause(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetStatPause(adxt);
    ADXCRS_Leave();
    return ret;
}

/* (PS2 0x1471D0) */
static Sint32 adxt_GetStatPause(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080847 adxt_GetStatPause: parameter error");
        return 0;
    }
    return adxt->pause_flag;
}

/* The GameCube version cannot change the pitch. */
void ADXT_SetTranspose(ADXT adxt, Sint32 transps, Sint32 detune) {}

void ADXT_GetTranspose(ADXT adxt, Sint32 *transps, Sint32 *detune) {}

void ADXT_TermSupply(ADXT adxt) {
    ADXCRS_Enter();
    adxt_TermSupply(adxt);
    ADXCRS_Leave();
}

/* No more data comes. */
static void adxt_TermSupply(ADXT adxt) {
    ADXSJD_TermSupply(adxt->sjd);
}

Sint32 ADXT_DiscardSmpl(ADXT adxt, Sint32 nsmpl) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_DiscardSmpl(adxt, nsmpl);
    ADXCRS_Leave();
    return ret;
}

/* Drops nsmpl samples of each channel during a pause and returns how many it has dropped. */
static Sint32 adxt_DiscardSmpl(ADXT adxt, Sint32 nsmpl) {
    Sint32 nd;
    Sint32 tmode;
    Sint32 ncount;
    Sint32 tscale;

    if (adxt->pause_flag == 0) {
        return 0;
    }
    nd = ADXRNA_DiscardData(adxt->rna, nsmpl);
    ADXT_ExecServer();
    tmode = adxt_time_mode;
    adxt_time_mode = 0;
    adxt_GetTime(adxt, &ncount, &tscale);
    adxt_time_mode = tmode;
    ADXT_SET_TIME_POS(adxt, ncount, tscale);
    adxt->svcnt = adxt_vsync_cnt;
    return nd;
}

void ADXT_SetTimeOfst(ADXT adxt, Sint32 ofst) {
    ADXCRS_Enter();
    adxt_SetTimeOfst(adxt, ofst);
    ADXCRS_Leave();
}

/* Number of samples that is added to the time. */
static void adxt_SetTimeOfst(ADXT adxt, Sint32 ofst) {
    adxt->time_ofst = ofst;
}

void ADXT_SetLnkSw(ADXT adxt, Sint32 sw) {
    ADXCRS_Enter();
    adxt_SetLnkSw(adxt, sw);
    ADXCRS_Leave();
}

/* On: the data consists of several files, and playback goes on behind the end of each. */
static void adxt_SetLnkSw(ADXT adxt, Sint32 sw) {
    adxt->lnkflg = sw;
    if (adxt->sjd != NULL) {
        ADXSJD_SetLnkSw(adxt->sjd, sw);
    }
}

Sint32 ADXT_GetDecNumSmpl(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetDecNumSmpl(adxt);
    ADXCRS_Leave();
    return ret;
}

static Sint32 adxt_GetDecNumSmpl(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080818 adxt_GetDecNumSmpl: parameter error");
        return -1;
    }
    return ADXSJD_GetDecNumSmpl(adxt->sjd);
}

Sint32 ADXT_GetDecDtLen(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetDecDtLen(adxt);
    ADXCRS_Leave();
    return ret;
}

/* Number of bytes that have been decoded. (PS2 0x147758) */
static Sint32 adxt_GetDecDtLen(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E04041901 adxt_GetDecDtLen: parameter error");
        return -1;
    }
    return ADXSJD_GetDecDtLen(adxt->sjd);
}

void ADXT_SetCbDec(ADXT adxt, ADXB_DECODE_FUNC func, void *obj) {
    ADXCRS_Enter();
    adxt_SetCbDec(adxt, func, obj);
    ADXCRS_Leave();
}

/* Sets a function that gets the size of the input and the output of each step. (PS2 0x1477E0) */
static void adxt_SetCbDec(ADXT adxt, ADXB_DECODE_FUNC func, void *obj) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E04041902 ADXT_SetCbDec: parameter error");
        return;
    }
    ADXSJD_SetCbDec(adxt->sjd, func, obj);
}

/* Whether ADX data begins at adr. *hdrsiz gets the length of the header. */
Bool ADXT_IsHeader(Sint8 *adr, Sint32 siz, Sint32 *hdrsiz) {
    Sint16 dlen;
    Sint8 code;
    Sint8 bps;
    Sint8 blksize;
    Sint8 nch;
    Sint32 sfreq;
    Sint32 total_nsmpl;
    Sint32 nsmpl_blk;

    if (siz < 2) {
        return FALSE;
    }
    if (*(Uint16 *)adr != ADX_HDR) {
        return FALSE;
    }
    if (ADX_DecodeInfo(adr, siz, &dlen, &code, &bps, &blksize, &nch, &sfreq, &total_nsmpl,
                       &nsmpl_blk) < 0) {
        return FALSE;
    }
    *hdrsiz = dlen;
    return TRUE;
}

/* Whether the end of ADX data begins at adr. *endsiz gets the size of the rest. */
Bool ADXT_IsEndcode(Sint8 *adr, Sint32 siz, Sint32 *endsiz) {
    if (siz < 2) {
        return FALSE;
    }
    if (*(Uint16 *)adr != ADX_FOOTER) {
        return FALSE;
    }
    *endsiz = siz;
    return TRUE;
}

Sint32 ADXT_InsertSilence(ADXT adxt, Sint32 nch, Sint32 nsmpl) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_InsertSilence(adxt, nch, nsmpl);
    ADXCRS_Leave();
    return ret;
}

/* Puts blocks with silence, nsmpl samples of each of the nch channels, in front of the decoder and
 * returns the number of samples. The place for them may be in two parts, at the end and at the
 * start of the buffer. nch must not be 0. */
static Sint32 adxt_InsertSilence(ADXT adxt, Sint32 nch, Sint32 nsmpl) {
    Sint32 blklen;
    Sint32 nbyte;
    SJ sj;
    Sint32 nbyte2;
    Sint32 nbyte1;
    SJCK ck;
    SJCK ck2;

    sj = adxt->sji;
    if (sj == NULL) {
        return 0;
    }
    blklen = nch * 18;
    nbyte = nsmpl / 32 * blklen;
    SJ_GetChunk(sj, SJ_LIN_FREE, nbyte, &ck);
    nbyte1 = ck.len / blklen * blklen;
    memset(ck.data, 0, nbyte1);
    SJ_SplitChunk(&ck, nbyte1, &ck, &ck2);
    SJ_PutChunk(sj, SJ_LIN_DATA, &ck);
    SJ_UngetChunk(sj, SJ_LIN_FREE, &ck2);
    nbyte -= nbyte1;
    SJ_GetChunk(sj, SJ_LIN_FREE, nbyte, &ck);
    nbyte2 = ck.len / blklen * blklen;
    memset(ck.data, 0, nbyte2);
    SJ_SplitChunk(&ck, nbyte2, &ck, &ck2);
    SJ_PutChunk(sj, SJ_LIN_DATA, &ck);
    SJ_UngetChunk(sj, SJ_LIN_FREE, &ck2);
    return (nbyte1 + nbyte2) / blklen * 32;
}

/* Mono output for all handles. */
void ADXT_SetOutputMono(Sint32 flag) {
    Sint32 i;
    Sint32 ch;
    ADXT adxt;

    adxt_output_mono_flag = flag;
    for (i = 0; i < ADXT_MAX_OBJ; i++) {
        adxt = &adxt_obj[i];
        if (adxt->used == 1) {
            for (ch = 0; ch < adxt->maxnch; ch++) {
                adxt_SetOutPan(adxt, ch, adxt_GetOutPan(adxt, ch));
            }
            adxt_SetOutBalance(adxt, adxt_GetOutBalance(adxt));
        }
    }
}

void ADXT_SetKeyString(ADXT adxt, const Char8 *str) {
    ADXCRS_Enter();
    adxt_SetKeyString(adxt, str);
    ADXCRS_Leave();
}

/* Sets the string that the keys of an encrypted file are made from. (PS2 0x147BE0) */
static void adxt_SetKeyString(ADXT adxt, const Char8 *str) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080860 adxt_SetKeyString: parameter error");
        return;
    }
    ADXSJD_SetExtString(adxt->sjd, str);
}
