/* CRI Sofdec (sfd_ply.c): creates and destroys handles, runs their states (SFD_ExecOne: stop,
 * preparation, standby, playback), pauses while the buffers fill, and resets a handle, which keeps
 * the user's settings.
 *
 * The names of sfply_InitFlowCnt, SFPLY_CalcAverageFps, SFD_GetFrmWithId, SFD_RelFrmById and
 * sfply_LockFrmAccess are inferred. */
#include <stddef.h>

#include "CRI/sfd.h"
#include "CRI/uty.h"
#include "layout_check.h"

SFPLY_PTSRESET_FN SFPLY_ResetPtsm;
SFPLY_PTSINFO_FN SFPLY_SetPtsInfo;
Sint32 sfply_last_hnctrl_wksiz;

/* The states in which a handle has work to do. */
#define SFPLY_IS_ACTIVE(stat)                                                                      \
    ((stat) == SFD_STAT_STOP || (stat) == SFD_STAT_PREP || (stat) == SFD_STAT_STBY ||              \
     (stat) == SFD_STAT_PLAYING)

#define SFPLY_COND_DFL_END 0x5A5A5A5A
#define SFD_HNWORK_MIN 0x3660
#define SFD_HNCTRL_WKSIZ_MAX 0x6CC0

void (*SFPLY_recordgetfrm)(SFD sfd, void *frm);

/* The default conditions, by number. SFPLY_COND_DFL_END marks the end of those in use. */
const Sint32 SFPLY_cond_dfl[SFD_COND_NUM + 1] = {
    1,                  /* SFD_COND_ERR_RECOVER */
    1,                  /* SFD_COND_MPV_COND2 */
    1,                  /* SFD_COND_DEC_IPIC */
    1,                  /* SFD_COND_DEC_PPIC */
    1,                  /* SFD_COND_DEC_BPIC */
    1,                  /* SFD_COND_VIDEO_ON */
    1,                  /* SFD_COND_AUDIO_ON */
    0,                  /* SFD_COND_DEC_EMPTY_BPIC */
    0,                  /* SFD_COND_KEEP_SUP */
    0,                  /* 0x09 */
    0,                  /* 0x0A */
    0,                  /* 0x0B */
    1,                  /* 0x0C */
    1,                  /* 0x0D */
    0,                  /* SFD_COND_IGNORE_TIME */
    SFD_SYNCMODE_VSYNC, /* SFD_COND_SYNCMODE */
    0,                  /* 0x10 */
    1,                  /* 0x11 */
    -3,                 /* 0x12 */
    1,                  /* 0x13 */
    SFD_ETIME_NONE,     /* SFD_COND_ETIME */
    1,                  /* SFD_COND_ETIME_UNIT */
    0,                  /* SFD_COND_PREPSIZE */
    3,                  /* SFD_COND_NUM_PREP_FRM */
    4096,               /* 0x18 */
    SFD_ETRG_BOTH,      /* SFD_COND_ETRG */
    1,                  /* SFD_COND_ADXT_ERR */
    60,                 /* SFD_COND_SVRFREQ */
    1,                  /* SFD_COND_Y16 */
    -1,                 /* SFD_COND_VID_STMID */
    -1,                 /* SFD_COND_AUD_STMID */
    0,                  /* 0x1F */
    0,                  /* 0x20 */
    0,                  /* 0x21 */
    0,                  /* 0x22 */
    0,                  /* 0x23 */
    0,                  /* SFD_COND_DEC_EXEC_CB */
    0,                  /* SFD_COND_DEC_SKIP_CB */
    1,                  /* SFD_COND_MAX_SKIP */
    0,                  /* SFD_COND_NEVER_SKIP */
    -30000,             /* 0x28 */
    -14000,             /* 0x29 */
    8000,               /* SFD_COND_DTIME */
    59940,              /* SFD_COND_DTIME_UNIT */
    4000,               /* SFD_COND_GETFRM_TIMING */
    4000,               /* SFD_COND_START_WAIT */
    41,                 /* SFD_COND_TIME_TOLERANCE */
    0,                  /* SFD_COND_HEAD_ANALY */
    0,                  /* SFD_COND_SEEK_GOP_DLM */
    0,                  /* SFD_COND_CONCAT */
    0,                  /* 0x32 */
    5,                  /* SFD_COND_STAGNANT_SEC */
    0,                  /* SFD_COND_REFORM_TC */
    5,                  /* SFD_COND_TCERR_SEC */
    35820000,           /* SFD_COND_LIMIT_TIME: 9 hours and 57 minutes */
    0,                  /* SFD_COND_STMID_STRICT */
    0,                  /* SFD_COND_SYSTEM_ENDCODE_SKIP */
    0,                  /* SFD_COND_VIDEO_ENDCODE_SKIP */
    0x7FFFFFFF,         /* 0x3A */
    0,                  /* SFD_COND_VID_SELECT */
    0,                  /* SFD_COND_USE_VBVSIZ */
    1,                  /* SFD_COND_TMR_TYPE */
    10,                 /* SFD_COND_TST_MOVAVE_RANGE */
    16683,              /* SFD_COND_TST_TOLERANCE */
    200000,             /* SFD_COND_TST_EXCESS_ERR */
    -16683,             /* SFD_COND_TST_ADJ_START */
    -16683,             /* SFD_COND_TST_ADJ_POFF */
    1,                  /* SFD_COND_BPA */
    66732,              /* SFD_COND_BPA_ON_LIMIT */
    133464,             /* SFD_COND_BPA_OFF_LIMIT */
    512000,             /* SFD_COND_ENOUGH_VIDATA */
    1,                  /* SFD_COND_UPDATE_TIME_AUTO */
    1,                  /* SFD_COND_TST_FLG */
    0,                  /* SFD_COND_BROKEN_LINK */
    0,                  /* 0x4A */
    0,                  /* SFD_COND_HDRCB_FN */
    0,                  /* SFD_COND_HDRCB_OBJ */
    0,                  /* SFD_COND_SEQHDRCB_FN */
    0,                  /* SFD_COND_SEQHDRCB_OBJ */
    1,                  /* SFD_COND_VIDEO_AUTO_OFF */
    1,                  /* SFD_COND_AUDIO_AUTO_OFF */
    -1,                 /* 0x51 */
    -1,                 /* 0x52 */
    0,                  /* 0x53 */
    0,                  /* 0x54 */
    0,                  /* SFD_COND_SYSFN */
    0,                  /* SFD_COND_SYSOBJ */
    0,                  /* SFD_COND_PSMAPFN */
    0,                  /* SFD_COND_PSMAPOBJ */
    0,                  /* 0x59 */
    0,                  /* 0x5A */
    0,                  /* SFD_COND_PESFN */
    0,                  /* SFD_COND_PESOBJ */
    0,                  /* SFD_COND_HDRDAT_ADR */
    0,                  /* SFD_COND_HDRDAT_SIZE */
    0,                  /* SFD_COND_SIZECB_FN */
    0,                  /* 0x60 */
    SFPLY_COND_DFL_END, /* 0x61 */
    0,                  /* 0x62 */
    0,                  /* 0x63 */
    0,                  /* 0x64 */
};

