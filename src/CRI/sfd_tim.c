/* CRI Sofdec (sfd_tim.c): the clock of a movie, which SFD_COND_SYNCMODE selects (vertical sync,
 * external, the user's or the sound's), the decision whether a frame is due, and the conversion of
 * time codes. */
#include <stddef.h>

#include "CRI/cri_xpt.h"
#include "CRI/sfd.h"
#include "CRI/uty.h"

#define SFTIM_NONE -5
#define SFTIM_INTMAX 0x7FFFFFFF
#define SFTIM_TC2TIME_NUM 9

static void sftim_Tc2Time59D(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale);

static void sftim_Tc2Time29D(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale);

static void sftim_Tc2Time23D(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale);

static void sftim_Tc2Time59N(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale);

static void sftim_Tc2Time29N(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale);

static void sftim_Tc2Time23N(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale);

static void sftim_Tc2TimeN(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale);

static Sint32 sftim_GetTimeExtClock(SFD sfd, Sint32 *ncount, Sint32 *tscale);

static Sint32 sftim_GetTimeUfrm(SFD sfd, Sint32 *ncount, Sint32 *tscale);

static Sint32 sftim_GetTimeVsync(SFD sfd, Sint32 *ncount, Sint32 *tscale);

static Sint32 sftim_GetTimeNone(SFD sfd, Sint32 *ncount, Sint32 *tscale);

typedef void (*SFTIM_TC2TIME_FN)(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale);

/* frame rates x1000 by type (type 0 = unknown) */
const Sint32 SFTIM_prate[SFTIM_TC2TIME_NUM] = {
    1, 23976, 24000, 25000, 29970, 30000, 50000, 59940, 60000,
};

/* timecode converters by [type][drop] */
static const SFTIM_TC2TIME_FN sftim_tc2time[SFTIM_TC2TIME_NUM][2] = {
    {NULL, NULL},
    {sftim_Tc2Time23N, sftim_Tc2Time23D},
    {sftim_Tc2TimeN, sftim_Tc2TimeN},
    {sftim_Tc2TimeN, sftim_Tc2TimeN},
    {sftim_Tc2Time29N, sftim_Tc2Time29D},
    {sftim_Tc2TimeN, sftim_Tc2TimeN},
    {sftim_Tc2TimeN, sftim_Tc2TimeN},
    {sftim_Tc2Time59N, sftim_Tc2Time59D},
    {sftim_Tc2TimeN, sftim_Tc2TimeN},
};

Sint64 sftim_as_pts;
Sint32 sftim_a_sample;
Sint32 sftim_v_time;
Sint32 sftim_v_sample;

static void sftim_HnVbIn(SFD sfd);

static void sftim_CntupHnVbIn(SFD sfd);

static Bool sftim_IsTimeIncre(SFD sfd);

static Bool sftim_IsVbinStIncre(SFD sfd, SFTIM tim);

static void sftim_ResetVtimeTmr(SFD sfd, SFTIM tim);

static void sftim_GetVtimeTmr(SFD sfd, SFTIM tim, Sint32 *ncount, Sint32 *tscale);

static Bool sftim_IsAudioStagnant(SFD sfd);

static Sint32 sfdtim_GetTimeAfterSeek(SFD sfd, Sint32 *ncount, Sint32 *tscale);

static void sftim_UpdateTime(SFD sfd);

static void sftim_AddHnVbIn(SFD sfd, Sint32 ncount, Sint32 tscale);

static void sftim_AddExtClock(SFD sfd, Sint32 ncount, Sint32 tscale);

static void sftim_IsTakeOffExecTime(SFD sfd, Sint32 ftime, Sint32 tunit, Bool *isexec);

static void sftim_IsGrExecTime(SFD sfd, Bool *isexec, Float32 ft, Float32 ct);

/* Library timing work: vsync count 0 and the refresh rate x1000 passed to SFD_Init. */
void SFTIM_Init(SFTIM_LIB *lib, Sint32 vrate) {
    lib->vcnt = 0;
    lib->x04 = 0;
    lib->vrate = vrate;
}

/* Empty; called by the library finish (SFD_Finish) with the library timing work. */
void SFTIM_Finish(SFTIM_LIB *lib) {}

/* Per-handle timing work defaults: clock source table, unset start/end/video times, speed 1000,
 * frame decision history and the field-repeat table. */
void SFTIM_InitHn(SFD sfd, SFTIM tim) {
    Sint32 i;

    SFTIM_SetTimeFn(sfd, sftim_GetTimeNone, SFD_SYNCMODE_NONE);
    SFTIM_SetTimeFn(sfd, sftim_GetTimeVsync, SFD_SYNCMODE_VSYNC);
    SFTIM_SetTimeFn(sfd, NULL, SFD_SYNCMODE_AUDIO);
    SFTIM_SetTimeFn(sfd, sftim_GetTimeUfrm, SFD_SYNCMODE_UFRM);
    SFTIM_SetTimeFn(sfd, NULL, SFD_SYNCMODE_USRTIME);
    SFTIM_SetTimeFn(sfd, sftim_GetTimeExtClock, SFD_SYNCMODE_EXTCLOCK);
    tim->isskipfn = NULL;
    SFTIM_InitTcode(&tim->tc);
    SFTIM_InitTtu(&tim->ttu3, 0);
    SFTIM_InitTtu(&tim->ttu0, SFTIM_INTMAX);
    SFTIM_InitTtu(&tim->ttu1, -1);
    SFTIM_InitTtu(&tim->tot, -1);
    SFTIM_InitTtu(&tim->vstart, -1);
    SFTIM_InitTtu(&tim->vofst, SFTIM_INTMAX);
    tim->astart_smpl = 0;
    tim->astart_sfreq = 0;
    tim->pts_base = -1;
    tim->as_pts = -1;
    tim->x160 = 0;
    tim->ctime = 0;
    tim->ctime_idx = 0;
    for (i = 0; i < SFCON_QUE_NUM; i++) {
        tim->ctime_que[i] = 0;
    }
    tim->tot_sfreq = 1;
    tim->concat_smpl = 0;
    tim->que_wr = 0;
    tim->que_rd = 0;
    for (i = 0; i < SFCON_QUE_NUM; i++) {
        tim->tot_que[i] = 0;
    }
    tim->vterm = SFTIM_NONE;
    tim->vterm_unit = 1;
    tim->dec_ftime = SFTIM_NONE;
    tim->dec_ftunit = 1;
    tim->cur = -1;
    tim->cur_unit = 1;
    tim->itime = SFTIM_NONE;
    tim->itime_min = SFTIM_INTMAX;
    tim->itime_max = 0;
    tim->itime_low = SFTIM_INTMAX;
    tim->x2a4 = 0;
    tim->vsync = 0;
    tim->speed = 1000;
    tim->x2b0 = 0;
    tim->x2b4 = 0;
    tim->x2b8 = 1;
    tim->gr_cnt = 100;
    tim->gr_cntft = -1.0f;
    tim->gr_exec = 0;
    tim->gr_ft = -1.0f;
    tim->vcnt = -1;
    tim->chg_base = tim->vsync;
    tim->extfn = NULL;
    tim->ext_last = SFTIM_NONE;
    tim->ext_cnt = 0;
    tim->ext_unit = 1;
    tim->ext_wrap = -1;
    tim->ext_obj = NULL;
    tim->ptsm.x00 = NULL;
    tim->ptsm.x04 = 0;
    tim->ptsm.x08 = 0;
}

/* Time-with-timecode record: invalid, zero timecode, value `val`, unit 1. */
void SFTIM_InitTtu(SFTIM_TTU *ttu, Sint32 val) {
    ttu->valid = 0;
    SFTIM_InitTcode(&ttu->tc);
    ttu->val = val;
    ttu->unit = 1;
}

void SFTIM_InitTcode(SFTIM_TC *tc) {
    tc->type = 0;
    tc->drop = 0;
    tc->hour = 0;
    tc->min = 0;
    tc->sec = 0;
    tc->frm = 0;
    tc->frm2 = 0;
    tc->rptfld = 0;
    tc->field = 0;
}