static void sfply_ChkCondDfl(void);
static void sfply_ExecOne(SFD sfd);
static void sfply_ExecOneSub(SFD sfd);
static Sint32 sfply_TrExecServer(SFD sfd);
static Sint32 sfply_StatStop(SFD sfd);
static Sint32 sfply_StatPrep(SFD sfd);
static Bool sfply_IsPrepEnd(SFD sfd);
static void sfply_AdjustPrepEnd(SFD sfd);
static void sfply_FixAvPlay(SFD sfd);
static void sfply_AdjustSyncMode(SFD sfd);
static void sfply_AdjustEtrg(SFD sfd);
static Sint32 sfply_StatStby(SFD sfd);
static Sint32 sfply_StatPlay(SFD sfd);
static Sint32 sfply_StatFin(SFD sfd);
static Bool sfply_IsStartSync(SFD sfd);
static Sint32 sfply_ChkBpa(SFD sfd);
static Bool sfply_IsBpaOn(SFD sfd);
static Bool sfply_IsBpaOff(SFD sfd);
static Bool sfply_IsAnyoneTerm(SFD sfd);
static Bool sfply_EnoughViData(SFD sfd);
static Bool sfply_EnoughAiData(SFD sfd);
static Sint32 sfply_ChkFin(SFD sfd);
static Bool sfply_IsEtime(SFD sfd);
static Bool sfply_IsEtrg(SFD sfd);
static Bool sfply_IsStagnant(SFD sfd);
static Bool sfply_IsPlayTimeAutoStop(SFD sfd);
static Sint32 sfply_Fin(SFD sfd);
static Sint32 sfply_ChkCrePara(SFD_CREPRM *prm);
static Sint32 sfply_SearchFreeHn(void);
static SFD sfply_InitHn(SFD_CREPRM *prm, Sint32 x);
static void sfply_InitMvInf(SFD_MVINF *mvinf);
static void sfply_InitPlyInf(SFD_PLYINF *plyinf);
static void sfply_InitFlowCnt(SFD_FLOWCNT *flowcnt);
static void sfply_InitTmrInf(SFD_TMRINF *tmrinf);
static Sint32 sfply_TrCreate(SFD sfd);
static Sint32 sfply_TrDestroy(SFD sfd);
static Sint32 sfply_Start(SFD sfd);
static Sint32 sfply_TrStart(SFD sfd);
static Sint32 sfply_TrStop(SFD sfd);
static Sint32 sfply_ResetHn(SFD sfd);
static Sint32 sfply_LockFrmAccess(SFD sfd, Sint32 frmaccess);

void SFPLY_Init(void) {
    sfply_ChkCondDfl();
    SFPLY_recordgetfrm = NULL;
}

/* The table of the default conditions has to be complete. (sic) The marker is at 97, not at 96, in
 * the PlayStation 2 release, too: the check always fails, and the first error code of the library
 * is always 0xFF000201. Nothing else comes of it. (PS2 0x1B3980) */
static void sfply_ChkCondDfl(void) {
    if (SFPLY_cond_dfl[96] != SFPLY_COND_DFL_END) {
        SFLIB_SetErr(NULL, 0xFF000201);
    }
}

/* Vsync tick for the SFD clock (SFTIM_VbIn). The MW player registers a callback that calls it with
 * MWSFSVM_EntryIdVfunc, so it runs as an SVM vsync server on the ADXM vsync thread. */
void SFD_VbIn(void) {
    SFTIM_VbIn();
}

/* The handle has nothing to do: its state is not an active one or nothing changed. */
Bool SFD_IsHnSvrWait(SFD sfd) {
    Sint32 stat = sfd->stat;

    if (!SFPLY_IS_ACTIVE(stat)) {
        return TRUE;
    }
    if (sfd->chg_flg != 0) {
        return FALSE;
    }
    return TRUE;
}

/* No handle has anything to do (drives the MW player's idle hook). */
Bool SFD_IsSvrWait(void) {
    SFD *hn = SFLIB_libwork.hn;
    Sint32 i;
    SFD sfd;

    for (i = 0; i < SFD_HN_MAX; i++) {
        sfd = hn[i];
        if (SFLIB_CheckHn(sfd) == 0 && !SFD_IsHnSvrWait(sfd)) {
            return FALSE;
        }
    }
    return TRUE;
}

/* The server of one handle. The MW player's decode server calls it each frame. */
Sint32 SFD_ExecOne(SFD sfd) {
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000138);
    }
    sfply_ExecOne(sfd);
    return 0;
}

/* One step of a handle, if anything changed: runs the drivers' servers and then the state's
 * function, which returns the next state. The time of the step goes to the timer information. */
static void sfply_ExecOne(SFD sfd) {
    Sint64 start;
    Sint32 stat;

    stat = sfd->stat;
    if (!SFPLY_IS_ACTIVE(stat)) {
        return;
    }
    if (sfd->chg_flg == 0) {
        return;
    }
    sfd->chg_flg = 0;
    start = SFTMR_GetTmr();
    if (stat == SFD_STAT_PREP || stat == SFD_STAT_STBY || stat == SFD_STAT_PLAYING) {
        sfply_ExecOneSub(sfd);
    }
    stat = sfd->stat;
    switch (stat) {
    case SFD_STAT_NONE:
        break;
    case SFD_STAT_STOP:
        stat = sfply_StatStop(sfd);
        break;
    case SFD_STAT_PREP:
        stat = sfply_StatPrep(sfd);
        break;
    case SFD_STAT_STBY:
        stat = sfply_StatStby(sfd);
        break;
    case SFD_STAT_PLAYING:
        stat = sfply_StatPlay(sfd);
        break;
    case SFD_STAT_PLAYEND:
        stat = sfply_StatFin(sfd);
        break;
    }
    sfd->stat = stat;
    SFTMR_AddTsum(&sfd->tmrinf.svr, SFTMR_GetTmr() - start);
}

/* (PS2 0x1B3C50) */
static void sfply_ExecOneSub(SFD sfd) {
    sfply_TrExecServer(sfd);
    SFSEE_ExecServer(sfd);
}

/* (PS2 0x1B3C78) */
static Sint32 sfply_TrExecServer(SFD sfd) {
    return SFTRN_CallTrSetup(sfd, SFD_TR_EXEC_SERVER);
}

/* Any request but the one to stop starts the preparation. (PS2 0x1B3C90) */
static Sint32 sfply_StatStop(SFD sfd) {
    Sint32 stat = sfd->stat;

    switch (sfd->req) {
    case SFD_REQ_PREP:
    case SFD_REQ_STBY:
    case SFD_REQ_START:
    case SFD_REQ_END:
        stat = SFD_STAT_PREP;
        break;
    }
    return stat;
}

/* The preparation ends when both selected streams are prepared. */
static Sint32 sfply_StatPrep(SFD sfd) {
    Sint32 req;
    Sint32 stat;

    stat = sfd->stat;
    req = sfd->req;
    if (!sfply_IsPrepEnd(sfd)) {
        return stat;
    }
    sfply_AdjustPrepEnd(sfd);
    switch (req) {
    case SFD_REQ_PREP:
        stat = SFD_STAT_PREP;
        break;
    case SFD_REQ_STBY:
        stat = SFD_STAT_STBY;
        break;
    case SFD_REQ_START:
    case SFD_REQ_END:
        if (sfply_IsStartSync(sfd)) {
            sfply_TrStart(sfd);
            stat = SFD_STAT_PLAYING;
        } else {
            stat = SFD_STAT_STBY;
        }
        break;
    }
    return stat;
}

/* The outputs of both selected streams are prepared, or their streams have ended already.
 * (PS2 0x1B3D80) */
static Bool sfply_IsPrepEnd(SFD sfd) {
    Bool vprep;
    Bool aprep;
    Bool prep;
    Bool term;

    if (SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) == 0) {
        vprep = TRUE;
    } else {
        prep = SFTRN_GetPrepFlg(sfd, SFVOM_TR);
        term = SFTRN_GetTermFlg(sfd, SFVOM_TR);
        vprep = prep | term;
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        aprep = TRUE;
    } else {
        prep = SFTRN_GetPrepFlg(sfd, SFAOAP_TR);
        term = SFTRN_GetTermFlg(sfd, SFAOAP_TR);
        aprep = prep | term;
    }
    if (vprep == 0 || aprep == 0) {
        return FALSE;
    }
    return TRUE;
}

/* Now it is known which streams the input has: adjusts the conditions that depend on it.
 * (PS2 0x1B3E30) */
static void sfply_AdjustPrepEnd(SFD sfd) {
    sfply_FixAvPlay(sfd);
    sfply_AdjustSyncMode(sfd);
    sfply_AdjustEtrg(sfd);
}

/* Switches a selected stream off when no data of it came. (PS2 0x1B3E60) */
static void sfply_FixAvPlay(SFD sfd) {
    Sint32 *cond = sfd->cond;

    if (cond[SFD_COND_VIDEO_ON] == 1 && SFBUF_GetWTot(sfd, SFBUF_VIDEO) == 0 &&
        SFBUF_GetRTot(sfd, SFBUF_VIDEO) == 0) {
        cond[SFD_COND_VIDEO_ON] = 0;
    }
    if (cond[SFD_COND_AUDIO_ON] == 1 && SFBUF_GetWTot(sfd, SFBUF_AUDIO) == 0 &&
        SFBUF_GetRTot(sfd, SFBUF_AUDIO) == 0) {
        cond[SFD_COND_AUDIO_ON] = 0;
    }
    SFSEE_FixAvPlay(sfd, cond[SFD_COND_VIDEO_ON], cond[SFD_COND_AUDIO_ON]);
}

/* The clock (SFD_COND_SYNCMODE) cannot be that of a stream that is switched off.
 * (PS2 0x1B3F08) */
static void sfply_AdjustSyncMode(SFD sfd) {
    Sint32 *cond = sfd->cond;

    if (cond[SFD_COND_AUDIO_ON] == 0 && cond[SFD_COND_SYNCMODE] == SFD_SYNCMODE_AUDIO) {
        SFSET_SetCond(sfd, SFD_COND_SYNCMODE, SFD_SYNCMODE_VSYNC);
    }
    if (cond[SFD_COND_VIDEO_ON] == 0 && cond[SFD_COND_SYNCMODE] == SFD_SYNCMODE_VSYNC) {
        SFSET_SetCond(sfd, SFD_COND_SYNCMODE, SFD_SYNCMODE_AUDIO);
    }
}

/* Decides which streams have to end for the playback to end (SFD_COND_ETRG).
 * (PS2 0x1B3F90) */
static void sfply_AdjustEtrg(SFD sfd) {
    Sint32 *cond = sfd->cond;
    Sint32 sel;
    Sint32 etrg;

    sel = 0;
    if (cond[SFD_COND_AUDIO_ON] == 1) {
        sel |= 1;
    }
    if (cond[SFD_COND_VIDEO_ON] == 1) {
        sel |= 2;
    }
    switch (sel) {
    case 1:
        etrg = SFD_ETRG_AUDIO;
        break;
    case 2:
        etrg = SFD_ETRG_VIDEO;
        break;
    case 3:
        etrg = SFSET_GetCond(sfd, SFD_COND_ETRG);
        if (etrg == SFD_ETRG_BOTH) {
            if (UTY_IsTmrVoid() || SFSET_GetCond(sfd, SFD_COND_TST_FLG) == 0) {
                etrg = SFD_ETRG_EITHER;
            }
        }
        break;
    default:
        etrg = SFD_ETRG_EITHER;
        break;
    }
    SFSET_SetCond(sfd, SFD_COND_ETRG, etrg);
}

/* Waits for the request to start and for the start condition. (PS2 0x1B4058) */
static Sint32 sfply_StatStby(SFD sfd) {
    Sint32 stat = sfd->stat;

    switch (sfd->req) {
    case SFD_REQ_PREP:
        stat = SFD_STAT_PREP;
        break;
    case SFD_REQ_STBY:
        stat = SFD_STAT_STBY;
        break;
    case SFD_REQ_START:
    case SFD_REQ_END:
        if (sfply_IsStartSync(sfd)) {
            sfply_TrStart(sfd);
            stat = SFD_STAT_PLAYING;
        }
        break;
    }
    return stat;
}

/* Playback: looks whether it ends, and whether it has to wait for data. */
static Sint32 sfply_StatPlay(SFD sfd) {
    Sint32 stat;

    if (sfply_ChkFin(sfd) != 0) {
        return sfd->stat;
    }
    if (sfply_ChkBpa(sfd) != 0) {
        return sfd->stat;
    }
    stat = sfd->stat;
    switch (sfd->req) {
    case SFD_REQ_PREP:
    case SFD_REQ_STBY:
    case SFD_REQ_START:
        break;
    case SFD_REQ_END:
        stat = SFD_STAT_PLAYEND;
        break;
    }
    return stat;
}