/* track the input time and the min / max / smoothed-min interval between updates */
void SFTIM_UpdateItime(SFTIM tim, Sint32 t) {
    Sint32 d;
    Sint32 mn;
    Sint32 step;

    if (tim->itime == SFTIM_NONE) {
        tim->itime = t;
        return;
    }
    d = t - tim->itime;
    if (d == 0) {
        return;
    }
    tim->itime = t;
    tim->itime_max = (tim->itime_max > d) ? tim->itime_max : d;
    tim->itime_low = (tim->itime_low < d) ? tim->itime_low : d;
    mn = tim->itime_min;
    if (mn == SFTIM_INTMAX) {
        tim->itime_min = d;
        return;
    }
    if (mn <= d) {
        tim->itime_min = d;
        return;
    }
    step = (mn - d) / 8;
    if (step != 0) {
        tim->itime_min = mn - step;
        return;
    }
    tim->itime_min = d;
}

/* next input time boundary after t */
Sint32 SFTIM_GetNextItime(SFTIM tim, Sint32 t) {
    Sint32 itime;
    Sint32 mn;
    Sint32 mx;
    Sint32 ret;

    itime = tim->itime;
    mn = itime + tim->itime_min;
    mx = itime + tim->itime_max;
    if (t < mn) {
        ret = mn;
    } else if (t < mx) {
        ret = mx;
    } else {
        ret = SFTIM_INTMAX;
    }
    return ret;
}

/* Library vsync tick: counts vsyncs and, for every live handle, advances its vsync clocks and, with
 * SFD_COND_UPDATE_TIME_AUTO, samples the selected clock (SFD_COND_SYNCMODE) into cur/cur_unit
 * (recording chg_base when it moved) and sets chg_flg. */
void SFTIM_VbIn(void) {
    SFD *hn;
    Sint32 i;
    SFD sfd;

    SFTIM_LIBWK->vcnt++;
    hn = SFLIB_libwork.hn;
    for (i = 0; i < 8; i++) {
        sfd = hn[i];
        if (SFLIB_CheckHn(sfd) == -1) {
            continue;
        }
        sftim_HnVbIn(sfd);
    }
}

static void sftim_HnVbIn(SFD sfd) {
    sftim_CntupHnVbIn(sfd);
    if (SFSET_GetCond(sfd, SFD_COND_UPDATE_TIME_AUTO) == 1) {
        sftim_UpdateTime(sfd);
    }
}

/* Advances the vsync clocks. */
static void sftim_CntupHnVbIn(SFD sfd) {
    SFTIM tim = SFD_TIM(sfd);

    if (sftim_IsTimeIncre(sfd)) {
        tim->vsync += tim->speed;
    }
    if (sftim_IsVbinStIncre(sfd, tim)) {
        tim->vcnt += tim->speed;
    }
}

/* Playing, not paused and not in a buffering pause. */
static Bool sftim_IsTimeIncre(SFD sfd) {
    if (sfd->stat != SFD_STAT_PLAYING) {
        return FALSE;
    }
    if (sfd->pause_sw != 0) {
        return FALSE;
    }
    if (sfd->plyinf.bpa != 0) {
        return FALSE;
    }
    return TRUE;
}

/* The requested-start vsync counter runs while a start is requested. */
static Bool sftim_IsVbinStIncre(SFD sfd, SFTIM tim) {
    if (tim->vcnt == -1) {
        return FALSE;
    }
    if (sfd->req != SFD_REQ_START) {
        return FALSE;
    }
    return TRUE;
}

/* Restarts the timer that measures how long the player's time has not changed. */
static void sftim_ResetVtimeTmr(SFD sfd, SFTIM tim) {
    if (SFSET_GetCond(sfd, SFD_COND_UPDATE_TIME_AUTO) == 1) {
        tim->chg_base = tim->vsync;
    } else {
        tim->chg_base = tim->ext_cnt;
    }
}

/* How long the player's time has not changed. */
static void sftim_GetVtimeTmr(SFD sfd, SFTIM tim, Sint32 *ncount, Sint32 *tscale) {
    SFTIM_LIB *lib = SFTIM_LIBWK;

    if (SFSET_GetCond(sfd, SFD_COND_UPDATE_TIME_AUTO) == 1) {
        *ncount = tim->vsync - tim->chg_base;
        *tscale = lib->vrate;
    } else {
        *ncount = tim->ext_cnt - tim->chg_base;
        *tscale = tim->ext_unit;
    }
}