/* (PS2 0x1B4168) */
static Sint32 sfply_StatFin(SFD sfd) {
    return sfd->stat;
}

/* The playback may start. With SFD_COND_IGNORE_TIME the vsyncs of SFD_COND_START_WAIT have to pass
 * first. (PS2 0x1B4170) */
static Bool sfply_IsStartSync(SFD sfd) {
    Sint32 *cond = sfd->cond;
    SFTIM_WORK *tim = &sfd->tim;

    if (cond[SFD_COND_IGNORE_TIME] == 0) {
        return TRUE;
    }
    if (cond[SFD_COND_VIDEO_ON] == 0) {
        return TRUE;
    }
    if (tim->x2b0 != 0) {
        return TRUE;
    }
    if (tim->vcnt >= cond[SFD_COND_START_WAIT]) {
        return TRUE;
    }
    if (sfply_IsEtrg(sfd)) {
        return TRUE;
    }
    return FALSE;
}

/* Starts and ends the pause of the playback while there is too little data. (PS2 0x1B41D8) */
static Sint32 sfply_ChkBpa(SFD sfd) {
    SFD_PLYINF *plyinf = &sfd->plyinf;
    Sint32 cs;
    Sint32 err;

    SFLIB_LockCs(&cs);
    err = 0;
    if (plyinf->bpa == 0) {
        if (sfply_IsBpaOn(sfd)) {
            plyinf->bpa = 1;
            plyinf->nbpa++;
            err = SFPL2_Pause(sfd, 1);
        }
    } else {
        if (sfply_IsBpaOff(sfd)) {
            plyinf->bpa = 0;
            err = SFPL2_Pause(sfd, 0);
        }
    }
    SFLIB_UnlockCs(&cs);
    return err;
}

/* The playback has run out of data: neither the audio nor the system buffer has any, the video
 * buffer has too little, and the clock has come close to the time of the decoded data. */
static Bool sfply_IsBpaOn(SFD sfd) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    Sint32 time;
    Sint32 tunit;
    Sint32 limit;
    Sint32 limit_tunit;

    if (SFSET_GetCond(sfd, SFD_COND_BPA) == 0) {
        return FALSE;
    }
    if (SFSET_GetCond(sfd, SFD_COND_SYNCMODE) == SFD_SYNCMODE_NONE) {
        return FALSE;
    }
    if (sfd->pause_sw != 0) {
        return FALSE;
    }
    if (sfd->stat != SFD_STAT_PLAYING) {
        return FALSE;
    }
    if (sfply_IsAnyoneTerm(sfd)) {
        return FALSE;
    }
    if (SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) == 1 && sfd->plyinf.vin_empty == 0) {
        return FALSE;
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 1 && SFBUF_RingGetDataSiz(sfd, SFBUF_AUDIO) > 0) {
        return FALSE;
    }
    if (SFTRN_IsSetup(sfd, SFMPS_TR) && SFBUF_RingGetDataSiz(sfd, SFBUF_SYSTEM) > 0) {
        return FALSE;
    }
    if (SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) == 1) {
        if (sfply_EnoughViData(sfd)) {
            return FALSE;
        }
    }
    SFTIM_GetTime(sfd, &time, &tunit);
    limit = tim->dec_ftime;
    limit_tunit = tim->dec_ftunit;
    limit -= UTY_MulDiv(SFSET_GetCond(sfd, SFD_COND_BPA_ON_LIMIT), limit_tunit, 1000000);
    if (time <= 0 || limit <= 0) {
        return FALSE;
    }
    if (SFD_CmpTime(time, tunit, limit, limit_tunit)) {
        return FALSE;
    }
    return TRUE;
}

/* A stream has ended, there is enough data again, or the clock is far enough behind the time of the
 * decoded data. (PS2 0x1B4408) */
static Bool sfply_IsBpaOff(SFD sfd) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    Sint32 time;
    Sint32 tunit;
    Sint32 limit;
    Sint32 limit_tunit;

    if (sfply_IsAnyoneTerm(sfd)) {
        return TRUE;
    }
    if (SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) == 1) {
        if (sfply_EnoughViData(sfd)) {
            return TRUE;
        }
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 1) {
        if (sfply_EnoughAiData(sfd)) {
            return TRUE;
        }
    }
    SFTIM_GetTime(sfd, &time, &tunit);
    limit = tim->dec_ftime;
    limit_tunit = tim->dec_ftunit;
    limit -= UTY_MulDiv(SFSET_GetCond(sfd, SFD_COND_BPA_OFF_LIMIT), limit_tunit, 1000000);
    if (SFD_CmpTime(time, tunit, limit, limit_tunit)) {
        return TRUE;
    }
    return FALSE;
}

/* A selected output or one of the buffers has reached its end. (PS2 0x1B44E8) */
static Bool sfply_IsAnyoneTerm(SFD sfd) {
    Sint32 i;

    if (SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) && SFTRN_GetTermFlg(sfd, SFVOM_TR)) {
        return TRUE;
    }
    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) && SFTRN_GetTermFlg(sfd, SFAOAP_TR)) {
        return TRUE;
    }
    for (i = 0; i < SFD_BUF_NUM; i++) {
        if (SFBUF_GetTermFlg(sfd, i)) {
            return TRUE;
        }
    }
    return FALSE;
}

/* The video decoder's input buffer is filled to 80 % or has the amount of SFD_COND_ENOUGH_VIDATA.
 * (PS2 0x1B4588) */
static Bool sfply_EnoughViData(SFD sfd) {
    SFBUF_RING *ring = &sfd->buf[sfd->tr[SFMPV_TR].bufin].u.ring;
    Sint32 ndata;

    ndata = SJ_GetNumData(ring->sup.sj, SJ_LIN_DATA);
    if (ndata >= ring->sup.size * 80 / 100 || ndata >= SFSET_GetCond(sfd, SFD_COND_ENOUGH_VIDATA)) {
        return TRUE;
    }
    return FALSE;
}

/* The audio decoder's input buffer is filled to 80 %. (PS2 0x1B4640) */
static Bool sfply_EnoughAiData(SFD sfd) {
    SFBUF_RING *ring = &sfd->buf[sfd->tr[SFADXT_TR].bufin].u.ring;
    Sint32 ndata;

    ndata = SJ_GetNumData(ring->sup.sj, SJ_LIN_DATA);
    if (ndata >= ring->sup.size * 80 / 100) {
        return TRUE;
    }
    return FALSE;
}