/* Report error 0xFF000222 if the clock has stopped advancing for too long. */
Bool SFTIM_IsStagnant(SFD sfd) {
    if (sftim_IsAudioStagnant(sfd)) {
        SFLIB_SetErr(sfd, 0xFF000222);
        return TRUE;
    }
    return FALSE;
}

/* The player's time has not changed for more than SFD_COND_STAGNANT_SEC seconds. */
static Bool sftim_IsAudioStagnant(SFD sfd) {
    Sint32 lim;
    Sint32 ncount;
    Sint32 tscale;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        return FALSE;
    }
    lim = SFSET_GetCond(sfd, SFD_COND_STAGNANT_SEC);
    if (lim == 0) {
        return FALSE;
    }
    sftim_GetVtimeTmr(sfd, SFD_TIM(sfd), &ncount, &tscale);
    if (ncount / tscale > lim) {
        return TRUE;
    }
    return FALSE;
}

/* audio start PTS (90 kHz) in audio samples; -1 while unknown */
Sint32 SFTIM_GetAudioStartSample(SFTIM tim, Sint32 sfreq) {
    Sint64 pts;
    Sint32 smpl;

    pts = tim->as_pts;
    if (pts < 0) {
        return -1;
    }
    smpl = (Sint32)(pts * sfreq / 90000);
    sftim_as_pts = pts;
    sftim_a_sample = smpl;
    return smpl;
}

/* video start (offset if known, else the start time) in audio samples; -1 while unknown */
Sint32 SFTIM_GetVideoStartSample(SFTIM tim, Sint32 sfreq, Sint32 *ofstflg) {
    SFTIM_TTU *vofst;
    SFTIM_TTU *vstart;
    Sint32 v;
    Sint32 unit;
    Sint32 smpl;

    vofst = &tim->vofst;
    vstart = &tim->vstart;
    *ofstflg = vofst->valid;
    if (*ofstflg != 0) {
        v = vofst->val;
        unit = vofst->unit;
    } else if (vstart->val >= 0) {
        v = vstart->val;
        unit = vstart->unit;
    } else {
        return -1;
    }
    smpl = UTY_MulDiv(v, sfreq, unit);
    sftim_v_time = v;
    sftim_v_sample = smpl;
    return smpl;
}

/* Records the audio start position (samples at sfreq) that SFTIM_GetTimeSub adds. */
void SFTIM_SetStartTime(SFTIM tim, Sint32 smpl, Sint32 sfreq) {
    tim->astart_smpl = smpl;
    tim->astart_sfreq = sfreq;
}

/* current time plus the start offset (audio start sample or the video start offset) */
Sint32 SFTIM_GetTimeSub(SFD sfd, Sint32 *ncount, Sint32 *tscale) {
    SFTIM tim;
    SFTIM_TTU *vofst;
    Sint32 ret;

    tim = SFD_TIM(sfd);
    vofst = &tim->vofst;
    ret = sfdtim_GetTimeAfterSeek(sfd, ncount, tscale);
    if (*tscale == 1) {
        return ret;
    }
    if (*tscale == tim->astart_sfreq) {
        *ncount += tim->astart_smpl;
    } else if (vofst->valid != 0) {
        *ncount += UTY_MulDiv(vofst->val, *tscale, vofst->unit);
    }
    return ret;
}

static Sint32 sfdtim_GetTimeAfterSeek(SFD sfd, Sint32 *ncount, Sint32 *tscale) {
    return SFTIM_GetTime(sfd, ncount, tscale);
}

/* The current player time (count/unit) as sampled at the last vsync. */
Sint32 SFTIM_GetTime(SFD sfd, Sint32 *ncount, Sint32 *tscale) {
    SFTIM_WORK *tim = SFD_TIM(sfd);

    *ncount = tim->cur;
    *tscale = tim->cur_unit;
    return 0;
}

/* Reads the selected clock source. */
Sint32 SFTIM_GetNowTime(SFD sfd, Sint32 *ncount, Sint32 *tscale) {
    Sint32 cs;
    SFTIM_FN fn;
    Sint32 ret;

    SFLIB_LockCs(&cs);
    fn = SFD_TIM(sfd)->timefn[SFSET_GetCond(sfd, SFD_COND_SYNCMODE)];
    if (fn == NULL) {
        fn = sftim_GetTimeNone;
    }
    ret = fn(sfd, ncount, tscale);
    SFLIB_UnlockCs(&cs);
    return ret;
}

/* No clock: -2/1 (every frame is due at once). */
static Sint32 sftim_GetTimeNone(SFD sfd, Sint32 *ncount, Sint32 *tscale) {
    if (!SFTIM_ChkRegularTime(sfd, ncount, tscale)) {
        return 0;
    }
    *ncount = -2;
    *tscale = 1;
    return 0;
}

/* Vsync clock source: vsyncs elapsed while playing (x speed) over the refresh rate x1000. */
static Sint32 sftim_GetTimeVsync(SFD sfd, Sint32 *ncount, Sint32 *tscale) {
    if (!SFTIM_ChkRegularTime(sfd, ncount, tscale)) {
        return 0;
    }
    *ncount = SFD_TIM(sfd)->vsync;
    *tscale = SFTIM_LIBWK->vrate;
    return 0;
}

/* Clock type 3 placeholder: no time. */
static Sint32 sftim_GetTimeUfrm(SFD sfd, Sint32 *ncount, Sint32 *tscale) {
    if (!SFTIM_ChkRegularTime(sfd, ncount, tscale)) {
        return 0;
    }
    return 0;
}

/* External clock source: accumulates the callback's count deltas (wrapping at ext_wrap) while the
 * clock runs; -2/1 without a callback. */
static Sint32 sftim_GetTimeExtClock(SFD sfd, Sint32 *ncount, Sint32 *tscale) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFTIM_FN fn;
    Sint32 cnt;
    Sint32 unit;
    Sint32 d;
    Sint32 ret;

    if (!SFTIM_ChkRegularTime(sfd, ncount, tscale)) {
        return 0;
    }
    fn = tim->extfn;
    if (fn == NULL) {
        *ncount = -2;
        *tscale = 1;
        return 0;
    }
    ret = fn(tim->ext_obj, &cnt, &unit);
    if (sftim_IsTimeIncre(sfd)) {
        if (tim->ext_last != SFTIM_NONE) {
            d = cnt - tim->ext_last;
            if (d < 0) {
                d = tim->ext_wrap + d;
                d++;
            }
            tim->ext_cnt += d;
        }
    }
    tim->ext_last = cnt;
    tim->ext_unit = unit;
    *ncount = tim->ext_cnt;
    *tscale = tim->ext_unit;
    return ret;
}

/* Accept PLAYING and PLAYEND, including their negative error states.
 * All other states report -1/1. */
Bool SFTIM_ChkRegularTime(SFD sfd, Sint32 *ncount, Sint32 *tscale) {
    Sint32 stat;

    stat = sfd->stat;
    if (stat != SFD_STAT_PLAYING && stat != -SFD_STAT_PLAYING && stat != SFD_STAT_PLAYEND &&
        stat != -SFD_STAT_PLAYEND) {
        *ncount = -1;
        *tscale = 1;
        return FALSE;
    }
    return TRUE;
}

/* Installs the user's frame-skip judgement callback. */
Sint32 SFD_SetUsrIsSkipFn(SFD sfd, SFTIM_ISSKIPFN fn) {
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000124);
    }
    SFD_TIM(sfd)->isskipfn = fn;
    return 0;
}

/* Compares two count/unit times (UTY_CmpTime: nonzero when a <= b). */
Sint32 SFD_CmpTime(Sint32 a, Sint32 aunit, Sint32 b, Sint32 bunit) {
    return UTY_CmpTime(a, aunit, b, bunit);
}

/* Installs a user clock callback and selects it. */
Sint32 SFD_SetUsrTimeFn(SFD sfd, SFTIM_FN fn) {
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000123);
    }
    SFTIM_SetTimeFn(sfd, fn, SFD_SYNCMODE_USRTIME);
    if (fn != NULL) {
        SFSET_SetCond(sfd, SFD_COND_SYNCMODE, SFD_SYNCMODE_USRTIME);
    }
    return 0;
}

/* Installs an external clock callback (with its wrap value) and selects it; a null callback goes
 * back to the vsync clock. */