/* Ends the playback at the user's end time, at the end of the streams, when the clock stands still
 * and at the automatic stop time. (PS2 0x1B46C0) */
static Sint32 sfply_ChkFin(SFD sfd) {
    if (sfply_IsEtime(sfd) || sfply_IsEtrg(sfd) || sfply_IsStagnant(sfd) ||
        sfply_IsPlayTimeAutoStop(sfd)) {
        return sfply_Fin(sfd);
    }
    return 0;
}

/* The user's end time (SFD_COND_ETIME) is reached. (PS2 0x1B4730) */
static Bool sfply_IsEtime(SFD sfd) {
    Sint32 *cond = sfd->cond;
    Sint32 time;
    Sint32 tunit;
    Sint32 etime = cond[SFD_COND_ETIME];
    Sint32 etime_tunit = cond[SFD_COND_ETIME_UNIT];

    if (etime == SFD_ETIME_NONE) {
        return FALSE;
    }
    SFTIM_GetTime(sfd, &time, &tunit);
    if (time < 0) {
        return FALSE;
    }
    if (UTY_CmpTime(time, tunit, etime, etime_tunit) != 0) {
        return FALSE;
    }
    return TRUE;
}

/* The streams have ended whose end is the end of the playback (SFD_COND_ETRG). (PS2 0x1B47A0) */
static Bool sfply_IsEtrg(SFD sfd) {
    Sint32 *cond = sfd->cond;
    Bool vterm;
    Bool aterm;
    Bool etrg;

    if (cond[SFD_COND_AUDIO_ON] == 0 && cond[SFD_COND_VIDEO_ON] == 0) {
        return TRUE;
    }
    etrg = FALSE;
    vterm = SFTRN_GetTermFlg(sfd, SFVOM_TR);
    aterm = SFTRN_GetTermFlg(sfd, SFAOAP_TR);
    switch (SFSET_GetCond(sfd, SFD_COND_ETRG)) {
    case SFD_ETRG_AUDIO:
        etrg = aterm;
        break;
    case SFD_ETRG_VIDEO:
        etrg = vterm;
        break;
    case SFD_ETRG_EITHER:
        etrg = aterm | vterm;
        break;
    case SFD_ETRG_BOTH:
        etrg = aterm & vterm;
        break;
    }
    return etrg;
}

/* The clock stands still although nothing is paused. (PS2 0x1B4868) */
static Bool sfply_IsStagnant(SFD sfd) {
    SFD_PLYINF *plyinf = &sfd->plyinf;

    if (sfd->stat != SFD_STAT_PLAYING || sfd->pause_sw == 1 || plyinf->bpa == 1) {
        return FALSE;
    }
    if (SFTIM_IsStagnant(sfd)) {
        return TRUE;
    }
    return FALSE;
}

/* The clock has reached the automatic stop time (SFD_COND_LIMIT_TIME).
 * (PS2 0x1B48C0) */
static Bool sfply_IsPlayTimeAutoStop(SFD sfd) {
    SFD_PLYINF *plyinf = &sfd->plyinf;
    Sint32 time;
    Sint32 tunit;

    if (sfd->stat != SFD_STAT_PLAYING || sfd->pause_sw == 1 || plyinf->bpa == 1) {
        return FALSE;
    }
    if (SFTIM_GetTimeSub(sfd, &time, &tunit) != 0) {
        return FALSE;
    }
    if (time < 0) {
        return FALSE;
    }
    if (SFD_CmpTime(SFSET_GetCond(sfd, SFD_COND_LIMIT_TIME), 1000, time, tunit)) {
        return TRUE;
    }
    return FALSE;
}

/* Stops the outputs and requests the end state. (PS2 0x1B4950) */
static Sint32 sfply_Fin(SFD sfd) {
    Sint32 err;

    err = sfply_TrStop(sfd);
    if (err != 0) {
        return err;
    }
    sfd->req = SFD_REQ_END;
    SFPLY_CalcAverageFps(sfd);
    return 0;
}

/* Creates a handle in the memory of the parameters. The MW player calls it in mwsfcre_CreateSfd. */
SFD SFD_Create(SFD_CREPRM *prm, Sint32 x) {
    SFD *hn = SFLIB_libwork.hn;
    SFD sfd;
    Sint32 no;

    if (sfply_ChkCrePara(prm) != 0) {
        return NULL;
    }
    no = sfply_SearchFreeHn();
    if (no == -1) {
        SFLIB_SetErr(NULL, 0xFF000206);
        return NULL;
    }
    sfd = sfply_InitHn(prm, x);
    hn[no] = sfd;
    return sfd;
}

/* (PS2 0x1B4AE8) */
static Sint32 sfply_ChkCrePara(SFD_CREPRM *prm) {
    if (prm->adr == 0) {
        return SFLIB_SetErr(NULL, 0xFF000204);
    }
    if ((Uint32)prm->hnwksiz < SFD_HNWORK_MIN) {
        return SFLIB_SetErr(NULL, 0xFF000205);
    }
    return 0;
}

/* (PS2 0x1B4B50) */
static Sint32 sfply_SearchFreeHn(void) {
    SFD *hn = SFLIB_libwork.hn;
    Sint32 i;

    for (i = 0; i < SFD_HN_MAX; i++) {
        if (hn[i] == NULL) {
            return i;
        }
    }
    return -1;
}

/* Builds a handle at the first 32-byte boundary of the work area: a copy of the creation
 * parameters, the library's conditions, and the work of the clock, of the 8 buffers, of the 9
 * drivers and of the seek support. All handles need work areas of the same size. */