Sint32 SFD_SetExtClockFn(SFD sfd, SFTIM_FN fn, Sint32 wrap, void *obj) {
    SFTIM tim;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000129);
    }
    tim = SFD_TIM(sfd);
    if (fn != NULL) {
        tim->extfn = fn;
        tim->ext_wrap = wrap;
        tim->ext_obj = obj;
        SFSET_SetCond(sfd, SFD_COND_SYNCMODE, SFD_SYNCMODE_EXTCLOCK);
        SFSET_SetCond(sfd, SFD_COND_UPDATE_TIME_AUTO, 0);
    } else {
        SFSET_SetCond(sfd, SFD_COND_UPDATE_TIME_AUTO, 1);
        SFSET_SetCond(sfd, SFD_COND_SYNCMODE, SFD_SYNCMODE_VSYNC);
        tim->ext_obj = obj;
        tim->ext_wrap = wrap;
        tim->extfn = NULL;
    }
    return 0;
}

/* Takes the time of the selected clock source over into cur/cur_unit. */
static void sftim_UpdateTime(SFD sfd) {
    SFTIM tim = SFD_TIM(sfd);
    Sint32 ncount;
    Sint32 tscale;

    SFTIM_GetNowTime(sfd, &ncount, &tscale);
    if (tim->cur != ncount || tim->cur_unit != tscale) {
        sftim_ResetVtimeTmr(sfd, tim);
        tim->cur = ncount;
        tim->cur_unit = tscale;
    }
    sfd->chg_flg = 1;
}

/* Installs a clock source (type 0 none, 1 vsync, 2 audio driver, 3 ufrm, 4 user, 5 external); the
 * ADXT driver installs sfadxt_GetTime as type 2. */
void SFTIM_SetTimeFn(SFD sfd, SFTIM_FN fn, Sint32 type) {
    SFD_TIM(sfd)->timefn[type] = fn;
}

/* Converts a GOP timecode (type = frame rate index, drop flag, h:m:s:f + field) into count/scale
 * with the converter table; error 0xFF000221 for an unknown rate. */
void SFTIM_Tc2Time(SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale) {
    SFTIM_TC2TIME_FN fn;
    Sint32 prate;

    prate = SFTIM_prate[tc->type];
    fn = sftim_tc2time[tc->type][tc->drop];
    if (fn == NULL) {
        SFLIB_SetErr(NULL, 0xFF000221);
        *ncount = 0;
        *tscale = 1;
        return;
    }
    fn(prate, tc, ncount, tscale);
}

/* Integer-rate non-drop timecode -> frames x1000 over prate. */
static void sftim_Tc2TimeN(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale) {
    *ncount = tc->min * 60 * prate + tc->hour * 3600 * prate + tc->sec * prate +
              (tc->frm + tc->frm2) * 1000 + tc->field * 500;
    *tscale = prate;
}

/* 23.976 non-drop timecode -> frames x1000 over prate. */
static void sftim_Tc2Time23N(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale) {
    sftim_Tc2TimeN(24000, tc, ncount, tscale);
    *tscale = prate;
}

/* 29.97 non-drop timecode -> frames x1000 over prate. */
static void sftim_Tc2Time29N(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale) {
    sftim_Tc2TimeN(30000, tc, ncount, tscale);
    *tscale = prate;
}

/* 59.94 non-drop timecode -> frames x1000 over prate. */
static void sftim_Tc2Time59N(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale) {
    sftim_Tc2TimeN(60000, tc, ncount, tscale);
    *tscale = prate;
}

/* 23.976 drop-frame timecode -> frame count x1000 over prate. */
static void sftim_Tc2Time23D(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale) {
    Sint32 f;

    f = tc->hour * 86292 + tc->min * 1438 + (tc->min / 10) * 2 + tc->sec * 24 +
        (tc->frm + tc->frm2);
    *ncount = f * 1000 + tc->field * 500;
    *tscale = prate;
}

/* 29.97 drop-frame timecode -> frame count x1000 (+500 per field) over prate. */
static void sftim_Tc2Time29D(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale) {
    Sint32 f;

    f = tc->hour * 107892 + tc->min * 1798 + (tc->min / 10) * 2 + tc->sec * 30 +
        (tc->frm + tc->frm2);
    *ncount = f * 1000 + tc->field * 500;
    *tscale = prate;
}

/* timecode -> time; drop frame: two frames dropped every minute except every tenth. */
static void sftim_Tc2Time59D(Sint32 prate, SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale) {
    Sint32 f;

    f = tc->hour * 215892 + tc->min * 3598 + (tc->min / 10) * 2 + tc->sec * 60 +
        (tc->frm + tc->frm2);
    *ncount = f * 1000 + tc->field * 500;
    *tscale = prate;
}

/* pause mode 2: advance the clocks by one video frame */
void SFTIM_Pause(SFD sfd, Sint32 sw) {
    Sint32 ncount;
    Sint32 tscale;

    switch (sw) {
    case 0:
    case 1:
        break;
    case 2:
        SFTIM_GetTimeOneFrmVideo(sfd, &ncount, &tscale);
        sftim_AddHnVbIn(sfd, ncount, tscale);
        sftim_AddExtClock(sfd, ncount, tscale);
        break;
    }
}

static void sftim_AddHnVbIn(SFD sfd, Sint32 ncount, Sint32 tscale) {
    SFTIM tim = SFD_TIM(sfd);
    Sint32 cs;
    Sint32 n;

    n = UTY_MulDiv(SFTIM_LIBWK->vrate, ncount, tscale);
    SFLIB_LockCs(&cs);
    tim->vsync += n;
    tim->vcnt += n;
    SFLIB_UnlockCs(&cs);
}

static void sftim_AddExtClock(SFD sfd, Sint32 ncount, Sint32 tscale) {
    SFTIM tim = SFD_TIM(sfd);
    Sint32 cs;
    Sint32 n;

    n = UTY_MulDiv(tim->ext_unit, ncount, tscale);
    SFLIB_LockCs(&cs);
    tim->ext_cnt += n;
    SFLIB_UnlockCs(&cs);
}

/* Duration of one video frame as count/scale (1000 / prate; 0/29970 when the rate is unknown). */
void SFTIM_GetTimeOneFrmVideo(SFD sfd, Sint32 *ncount, Sint32 *tscale) {
    Sint32 picrate;

    picrate = sfd->mvinf.picrate;
    if (picrate == 0) {
        *ncount = 0;
        *tscale = 29970;
        return;
    }
    *ncount = 1000;
    *tscale = SFTIM_prate[picrate];
}

/* The stream's frame rate x1000 (SFTIM_prate[picrate]), -1 when unknown yet. */
Sint32 SFD_GetFps(SFD sfd, Sint32 *fps) {
    *fps = -1;
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF00011B);
    }
    if (sfd->mvinf.picrate == 0) {
        return 0;
    }
    *fps = SFTIM_prate[sfd->mvinf.picrate];
    return 0;
}

/* The manual video output's GetRead passes the decoded frame information here.
 * A null frame pointer returns FALSE even with SFD_COND_IGNORE_TIME. */
Bool SFTIM_IsGetFrmTime(SFD sfd, SFD_VFRM_INF *inf) {
    if (inf == NULL) {
        return FALSE;
    }
    return SFTIM_IsGetFrmTimeTunit(sfd, inf->ftime, inf->tunit);
}

/* The force flag bypasses the timing checks and the decision history update. */
Bool SFTIM_IsGetFrmTimeTunit(SFD sfd, Sint32 ftime, Sint32 tunit) {
    Sint32 *cond = sfd->cond;
    Bool isexec;

    if (cond[SFD_COND_IGNORE_TIME] != 0) {
        return TRUE;
    }
    SFTIM_IsExecTime(sfd, ftime, tunit, &isexec, cond[SFD_COND_GETFRM_TIMING]);
    return isexec;
}

/* Sets *isexec when the frame is due. With a clock unit of 1, a count of -2 makes the frame due at
 * once, and otherwise the vsync counter decides. Other clock units add adj vsyncs to the time and
 * compare in 1/10000 s, either directly (SFD_SYNCMODE_VSYNC) or with a tolerance and the decision
 * history.
 * The player must be live. The adjusted clock needs a stable positive refresh rate from SFTIM_Init
 * and nonzero frame and clock time scales. The adjustment product and the adjusted count must fit
 * in Sint32. */