static SFD sfply_InitHn(SFD_CREPRM *prm, Sint32 x) {
    void *work = prm->hnwork;
    Sint32 wksiz = prm->hnwksiz;
    Uint32 ndword = (Uint32)wksiz / 4;
    SFD sfd;

    if (work == NULL) {
        return NULL;
    }
    if (wksiz <= 0 || (Uint32)wksiz > SFD_HNCTRL_WKSIZ_MAX) {
        return NULL;
    }
    if (sfply_last_hnctrl_wksiz != 0 && sfply_last_hnctrl_wksiz != wksiz) {
        return NULL;
    }
    sfply_last_hnctrl_wksiz = wksiz;
    UTY_MemsetDword(work, 0, ndword);
    sfd = (SFD)(((Uint32)work + 31) & ~31);
    sfd->stat = sfd->req = SFD_STAT_NONE; /* SFD_REQ_NONE is 0 as well */
    prm->adr = (prm->adr + 31) & ~31;
    sfd->prm = *prm;
    sfd->chg_flg = 1;
    sfd->pause_sw = 0;
    sfd->pause_cnt = 0;
    sfd->frmaccess = SFD_FRMACCESS_NONE;
    sfd->next_frmid = 0;
    SFHDS_InitFhd(&sfd->fhd);
    sfply_InitMvInf(&sfd->mvinf);
    sfply_InitPlyInf(&sfd->plyinf);
    sfply_InitTmrInf(&sfd->tmrinf);
    SFLIB_InitErrInf(&sfd->err);
    MEM_Copy(sfd->cond, SFLIB_libwork.cond, sizeof(sfd->cond));
    MEM_Copy(sfd->cond_def, SFLIB_libwork.cond, sizeof(sfd->cond_def));
    SFTIM_InitHn(sfd, &sfd->tim);
    if (SFBUF_InitHn(sfd, sfd->buf, prm) != 0) {
        return NULL;
    }
    SFTRN_InitHn(sfd, sfd->tr, prm, x);
    SFSEE_InitHn(&sfd->see);
    if (sfply_TrCreate(sfd) != 0) {
        return NULL;
    }
    sfd->req = SFD_REQ_STOP;
    sfd->stat = SFD_STAT_STOP;
    return sfd;
}

/* (PS2 0x1B4DC0) */
static void sfply_InitMvInf(SFD_MVINF *mvinf) {
    UTY_MemsetDword(mvinf, 0, sizeof(*mvinf) / 4);
    mvinf->width = 0;
    mvinf->height = 0;
    mvinf->mb_width = 0;
    mvinf->mb_height = 0;
    mvinf->bitrate = 0;
    mvinf->picrate = 0;
    mvinf->mux_rate = 0;
    mvinf->fixflg = 1;
    mvinf->vbvbufsiz = 0;
    mvinf->numelem_aud = -1;
    mvinf->numelem_vid = -1;
    mvinf->numelem_prv = -1;
}

/* (PS2 0x1B4E28) */
static void sfply_InitPlyInf(SFD_PLYINF *plyinf) {
    UTY_MemsetDword(plyinf, 0, sizeof(*plyinf) / 4);
    plyinf->ndecpic = 0;
    plyinf->nskippic = 0;
    plyinf->dctcnt0 = 0;
    plyinf->dctcnt1 = 0;
    plyinf->nskipemptyb = 0;
    plyinf->getcnt = 0;
    plyinf->relcnt = 0;
    plyinf->bpa = 0;
    plyinf->nbpa = 0;
    plyinf->vin_empty = 0;
    plyinf->nofrm = 0;
    plyinf->x30 = 0;
    sfply_InitFlowCnt(&plyinf->system);
    sfply_InitFlowCnt(&plyinf->video);
    sfply_InitFlowCnt(&plyinf->audio);
    sfply_InitFlowCnt(&plyinf->adxtin);
}

/* (PS2 0x1B4EA0) */
static void sfply_InitFlowCnt(SFD_FLOWCNT *flowcnt) {
    flowcnt->supplied = 0;
    flowcnt->consumed = 0;
    flowcnt->discarded = 0;
}

/* (PS2 0x1B4EB0) */
static void sfply_InitTmrInf(SFD_TMRINF *tmrinf) {
    Sint32 i;

    UTY_MemsetDword(tmrinf, 0, sizeof(*tmrinf) / 4);
    for (i = 0; i < 5; i++) {
        SFTMR_InitTsum(&tmrinf->dec[i]);
    }
    SFTMR_InitTsum(&tmrinf->svr);
    tmrinf->start = 0;
    tmrinf->end = 0;
    tmrinf->tunit = 0;
    tmrinf->nfrm = 0;
    tmrinf->average_fps = 0.0f;
}

/* Counts decoded pictures and calls the function of SFD_COND_DEC_EXEC_CB. */
void SFPLY_AddDecPic(SFD sfd, Sint32 n, Sint32 pic_type) {
    SFD_PLYINF *plyinf = &sfd->plyinf;
    SFPLY_PICFN func;

    plyinf->ndecpic += n;
    func = (SFPLY_PICFN)SFSET_GetCond(sfd, SFD_COND_DEC_EXEC_CB);
    if (func != NULL) {
        func(sfd, pic_type, plyinf);
    }
}

/* Counts skipped pictures and calls the function of SFD_COND_DEC_SKIP_CB. */
void SFPLY_AddSkipPic(SFD sfd, Sint32 n, Sint32 pic_type) {
    SFD_PLYINF *plyinf = &sfd->plyinf;
    SFPLY_PICFN func;

    plyinf->nskippic += n;
    func = (SFPLY_PICFN)SFSET_GetCond(sfd, SFD_COND_DEC_SKIP_CB);
    if (func != NULL) {
        func(sfd, pic_type, plyinf);
    }
}

/* (PS2 0x1B4FF8) */
static Sint32 sfply_TrCreate(SFD sfd) {
    return SFTRN_CallTrSetup(sfd, SFD_TR_CREATE);
}

/* Returns the error of the drivers, which mwsfdcre.c looks at. */
Sint32 SFD_Destroy(SFD sfd) {
    SFD *hn;
    Sint32 err;
    Sint32 i;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000131);
    }
    SFPLY_Stop(sfd);
    SFHDS_FinishFhd(&sfd->fhd);
    SFBUF_DestroySj(sfd);
    err = sfply_TrDestroy(sfd);
    hn = SFLIB_libwork.hn;
    for (i = 0; i < SFD_HN_MAX; i++) {
        if (hn[i] == sfd) {
            hn[i] = NULL;
        }
    }
    return err;
}

/* (PS2 0x1B50B0) */
static Sint32 sfply_TrDestroy(SFD sfd) {
    sfd->stat = SFD_STAT_NONE;
    sfd->req = SFD_REQ_NONE;
    return SFTRN_CallTrSetup(sfd, SFD_TR_DESTROY);
}

/* Requests the playback. The states up to it follow as the streams are prepared. With
 * SFD_COND_HEAD_ANALY the request goes to the standby state only. */
Sint32 SFD_Start(SFD sfd) {
    Sint32 err;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000132);
    }
    if (SFSET_GetCond(sfd, SFD_COND_HEAD_ANALY) == 1) {
        err = SFPL2_Standby(sfd);
    } else {
        err = sfply_Start(sfd);
    }
    sfd->chg_flg = 1;
    return err;
}

/* (PS2 0x1B5158) */
static Sint32 sfply_Start(SFD sfd) {
    sfd->req = SFD_REQ_START;
    return 0;
}