void SFTIM_IsExecTime(SFD sfd, Sint32 ftime, Sint32 tunit, Bool *isexec, Sint32 adj) {
    SFTIM_LIB *lib = SFTIM_LIBWK;
    Sint32 ncount;
    Sint32 tscale;
    Float32 ft;
    Float32 ct;

    SFTIM_GetTime(sfd, &ncount, &tscale);
    if (tscale == 1) {
        if (ncount == -2) {
            *isexec = TRUE;
        } else {
            sftim_IsTakeOffExecTime(sfd, ftime, tunit, isexec);
        }
        return;
    }
    ncount += tscale * adj / lib->vrate;
    ft = 10000.0f * ftime / tunit;
    ct = 10000.0f * ncount / tscale;
    if (sfd->cond[SFD_COND_SYNCMODE] != SFD_SYNCMODE_VSYNC) {
        sftim_IsGrExecTime(sfd, isexec, ft, ct);
    } else if (ft <= ct) {
        *isexec = TRUE;
    } else {
        *isexec = FALSE;
    }
}

/* Decides by the vsync counter; a negative counter makes the frame due at once and restarts it. */
static void sftim_IsTakeOffExecTime(SFD sfd, Sint32 ftime, Sint32 tunit, Bool *isexec) {
    SFTIM tim = SFD_TIM(sfd);
    Sint32 cnt;

    if (tim->vcnt < 0) {
        tim->vcnt = 0;
        *isexec = TRUE;
        return;
    }
    cnt = tim->vcnt;
    if (UTY_CmpTime(ftime, tunit, cnt, SFTIM_LIBWK->vrate) != 0) {
        *isexec = TRUE;
    } else {
        *isexec = FALSE;
    }
}

/* Decides with SFD_COND_TIME_TOLERANCE; inside of it the history of the last decisions counts. */
static void sftim_IsGrExecTime(SFD sfd, Bool *isexec, Float32 ft, Float32 ct) {
    SFTIM tim = SFD_TIM(sfd);
    Float32 tol = sfd->cond[SFD_COND_TIME_TOLERANCE];
    Sint32 lim;

    if (ct + tol < ft) {
        *isexec = FALSE;
        return;
    }
    if (ct - tol >= ft) {
        *isexec = TRUE;
        if (tim->gr_ft != ft && tim->gr_cntft != ft) {
            tim->gr_cntft = ft;
            tim->gr_cnt++;
        }
        return;
    }
    /* 24 or 23.976 pictures per second on a 59.94 Hz display at normal speed */
    lim = (SFTIM_LIBWK->vrate == 59940 && sfd->mvinf.picrate <= 2 && tim->speed == 1000) ? 1 : 0;
    if (tim->gr_cnt <= lim) {
        *isexec = tim->gr_exec;
    } else if (ct < ft) {
        *isexec = FALSE;
    } else {
        *isexec = TRUE;
    }
    tim->gr_cnt = 0;
    tim->gr_exec = *isexec;
    tim->gr_ft = ft;
}

/* the clock passed the video end time (plus two 59.94 Hz frames) */
Bool SFTIM_IsVideoTerm(SFD sfd) {
    SFTIM tim = SFD_TIM(sfd);
    Sint32 vterm = tim->vterm;
    Sint32 unit = tim->vterm_unit;
    Sint32 ncount;
    Sint32 tscale;

    if (sfd->plyinf.ndecpic == 0) {
        return TRUE;
    }
    if (vterm == SFTIM_NONE) {
        return FALSE;
    }
    SFTIM_GetTime(sfd, &ncount, &tscale);
    vterm += unit * 2000 / 59940;
    return UTY_CmpTime(vterm, unit, ncount, tscale) != 0;
}

/* Sets the speed; the vsync clocks advance by `speed` per vsync instead of 1000. */
void SFTIM_SetSpeed(SFD sfd, Sint32 speed) {
    SFD_TIM(sfd)->speed = speed;
}

/* Playback speed in 1/1000 (1000 = normal). */
Sint32 SFTIM_GetSpeed(SFD sfd) {
    return SFD_TIM(sfd)->speed;
}