/* (PS2 0x1B5168) */
static Sint32 sfply_TrStart(SFD sfd) {
    return SFTRN_CallTrtTrif(sfd, SFAOAP_TR, SFD_TR_START, 0, 0);
}

Sint32 SFD_Stop(SFD sfd) {
    Sint32 err;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000133);
    }
    err = SFPLY_Stop(sfd);
    sfd->chg_flg = 1;
    return err;
}

/* Stops the outputs and sets the handle up again, so that it is ready for the next start. The seek
 * support uses it as well in the PlayStation 2 release. (PS2 0x1B51E8) */
Sint32 SFPLY_Stop(SFD sfd) {
    Sint32 err;

    if (sfd->stat == SFD_STAT_STOP) {
        return 0;
    }
    err = sfply_TrStop(sfd);
    if (err != 0) {
        return err;
    }
    sfd->req = SFD_REQ_NONE;
    sfd->stat = SFD_STAT_NONE;
    SFPLY_SetResetFlg(1);
    err = sfply_ResetHn(sfd);
    SFPLY_SetResetFlg(0);
    if (err != 0) {
        return err;
    }
    return 0;
}

/* (PS2 0x1B5250) */
void SFPLY_SetResetFlg(Sint32 flg) {
    SFLIB_libwork.resetpara.flg = flg;
}

/* A handle is being set up again: the drivers' create and destroy functions keep some of their
 * settings then. */
Sint32 SFPLY_GetResetFlg(void) {
    return SFLIB_libwork.resetpara.flg;
}

/* (PS2 0x1B5270) */
static Sint32 sfply_TrStop(SFD sfd) {
    Sint32 err;

    if (sfd->stat == SFD_STAT_PLAYING) {
        err = SFTRN_CallTrtTrif(sfd, SFAOAP_TR, SFD_TR_STOP, 0, 0);
        if (err != 0) {
            return err;
        }
    }
    sfd->stat = SFD_STAT_STOP;
    sfd->req = SFD_REQ_STOP;
    return 0;
}

/* Destroys the handle and creates it again in the same memory; what the user has set is kept: the
 * conditions, the callbacks, the speed, the seek work and the PTS work. */
static Sint32 sfply_ResetHn(SFD sfd) {
    Sint32 nmpv;
    SFD_CREPRM prm;
    Sint32 cond[SFD_COND_NUM];
    Uint8 mpvcond[0x40];
    SFBUF_RINF inf;
    SFPLY_PTSM ptsm;
    Sint32 keepsup;
    Sint32 supadr = 0;
    void (*errfn)(void *obj, Sint32 code);
    void *errobj;
    SFTIM_FN usrtimefn;
    SFTIM_FN extfn;
    Sint32 extwrap;
    void *extobj;
    SFTIM_ISSKIPFN isskipfn;
    Sint32 speed;
    SFSEE_WORK *see;
    Sint32 byterate;
    Sint32 fsize;
    Sint32 tottime;
    Sint32 tunit;
    Sint32 seekpos;
    SFPTS_QUE *ptsque;
    SFPTS_ENT *ptsent;
    Sint32 ptssiz;
    Sint32 ret;

    prm = sfd->prm;
    keepsup = sfd->cond[SFD_COND_KEEP_SUP];
    if (keepsup) {
        SFD_GetWritePtr(sfd, &inf);
        supadr = inf.rsv[1];
    }
    SFHDS_FinishFhd(&sfd->fhd);
    SFBUF_DestroySj(sfd);
    errobj = sfd->err.obj;
    errfn = sfd->err.fn;
    usrtimefn = sfd->tim.timefn[SFD_SYNCMODE_USRTIME];
    extfn = sfd->tim.extfn;
    extwrap = sfd->tim.ext_wrap;
    extobj = sfd->tim.ext_obj;
    isskipfn = sfd->tim.isskipfn;
    speed = sfd->tim.speed;
    ptsm = sfd->tim.ptsm;
    see = sfd->see.wk;
    if (see != NULL) {
        byterate = see->byterate;
        fsize = see->fsize;
        tottime = see->tottime;
        tunit = see->tunit;
        seekpos = see->seekpos;
    } else {
        seekpos = 0;
        tunit = 0;
        tottime = 0;
        fsize = 0;
        byterate = 0;
    }
    ptsque = &sfd->buf[SFBUF_VIDEO].u.ring.ptsque;
    ptsent = ptsque->ent;
    ptssiz = ptsque->num * sizeof(SFPTS_ENT);
    nmpv = SFMPV_SaveCond(sfd, mpvcond, sizeof(mpvcond));
    ret = sfply_TrDestroy(sfd);
    if (ret != 0) {
        return ret;
    }
    MEM_Copy(cond, sfd->cond_def, sizeof(cond));
    sfd = sfply_InitHn(&prm, 0);
    if (sfd == NULL) {
        return SFLIB_SetErr(NULL, 0xFF000202);
    }
    MEM_Copy(sfd->cond, cond, sizeof(cond));
    MEM_Copy(sfd->cond_def, cond, sizeof(cond));
    SFMPV_RestoreCond(sfd, mpvcond, nmpv);
    if (keepsup) {
        ret = SFD_GetWritePtr(sfd, &inf);
        if (ret != 0) {
            return ret;
        }
        ret = SFD_AddWritePtr(sfd, supadr, inf.rsv[1]);
        if (ret != 0) {
            return ret;
        }
        SFD_TermSupply(sfd);
    }
    if (errfn != NULL) {
        SFD_SetErrFn(sfd, errfn, errobj);
    }
    if (usrtimefn != NULL) {
        SFD_SetUsrTimeFn(sfd, usrtimefn);
    }
    if (extfn != NULL) {
        SFD_SetExtClockFn(sfd, extfn, extwrap, extobj);
    }
    if (isskipfn != NULL) {
        SFD_SetUsrIsSkipFn(sfd, isskipfn);
    }
    if (speed != 1000) {
        SFD_SetSpeed(sfd, speed);
    }
    if (ptsm.x00 != NULL) {
        sfd->tim.ptsm = ptsm;
        if (SFPLY_ResetPtsm != NULL) {
            SFPLY_ResetPtsm(&ptsm);
        }
    }
    if (see != NULL) {
        SFD_EntrySeek(sfd, see);
        SFD_SetByteRate(sfd, byterate);
        SFD_SetFileSize(sfd, fsize);
        SFD_SetTotTime(sfd, tottime, tunit);
        SFD_SetSeekPos(sfd, seekpos);
    }
    if (ptsent != NULL) {
        SFD_SetVideoPts(sfd, ptsent, ptssiz);
    }
    return 0;
}

/* Writable region of the input buffer. (PS2 0x1B56A0) */
Sint32 SFD_GetWritePtr(SFD sfd, SFBUF_RINF *inf) {
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000134);
    }
    return SFTRN_CallTrtTrif(sfd, SFMEM_TR, SFD_TR_GET_WRITE, (Sint32)inf, 0);
}

/* Hands nbyte bytes at adr to the input driver. (PS2 0x1B5710) */
Sint32 SFD_AddWritePtr(SFD sfd, Sint32 adr, Sint32 nbyte) {
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000135);
    }
    return SFTRN_CallTrtTrif(sfd, SFMEM_TR, SFD_TR_ADD_WRITE, adr, nbyte);
}

/* Declares the input finished: sets the terminate flag on the input driver's output buffer so the
 * demuxer/decoders drain and the play ends (linked play, stream-joint starts). */
Sint32 SFD_TermSupply(SFD sfd) {
    Sint32 buf;

    if (SFLIB_CheckHn(sfd) != 0) {
        /* original: reports the same code as SFD_AddWritePtr */
        return SFLIB_SetErr(NULL, 0xFF000135);
    }
    buf = sfd->tr[SFMEM_TR].bufout[0];
    if (SFBUF_GetTermFlg(sfd, buf) == 1) {
        return 0;
    }
    SFBUF_SetTermFlg(sfd, buf, 1);
    sfd->chg_flg = 1;
    return 0;
}

/* The average frame rate from the first frame to now. The library's SFD_GetTmrInf, which this game
 * does not use, calls it as well. (PS2 0x1B5840) */
void SFPLY_CalcAverageFps(SFD sfd) {
    sfd->tmrinf.end = SFTMR_GetTmr();
    sfd->tmrinf.tunit = SFTMR_GetTmrUnit();
    sfd->tmrinf.nfrm = sfd->plyinf.getcnt;
    if (sfd->tmrinf.end - sfd->tmrinf.start != 0) {
        sfd->tmrinf.average_fps = (Float32)(sfd->tmrinf.nfrm * sfd->tmrinf.tunit) /
                                  (Float32)(sfd->tmrinf.end - sfd->tmrinf.start);
    }
}

/* Asks the selected video output driver for the next frame. The frame also gets an id, with which
 * SFD_RelFrmById gives it back, so that several frames can be out at the same time. Returns FALSE
 * when there is no frame. The name is inferred. (PS2 0x1B58C8) */
Bool SFD_GetFrmWithId(SFD sfd, Sint32 *frmid, SFD_VFRM_INF **frm) {
    *frm = NULL;
    *frmid = -1;
    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, 0xFF00013A);
        return FALSE;
    }
    if (sfply_LockFrmAccess(sfd, SFD_FRMACCESS_ID) != 0) {
        return FALSE;
    }
    SFTRN_CallTrtTrif(sfd, SFVOM_TR, SFD_TR_GET_READ, (Sint32)frm, (Sint32)frmid);
    if (SFPLY_recordgetfrm != NULL) {
        SFPLY_recordgetfrm(sfd, *frm);
    }
    if (*frm == NULL) {
        return FALSE;
    }
    if (sfd->plyinf.getcnt == 0) {
        sfd->tmrinf.start = SFTMR_GetTmr();
    }
    sfd->plyinf.getcnt++;
    return TRUE;
}

/* Gives the frame with the id of SFD_GetFrmWithId back. The name is inferred. (PS2 0x1B59B0) */
void SFD_RelFrmById(SFD sfd, Sint32 frmid) {
    if (SFLIB_CheckHn(sfd) != 0) {
        SFLIB_SetErr(NULL, 0xFF00013B);
        return;
    }
    if (sfply_LockFrmAccess(sfd, SFD_FRMACCESS_ID) != 0) {
        return;
    }
    sfd->plyinf.relcnt++;
    SFTRN_CallTrtTrif(sfd, SFVOM_TR, SFD_TR_ADD_READ, 0, frmid);
}

/* Asks the selected video output driver (SFVOM_TR, GetRead) for the next frame; *frm = 0 when it
 * returns none. Counts the frame when none is out (recording the time of the first) and calls
 * the optional record hook. */
Sint32 SFD_GetFrm(SFD sfd, SFD_VFRM_INF **frm) {
    Sint32 ret;

    *frm = NULL;
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000136);
    }
    ret = sfply_LockFrmAccess(sfd, SFD_FRMACCESS_SINGLE);
    if (ret != 0) {
        return ret;
    }
    ret = SFTRN_CallTrtTrif(sfd, SFVOM_TR, SFD_TR_GET_READ, (Sint32)frm, 0);
    if (*frm != NULL && sfd->plyinf.getcnt == sfd->plyinf.relcnt) {
        if (sfd->plyinf.getcnt == 0) {
            sfd->tmrinf.start = SFTMR_GetTmr();
        }
        sfd->plyinf.getcnt++;
    }
    if (SFPLY_recordgetfrm != NULL) {
        SFPLY_recordgetfrm(sfd, *frm);
    }
    return ret;
}

/* Returns a decoded frame to the video output driver (SFVOM_TR, AddRead) and counts the release
 * while a frame is out (relcnt catches up with getcnt); mwPlyRelCurFrm. */
Sint32 SFD_RelFrm(SFD sfd, SFD_VFRM_INF *frm) {
    Sint32 ret;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000137);
    }
    ret = sfply_LockFrmAccess(sfd, SFD_FRMACCESS_SINGLE);
    if (ret != 0) {
        return ret;
    }
    if (sfd->plyinf.relcnt < sfd->plyinf.getcnt) {
        sfd->plyinf.relcnt++;
    }
    return SFTRN_CallTrtTrif(sfd, SFVOM_TR, SFD_TR_ADD_READ, (Sint32)frm, 0);
}

/* The first access to a frame decides with which pair of functions the frames of the handle are
 * taken; the other pair is refused from then on. (PS2 0x1B5BF0) */
static Sint32 sfply_LockFrmAccess(SFD sfd, Sint32 frmaccess) {
    if (sfd->frmaccess == SFD_FRMACCESS_NONE) {
        sfd->frmaccess = frmaccess;
        return 0;
    }
    if (sfd->frmaccess == frmaccess) {
        return 0;
    }
    return SFLIB_SetErr(sfd, 0xFF000207);
}

/* Tells the input driver where its data comes from: a memory range or a stream joint (the player's
 * file ring fed by ADXSTM). MWSFCRE_SetSupplySj calls it at every start. */
Sint32 SFD_SetSupplySj(SFD sfd, SFBUF_SUP *sup) {
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000139);
    }
    return SFBUF_SetSupplySj(sfd, sup);
}
