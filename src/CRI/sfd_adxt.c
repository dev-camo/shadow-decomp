/* CRI Sofdec (sfd_adxt.c): the driver for ADX sound (SFD_tr_ad_adxt). It brings the stream to an
 * ADXT handle through a ring buffer, skips silence and headers that the multiplexer has put in, and
 * starts the sound together with the video. The playback time of the sound is the clock of the
 * movie.
 *
 * The name of sfadxt_UpdateFlowCnt is inferred; it is the one that the decompilation of Mortal
 * Kombat: Deception uses. */
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "CRI/adx_t.h"
#include "CRI/cri_xpt.h"
#include "CRI/sfd.h"
#include "CRI/sfd_tst.h"
#include "CRI/uty.h"

#define SFADXT_WK(sfd) ((SFADXT_WORK *)(sfd)->tr[SFADXT_TR].hn)
#define SFADXT_TST(sfd) (&SFD_TIM(sfd)->tst)

/* A frame of ADX data: 32 samples in 18 bytes for each channel */
#define SFADXT_FRMSIZ 18
#define SFADXT_FRMSMPL 32
#define SFADXT_BYTE_TO_FRM(nbyte, nch) ((nbyte) / ((nch) * SFADXT_FRMSIZ))
#define SFADXT_FRM_TO_BYTE(nfrm, nch) ((nfrm) * (nch) * SFADXT_FRMSIZ)

#define SFADXT_HDRSIZ_MIN 0x120 /* bytes that sfadxt_ExcludeHdr needs */
#define SFADXT_COPYSIZ_MAX 0x19000

/* From this version on the multiplexer adds neither silence nor other data to the sound. */
#define SFADXT_MUXVER_PLAIN 108

Sint32 sfadxt_stat = 0;
static SFADXT_PARA sfadxt_para;
static Sint32 sfadxt_adxterr = 0;

static Sint32 SFADXT_Init(void);
static Sint32 SFADXT_Finish(void);
static Sint32 SFADXT_ExecServer(SFD sfd);
static Sint32 SFADXT_Create(SFD sfd);
static Sint32 SFADXT_Destroy(SFD sfd);
static Sint32 SFADXT_Standby(void);
static Sint32 SFADXT_Start(SFD sfd);
static Sint32 SFADXT_Stop(SFD sfd);
static Sint32 SFADXT_Pause(SFD sfd, Sint32 sw);
static Sint32 SFADXT_GetWrite(SFD sfd);
static Sint32 SFADXT_AddWrite(SFD sfd);
static Sint32 SFADXT_GetRead(SFD sfd);
static Sint32 SFADXT_AddRead(SFD sfd);
static Sint32 SFADXT_Seek(SFD sfd);

const SFD_TR_IF SFD_tr_ad_adxt = {{
    SFADXT_Init,
    SFADXT_Finish,
    SFADXT_ExecServer,
    SFADXT_Create,
    SFADXT_Destroy,
    SFADXT_Standby,
    SFADXT_Start,
    SFADXT_Stop,
    SFADXT_Pause,
    SFADXT_GetWrite,
    SFADXT_AddWrite,
    SFADXT_GetRead,
    SFADXT_AddRead,
    SFADXT_Seek,
}};

static const Uint8 sfadxt_silence[SFADXT_FRMSIZ] = {0};

static void sfadxt_HeadDecCallBack(SFD sfd);
static Sint32 sfadxt_ExecServerSub(SFD sfd);
static Sint32 sfadxt_SupplyData(SFD sfd, Sint32 *len);
static void sfadxt_GetFreeChunk(SJ sj, Sint32 nbyte, SJCK *ck);
static void sfadxt_PutDataChunk(SJ sj, Sint32 nbyte, SJCK *ck);
static void sfadxt_CopyData(SFD sfd, Sint8 *data, Sint32 len, Sint32 *nbyte);
static void sfadxt_AdjustSync(SFD sfd, Sint8 *data, Sint32 len, Sint32 *nbyte);
static Sint32 sfadxt_AdjDiscard(Sint8 *data, Sint32 len, Sint32 *endflg);
static Sint32 sfadxt_InsertSilence(SFD sfd, Sint32 nch, Sint32 nsmpl);
static void sfadxt_ExcludeHdr(SFD sfd, Sint8 *data, Sint32 len, Sint32 *nbyte);
static Sint8 *sfadxt_SearchAlign(SFD sfd, Sint8 *data, Sint32 len);
static void sfadxt_ExcludeSilence(SFD sfd, Sint8 *data, Sint32 len, Sint32 *nbyte);
static Sint32 sfadxt_GetNchSfreq(SFD sfd, Sint32 *nch, Sint32 *sfreq);
static void sfadxt_ChkPrepFlg(SFD sfd);
static Bool sfadxt_IsPrepEnd(SFD sfd);
static void sfadxt_ChkTermFlg(SFD sfd, Sint32 len);
static Sint32 sfadxt_RingGetRead(SFD sfd, Sint8 **data, Sint32 *len);
static Sint32 sfadxt_RingAddRead(SFD sfd, Sint32 nbyte);
static void sfadxt_UpdateFlowCnt(SFD sfd);
static Sint32 sfadxt_GetTermSrc(SFD sfd);
static Sint32 sfadxt_GetTermDst(SFD sfd);
static void sfadxt_SetTermDst(SFD sfd, Sint32 flg);
static void sfadxt_SetAdxtHd(SFD sfd);
static Bool sfadxt_IsEndDecinfo(ADXT adxt);
static void sfadxt_SetSvrFreq(SFD sfd);
static Sint32 sfadxt_InitInf(SFD sfd, SFADXT_WORK *wk);
static ADXT sfadxt_CreateEx(SFADXT_PARA *para);
static ADXT sfadxt_RestoreAdxtHn(void);
static void sfadxt_SetTimeFn(SFD sfd);
static Sint32 sfadxt_GetTime(SFD sfd, Sint32 *ncount, Sint32 *tscale);
static void sfadxt_GetTimeTst(SFTST tst, ADXT adxt, Sint32 *ncount, Sint32 *tscale);
static Sint32 sfadxt_DestroySub(ADXT adxt);
static Sint32 sfadxt_SaveAdxtHn(ADXT adxt);
static void sfadxt_WaitStart(SFD sfd, Sint32 sw);
static void sfadxt_DoPause(SFD sfd, Sint32 sw);
static void sfadxt_WtPause(ADXT adxt, SFTST tst, Sint32 sw);
static void sfadxt_GetTimeOneFrmAudio(SFD sfd, Sint32 *nsmpl, Sint32 sfreq);
static SFSEE_AHDR *sfadxt_GetHd(SFD sfd);

static void SFADXT_SetOutPan(SFD sfd, Sint32 ch, Sint32 pan) {
    ADXT_SetOutPan(SFADXT_WK(sfd)->adxt, ch, pan);
}

static Sint32 SFADXT_GetOutPan(SFD sfd, Sint32 ch) {
    return ADXT_GetOutPan(SFADXT_WK(sfd)->adxt, ch);
}

/* In tenths of a decibel. */
static void SFADXT_SetOutVol(SFD sfd, Sint32 vol) {
    ADXT_SetOutVol(SFADXT_WK(sfd)->adxt, vol);
}

static Sint32 SFADXT_GetOutVol(SFD sfd) {
    return ADXT_GetOutVol(SFADXT_WK(sfd)->adxt);
}

/* Changes the pitch with the speed (1000 is the normal one). An octave has 1200 cents, so it is
 * 1200 * log2(speed / 1000) cents. ADXT_SetTranspose does nothing on the GameCube. */
static void SFADXT_SetSpeed(SFD sfd, Sint32 speed) {
    ADXT adxt;
    Float32 logspeed;
    Float32 cent;
    Sint32 transps;
    Sint32 detune;

    adxt = SFADXT_WK(sfd)->adxt;
    if (adxt == NULL) {
        return;
    }
    if (speed == 1000) {
        transps = 0;
        detune = 0;
    } else {
        logspeed = log((Float32)speed);
        cent = 1731.234f * (logspeed - 6.9077554f);
        transps = (Sint32)(0.01f * cent);
        detune = (Sint32)cent - transps * 100;
    }
    ADXT_SetTranspose(adxt, transps, detune);
}

/* Buffers for the next handle. */
void SFD_SetAdxtPara(SFADXT_PARA *para) {
    sfadxt_para.bsize = para->bsize;
    sfadxt_para.xsize = para->xsize;
    sfadxt_para.buf = (void *)(((Uint32)para->buf + 31) & ~31);
    sfadxt_para.maxnch = para->maxnch;
    sfadxt_para.maxsfreq = para->maxsfreq;
    sfadxt_para.worksize = para->worksize;
    sfadxt_para.work = (void *)(((Uint32)para->work + 31) & ~31);
}

static Sint32 SFADXT_Init(void) {
    ADXT_Init();
    SFA_Init();
    UTY_MemsetDword(&sfadxt_para, 0, sizeof(sfadxt_para) / 4);
    return 0;
}

static Sint32 SFADXT_Finish(void) {
    SFA_Finish();
    ADXT_Finish();
    return 0;
}

/* Tells the driver for the video how long the sound of each file is, when several files are played
 * as one movie. (PS2 0x1A46E8) */
static void sfadxt_HeadDecCallBack(SFD sfd) {
    SFTIM_WORK *tim;
    ADXT adxt;
    Sint32 nsmpl;
    Sint32 sfreq;

    tim = SFD_TIM(sfd);
    adxt = SFADXT_WK(sfd)->adxt;
    if (tim->que_wr == tim->que_rd) {
        nsmpl = ADXT_GetNumSmpl(adxt);
        sfreq = ADXT_GetSfreq(adxt);
        if (nsmpl > 0 && sfreq > 0) {
            SFCON_WriteTotSmplQue(sfd, nsmpl, sfreq);
        }
    }
}

static Sint32 SFADXT_ExecServer(SFD sfd) {
    return sfadxt_ExecServerSub(sfd);
}

static Sint32 sfadxt_ExecServerSub(SFD sfd) {
    Sint32 err;
    Sint32 len;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        return 0;
    }
    if (sfadxt_GetTermDst(sfd) == 1) {
        return 0;
    }
    err = sfadxt_SupplyData(sfd, &len);
    sfadxt_ChkPrepFlg(sfd);
    sfadxt_ChkTermFlg(sfd, len);
    sfadxt_SetAdxtHd(sfd);
    sfadxt_SetSvrFreq(sfd);
    sfadxt_HeadDecCallBack(sfd);
    return err;
}

/* Hands the next data of the input buffer to the function for the current step (SFADXT_WORK.func):
 * sfadxt_CopyData; behind SFADXT_Seek first sfadxt_ExcludeSilence, _ExcludeHdr and _AdjustSync.
 * (PS2 0x1A4838)
 *
 * Matching workaround: the two checks assign inside the condition, like some in adx_tlk.c and
 * ax_rna.c. All others in the Sofdec library assign first and then test. With that form
 * sfadxt_ExecServerSub, which this function is expanded into, keeps sfd in r29 instead of r31 (62
 * words differ). Two variables for the results, a plain return 0, nested ifs as in the PlayStation
 * 2 release and err set to 0 first do not match either. To be looked at again when a form of the
 * functions around it is found that does without. */
static Sint32 sfadxt_SupplyData(SFD sfd, Sint32 *len) {
    SFADXT_WORK *wk;
    Sint8 *data;
    Sint32 datalen;
    Sint32 nbyte;
    Sint32 err;

    *len = 0;
    wk = SFADXT_WK(sfd);
    if ((err = sfadxt_RingGetRead(sfd, &data, &datalen)) != 0) {
        return err;
    }
    *len = datalen;
    wk->func(sfd, data, datalen, &nbyte);
    if ((err = sfadxt_RingAddRead(sfd, nbyte)) != 0) {
        return err;
    }
    sfadxt_UpdateFlowCnt(sfd);
    return err;
}

/* (PS2 0x1A48C8) */
static void sfadxt_GetFreeChunk(SJ sj, Sint32 nbyte, SJCK *ck) {
    SJ_GetChunk(sj, SJ_LIN_FREE, nbyte, ck);
}

/* Puts the first nbyte bytes of the chunk back as data, the rest as free room. (PS2 0x1A48F8) */
static void sfadxt_PutDataChunk(SJ sj, Sint32 nbyte, SJCK *ck) {
    SJCK ck2;

    if (nbyte == 0) {
        SJ_UngetChunk(sj, SJ_LIN_FREE, ck);
        return;
    }
    SJ_SplitChunk(ck, nbyte, ck, &ck2);
    SJ_PutChunk(sj, SJ_LIN_DATA, ck);
    SJ_UngetChunk(sj, SJ_LIN_FREE, &ck2);
}

/* Copies the data into the joint of the ADXT handle. */
static void sfadxt_CopyData(SFD sfd, Sint8 *data, Sint32 len, Sint32 *nbyte) {
    SFADXT_WORK *wk;
    SJ sj;
    SJCK ck;
    Sint8 *buf;
    Sint32 n;

    wk = SFADXT_WK(sfd);
    sj = wk->sj;
    sfadxt_GetFreeChunk(sj, wk->para.bsize, &ck);
    buf = ck.data;
    n = (len < ck.len) ? len : ck.len;
    n = (n < SFADXT_COPYSIZ_MAX) ? n : SFADXT_COPYSIZ_MAX;
    MEM_Copy(buf, data, n);
    sfadxt_PutDataChunk(sj, n, &ck);
    wk->totbyte += n;
    *nbyte = n;
}

/* Lets the sound start together with the first picture: discards the samples in front of it, or
 * inserts silence when the picture comes first. */
static void sfadxt_AdjustSync(SFD sfd, Sint8 *data, Sint32 len, Sint32 *nbyte) {
    SFADXT_WORK *wk;
    SFTIM tim;
    Sint32 vstart;
    Sint32 astart;
    Sint32 sfreq;
    Sint32 ecsiz;
    Sint32 vflg;
    Sint32 diff;
    Sint32 skip;
    Sint32 skipbyte;
    Sint32 nch;
    Sint32 endflg;
    Sint32 n;
    Sint32 nsmpl;
    Sint32 ins;

    *nbyte = 0;
    tim = SFD_TIM(sfd);
    wk = SFADXT_WK(sfd);
    if (sfadxt_GetNchSfreq(sfd, &nch, &sfreq) != 0) {
        wk->func = sfadxt_CopyData;
        return;
    }
    astart = SFTIM_GetAudioStartSample(tim, sfreq);
    if (astart < 0) {
        return;
    }
    if (SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) == 0) {
        SFTIM_SetStartTime(tim, astart, sfreq);
        wk->func = sfadxt_CopyData;
        return;
    }
    vstart = SFTIM_GetVideoStartSample(tim, sfreq, &vflg);
    if (vstart < 0) {
        return;
    }
    SFTIM_SetStartTime(tim, vstart, sfreq);
    skip = 0;
    diff = (vstart - astart) - wk->smplofst;
    if (diff >= 0) {
        skipbyte = SFADXT_FRM_TO_BYTE(diff / SFADXT_FRMSMPL, nch);
        endflg = 0;
        if (skipbyte > 0) {
            n = SFADXT_FRM_TO_BYTE(SFADXT_BYTE_TO_FRM(len, nch), nch);
            n = (n < skipbyte) ? n : skipbyte;
            skip = sfadxt_AdjDiscard(data, n, &endflg);
            wk->smplofst += SFADXT_BYTE_TO_FRM(skip, nch) * SFADXT_FRMSMPL;
            skipbyte -= n;
        }
        if (skipbyte <= 0 && vflg != 0) {
            wk->func = sfadxt_CopyData;
            endflg = ADXT_IsEndcode(data, len, &ecsiz);
        }
        if (endflg != 0) {
            SFSET_SetCond(sfd, SFD_COND_AUDIO_ON, 0);
        }
    } else {
        if (vflg != 0) {
            nsmpl = (-diff) / SFADXT_FRMSMPL * SFADXT_FRMSMPL;
            if (nsmpl > 0) {
                ins = sfadxt_InsertSilence(sfd, nch, nsmpl);
                nsmpl -= ins;
                wk->smplofst -= ins;
            }
            if (nsmpl <= 0) {
                wk->func = sfadxt_CopyData;
            }
        }
    }
    *nbyte = skip;
    sfd->plyinf.audio.discarded += skip;
}

/* Returns the number of bytes up to an end code, or len. (PS2 0x1A4CA0) */
static Sint32 sfadxt_AdjDiscard(Sint8 *data, Sint32 len, Sint32 *endflg) {
    Sint8 *p;
    Sint32 ofst;
    Sint32 ecsiz;

    *endflg = 0;
    p = data;
    for (ofst = 0; ofst < len; ofst += SFADXT_FRMSIZ) {
        if (ADXT_IsEndcode(p, SFADXT_FRMSIZ, &ecsiz)) {
            *endflg = 1;
            break;
        }
        p += SFADXT_FRMSIZ;
    }
    return ofst;
}

/* (PS2 0x1A4D28) */
static Sint32 sfadxt_InsertSilence(SFD sfd, Sint32 nch, Sint32 nsmpl) {
    return ADXT_InsertSilence(SFADXT_WK(sfd)->adxt, nch, nsmpl);
}

/* Skips the header of the ADX data. SFADXT_Seek has already given one to the decoder. */
static void sfadxt_ExcludeHdr(SFD sfd, Sint8 *data, Sint32 len, Sint32 *nbyte) {
    SFADXT_WORK *wk;
    Sint32 skip;
    Sint32 hdrsiz;

    *nbyte = 0;
    wk = SFADXT_WK(sfd);
    if (len < SFADXT_HDRSIZ_MIN) {
        return;
    }
    if (ADXT_IsHeader(data, len, &hdrsiz)) {
        skip = hdrsiz;
    } else if (SFHDS_GetMuxVerNum(sfd) >= SFADXT_MUXVER_PLAIN) {
        skip = 0;
    } else {
        skip = sfadxt_SearchAlign(sfd, data, len) - data;
    }
    wk->func = sfadxt_AdjustSync;
    *nbyte = skip;
    sfd->plyinf.audio.discarded += skip;
}

/* Finds out where a frame begins in data that start anywhere in the sound of two channels. The
 * first bit of a frame is 0 and that of an end code 1. The function tries all even offsets in two
 * frames and takes the first one with which all frames begin with a 0. If there is none, it takes
 * the one with which an end code comes last. (PS2 0x1A4E08) */
static Sint8 *sfadxt_SearchAlign(SFD sfd, Sint8 *data, Sint32 len) {
    Sint8 *top;
    Sint8 *frm;
    Sint8 *end;
    Sint8 *top_end;
    Sint8 *frm_end;
    Bool hit;
    Sint8 *limit;
    Sint32 ecsiz;

    hit = FALSE;
    frm_end = NULL;
    end = data + len;
    top_end = NULL;
    limit = data + SFADXT_FRMSIZ * 2;
    for (top = data; top < limit; top += 2) {
        hit = FALSE;
        for (frm = top; frm < end; frm += SFADXT_FRMSIZ) {
            if (*frm < 0) {
                hit = TRUE;
                if (ADXT_IsEndcode(frm, SFADXT_FRMSIZ, &ecsiz) && frm_end < frm) {
                    frm_end = frm;
                    top_end = top;
                }
                break;
            }
        }
        if (!hit) {
            break;
        }
    }
    if (hit) {
        if (top_end == NULL) {
            SFLIB_SetErr(sfd, 0xFF000C0A);
            return data;
        }
        top = top_end;
    }
    return top;
}

/* Skips the frames of zeros that old versions of the multiplexer put in front of the sound. */
static void sfadxt_ExcludeSilence(SFD sfd, Sint8 *data, Sint32 len, Sint32 *nbyte) {
    SFADXT_WORK *wk;
    Sint32 skip;
    Sint32 nch;
    Sint32 sfreq;
    Sint8 *p;

    *nbyte = 0;
    wk = SFADXT_WK(sfd);
    if (SFHDS_GetMuxVerNum(sfd) >= SFADXT_MUXVER_PLAIN) {
        wk->func = sfadxt_ExcludeHdr;
        return;
    }
    p = data;
    for (skip = 0; skip < len - SFADXT_FRMSIZ; skip += SFADXT_FRMSIZ) {
        if (memcmp(p, sfadxt_silence, SFADXT_FRMSIZ) != 0) {
            wk->func = sfadxt_ExcludeHdr;
            break;
        }
        p += SFADXT_FRMSIZ;
    }
    *nbyte = skip;
    sfd->plyinf.audio.discarded += skip;
    if (sfadxt_GetNchSfreq(sfd, &nch, &sfreq) != 0) {
        return;
    }
    wk->smplofst += SFADXT_BYTE_TO_FRM(skip, nch) * SFADXT_FRMSMPL;
}

/* (PS2 0x1A5040) */
static Sint32 sfadxt_GetNchSfreq(SFD sfd, Sint32 *nch, Sint32 *sfreq) {
    SFSEE_AHDR *hd;

    hd = sfadxt_GetHd(sfd);
    if (hd == NULL) {
        return -1;
    }
    *nch = hd->nch;
    *sfreq = hd->sfreq;
    return 0;
}

/* The preparation ends when the ADXT handle is ready to play. (PS2 0x1A5090) */
static void sfadxt_ChkPrepFlg(SFD sfd) {
    SFD_TR *tr;
    Sint32 bufin;
    Sint32 bufout;

    tr = &sfd->tr[SFADXT_TR];
    bufout = tr->bufout[0];
    bufin = tr->bufin;
    if (SFBUF_GetPrepFlg(sfd, bufout) != 1 && SFBUF_GetPrepFlg(sfd, bufin) == 1 &&
        sfadxt_IsPrepEnd(sfd)) {
        SFBUF_SetPrepFlg(sfd, bufout, 1);
    }
}

/* (PS2 0x1A5138) */
static Bool sfadxt_IsPrepEnd(SFD sfd) {
    return (ADXT_GetStat(SFADXT_WK(sfd)->adxt) == ADXT_STAT_PLAYING) ? TRUE : FALSE;
}

/* The sound is over when the ADXT handle has played everything or has an error. SFD_COND_ADXT_ERR
 * selects whether its errors are reported. (PS2 0x1A5160) */
static void sfadxt_ChkTermFlg(SFD sfd, Sint32 len) {
    SFADXT_WORK *wk;
    ADXT adxt;
    Sint32 stat;
    Sint32 err;
    SFTST tst;

    wk = SFADXT_WK(sfd);
    tst = SFADXT_TST(sfd);
    adxt = wk->adxt;
    stat = ADXT_GetStat(adxt);
    err = ADXT_GetErrCode(adxt);
    if (err != 0) {
        sfadxt_adxterr = err;
    }
    if (SFSET_GetCond(sfd, SFD_COND_ADXT_ERR) == 0) {
        err = 0;
    }
    switch (err) {
    case 0:
        break;
    case ADXT_ERR_SHRTBUF:
        SFLIB_SetErr(sfd, 0xFF000C08);
        break;
    case ADXT_ERR_SNDBLK:
        SFLIB_SetErr(sfd, 0xFF000C09);
        break;
    default:
        SFLIB_SetErr(sfd, 0xFF000C07);
        break;
    }
    if (stat == ADXT_STAT_DECEND || stat == ADXT_STAT_PLAYEND) {
        SFTST_SetAdjFlg(tst, 0);
    }
    if (stat == ADXT_STAT_PLAYEND || err != 0) {
        sfadxt_SetTermDst(sfd, 1);
    }
    if (sfadxt_GetTermSrc(sfd) == 1 && len == 0) {
        ADXT_TermSupply(adxt);
        if (wk->totbyte == 0) {
            sfadxt_SetTermDst(sfd, 1);
        }
    }
}

/* (PS2 0x1A5300) */
static Sint32 sfadxt_RingGetRead(SFD sfd, Sint8 **data, Sint32 *len) {
    SFBUF_RINF inf;
    Sint32 err;

    err = SFBUF_RingGetRead(sfd, sfd->tr[SFADXT_TR].bufin, &inf);
    *data = inf.ck1.data;
    *len = inf.ck1.len;
    return err;
}

/* (PS2 0x1A5348) */
static Sint32 sfadxt_RingAddRead(SFD sfd, Sint32 nbyte) {
    Sint32 err;
    Sint32 ret;

    err = SFBUF_RingAddRead(sfd, sfd->tr[SFADXT_TR].bufin, nbyte);
    ret = 0;
    if (err != 0) {
        ret = err;
    }
    return ret;
}

/* The bytes that went into and out of the input buffer and the joint of the ADXT handle.
 * (PS2 0x1A5368) */
static void sfadxt_UpdateFlowCnt(SFD sfd) {
    SFD_TR *tr;
    SFADXT_WORK *wk;
    SJ sj;
    Sint32 wcnt;
    Sint32 rcnt;

    tr = &sfd->tr[SFADXT_TR];
    wk = tr->hn;
    SFBUF_RingGetSj(sfd, tr->bufin, &sj);
    if (sj == NULL) {
        return;
    }
    SFBUF_GetFlowCnt(sj, &wcnt, &rcnt);
    sfd->plyinf.audio.supplied = SFBUF_UpdateFlowCnt(sfd->plyinf.audio.supplied, wcnt);
    sfd->plyinf.audio.consumed = SFBUF_UpdateFlowCnt(sfd->plyinf.audio.consumed, rcnt);
    SFBUF_GetFlowCnt(wk->sj, &wcnt, &rcnt);
    sfd->plyinf.adxtin.supplied = SFBUF_UpdateFlowCnt(sfd->plyinf.adxtin.supplied, wcnt);
    sfd->plyinf.adxtin.consumed = SFBUF_UpdateFlowCnt(sfd->plyinf.adxtin.consumed, rcnt);
}

/* (PS2 0x1A5410) */
static Sint32 sfadxt_GetTermSrc(SFD sfd) {
    return SFBUF_GetTermFlg(sfd, sfd->tr[SFADXT_TR].bufin);
}

/* (PS2 0x1A5428) */
static Sint32 sfadxt_GetTermDst(SFD sfd) {
    return SFBUF_GetTermFlg(sfd, sfd->tr[SFADXT_TR].bufout[0]);
}

/* (PS2 0x1A5440) */
static void sfadxt_SetTermDst(SFD sfd, Sint32 flg) {
    SFBUF_SetTermFlg(sfd, sfd->tr[SFADXT_TR].bufout[0], flg);
}

/* Enters the values of the header, once the ADXT handle has read it. (PS2 0x1A5460) */
static void sfadxt_SetAdxtHd(SFD sfd) {
    SFSEE_AHDR *hd;
    ADXT adxt;

    hd = sfadxt_GetHd(sfd);
    if (hd == NULL || hd->analyzed != 0) {
        return;
    }
    adxt = SFADXT_WK(sfd)->adxt;
    if (sfadxt_IsEndDecinfo(adxt)) {
        hd->sfreq = ADXT_GetSfreq(adxt);
        hd->nsmpl = ADXT_GetNumSmpl(adxt);
        hd->nch = ADXT_GetNumChan(adxt);
        hd->byterate = hd->sfreq * hd->nch * 9 / 16;
        hd->fixflg = 1;
        hd->analyzed = 1;
    }
}

/* (PS2 0x1A5518) */
static Bool sfadxt_IsEndDecinfo(ADXT adxt) {
    Sint32 stat;

    stat = ADXT_GetStat(adxt);
    if (stat == ADXT_STAT_STOP || stat == ADXT_STAT_DECINFO) {
        return FALSE;
    }
    return TRUE;
}

/* The user can change how often the server is called (SFD_COND_SVRFREQ). (PS2 0x1A5540) */
static void sfadxt_SetSvrFreq(SFD sfd) {
    SFADXT_WORK *wk;
    ADXT adxt;
    Sint32 svrfreq;

    wk = SFADXT_WK(sfd);
    adxt = wk->adxt;
    svrfreq = SFSET_GetCond(sfd, SFD_COND_SVRFREQ);
    if (wk->svrfreq != svrfreq) {
        wk->svrfreq = svrfreq;
        ADXT_SetSvrFreq(adxt, svrfreq);
    }
}

static Sint32 SFADXT_Create(SFD sfd) {
    SFADXT_WORK *wk;
    SFADXT_PARA *para;
    ADXT adxt;
    SJ sj;
    SFAOAP *aoap;
    Sint32 err;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        return 0;
    }
    wk = sfd->tr[SFADXT_TR].hn = &sfd->adxt;
    para = &wk->para;
    err = sfadxt_InitInf(sfd, wk);
    if (err != 0) {
        return err;
    }
    adxt = sfadxt_CreateEx(para);
    if (adxt == NULL) {
        return SFLIB_SetErr(NULL, 0xFF000C04);
    }
    sj = SJRBF_Create(para->buf, para->bsize, para->xsize);
    if (sj == NULL) {
        return SFLIB_SetErr(NULL, 0xFF000C05);
    }
    wk->adxt = adxt;
    wk->sj = sj;
    aoap = &sfd->aoap;
    sfd->tr[SFAOAP_TR].hn = aoap;
    aoap->rna = adxt->rna;
    aoap->SetOutPan = SFADXT_SetOutPan;
    aoap->GetOutPan = SFADXT_GetOutPan;
    aoap->SetOutVol = SFADXT_SetOutVol;
    aoap->GetOutVol = SFADXT_GetOutVol;
    aoap->SetSpeed = SFADXT_SetSpeed;
    ADXT_StartSj(adxt, sj);
    sfadxt_WaitStart(sfd, 1);
    sfadxt_SetTimeFn(sfd);
    return 0;
}

/* The conditions 0x3D to 0x42 and 0x48 are the settings of the time stabiliser, in
 * microseconds. */
static Sint32 sfadxt_InitInf(SFD sfd, SFADXT_WORK *wk) {
    SFTST tst;
    SFTST_TIME tolerance;
    SFTST_TIME excesserr;
    SFTST_TIME adjstart;
    SFTST_TIME adjpoff;

    if (sfadxt_para.buf == NULL || sfadxt_para.work == NULL) {
        return SFLIB_SetErr(NULL, 0xFF000C06);
    }
    wk->para = sfadxt_para;
    wk->adxt = NULL;
    wk->sj = NULL;
    wk->tcount = -1;
    wk->tunit = 1;
    wk->waitflg = 0;
    wk->discard = 0;
    wk->seekflg = 0;
    wk->smplofst = 0;
    wk->func = sfadxt_CopyData;
    wk->x40 = 0;
    wk->svrfreq = -1;
    wk->totbyte = 0;
    wk->x4c = 0;
    tst = SFADXT_TST(sfd);
    tolerance.cnt = SFSET_GetCond(sfd, SFD_COND_TST_TOLERANCE);
    tolerance.unit = 1000000;
    excesserr.cnt = SFSET_GetCond(sfd, SFD_COND_TST_EXCESS_ERR);
    excesserr.unit = 1000000;
    adjstart.cnt = SFSET_GetCond(sfd, SFD_COND_TST_ADJ_START);
    adjstart.unit = 1000000;
    adjpoff.cnt = SFSET_GetCond(sfd, SFD_COND_TST_ADJ_POFF);
    adjpoff.unit = 1000000;
    SFTST_Create(tst);
    SFTST_SetTstFlg(tst, SFSET_GetCond(sfd, SFD_COND_TST_FLG));
    SFTST_SetTolerance(tst, &tolerance);
    SFTST_SetExcessErr(tst, &excesserr);
    SFTST_SetAdjStart(tst, &adjstart);
    SFTST_SetAdjPoff(tst, &adjpoff);
    SFTST_SetMovaveRange(tst, SFSET_GetCond(sfd, SFD_COND_TST_MOVAVE_RANGE));
    UTY_InitTmr(SFSET_GetCond(sfd, SFD_COND_TMR_TYPE));
    return 0;
}

/* The ADXT handle stays alive when a player is reset. (PS2 0x1A58B8) */
static ADXT sfadxt_CreateEx(SFADXT_PARA *para) {
    ADXT adxt;

    if (SFPLY_GetResetFlg() != 1) {
        adxt = ADXT_Create(para->maxnch, para->work, para->worksize);
    } else {
        adxt = sfadxt_RestoreAdxtHn();
    }
    if (adxt == NULL) {
        return NULL;
    }
    ADXT_SetAutoRcvr(adxt, 0);
    ADXGC_SetAdjsfreqFlg(adxt, 1);
    return adxt;
}

/* (PS2 0x1A5928) */
static ADXT sfadxt_RestoreAdxtHn(void) {
    return SFLIB_libwork.resetpara.adxt;
}

/* Makes the sound the clock of the movie. (PS2 0x1A5938) */
static void sfadxt_SetTimeFn(SFD sfd) {
    SFTIM_SetTimeFn(sfd, sfadxt_GetTime, SFD_SYNCMODE_AUDIO);
    SFSET_SetCond(sfd, SFD_COND_SYNCMODE, SFD_SYNCMODE_AUDIO);
}

/* The playback time of the sound. It never goes back. */
static Sint32 sfadxt_GetTime(SFD sfd, Sint32 *ncount, Sint32 *tscale) {
    SFADXT_WORK *wk;
    ADXT adxt;
    SFTST tst;
    Sint32 cnt;
    Sint32 unit;

    wk = SFADXT_WK(sfd);
    adxt = wk->adxt;
    tst = SFADXT_TST(sfd);
    if (SFTIM_ChkRegularTime(sfd, ncount, tscale) == 0) {
        return 0;
    }
    if (sfd->stat == SFD_STAT_PLAYING) {
        sfadxt_GetTimeTst(tst, adxt, &cnt, &unit);
        if (wk->tcount < cnt) {
            wk->tcount = cnt;
            wk->tunit = unit;
        }
    }
    *ncount = wk->tcount;
    *tscale = wk->tunit;
    return 0;
}

/* The time of the ADXT handle, smoothed with the processor's timer. (PS2 0x1A5A38) */
static void sfadxt_GetTimeTst(SFTST tst, ADXT adxt, Sint32 *ncount, Sint32 *tscale) {
    SFTST_TIME mt;
    SFTST_TIME hlp;
    SFTST_TIME out;
    Sint32 cnt;
    Sint32 unit;

    sfadxt_stat = ADXT_GetStat(adxt);
    ADXT_GetTime(adxt, &cnt, &unit);
    mt.cnt = cnt;
    mt.unit = unit;
    hlp.cnt = UTY_GetTmr();
    hlp.unit = UTY_GetTmrUnit();
    SFTST_Calc(tst, &mt, &hlp, &out);
    *ncount = (Sint32)out.cnt;
    *tscale = (Sint32)out.unit;
}

static Sint32 SFADXT_Destroy(SFD sfd) {
    Sint32 err;
    SFADXT_WORK *wk;
    ADXT adxt;
    SJ sj;

    wk = SFADXT_WK(sfd);
    adxt = wk->adxt;
    sj = wk->sj;
    if (adxt == NULL) {
        return 0;
    }
    sfadxt_para = wk->para;
    if (SFPLY_GetResetFlg() != 1) {
        err = sfadxt_DestroySub(adxt);
    } else {
        SFADXT_Stop(sfd);
        err = sfadxt_SaveAdxtHn(adxt);
    }
    SJ_Destroy(sj);
    UTY_FinishTmr();
    return err;
}

/* (PS2 0x1A5BB8) */
static Sint32 sfadxt_DestroySub(ADXT adxt) {
    ADXT_Destroy(adxt);
    return 0;
}

/* (PS2 0x1A5BD8) */
static Sint32 sfadxt_SaveAdxtHn(ADXT adxt) {
    SFLIB_libwork.resetpara.adxt = adxt;
    return 0;
}

static Sint32 SFADXT_Standby(void) {
    return 0;
}

static Sint32 SFADXT_Start(SFD sfd) {
    sfadxt_WaitStart(sfd, 0);
    return 0;
}

static Sint32 SFADXT_Stop(SFD sfd) {
    ADXT_Stop(SFADXT_WK(sfd)->adxt);
    return 0;
}

/* sw: 0 goes on, 1 pauses, 2 goes on by one picture. */
static Sint32 SFADXT_Pause(SFD sfd, Sint32 sw) {
    SFADXT_WORK *wk;
    ADXT adxt;
    Sint32 sfreq;
    Sint32 nsmpl;
    Sint32 discard;
    SFTST_TIME frm;

    wk = SFADXT_WK(sfd);
    adxt = wk->adxt;
    switch (sw) {
    case 0:
        wk->discard = 0;
        sfadxt_DoPause(sfd, 0);
        break;
    case 1:
        sfadxt_DoPause(sfd, 1);
        break;
    case 2:
        if (sfadxt_IsEndDecinfo(adxt)) {
            sfreq = ADXT_GetSfreq(adxt);
            sfadxt_GetTimeOneFrmAudio(sfd, &nsmpl, sfreq);
            discard = nsmpl + wk->discard;
            wk->discard = discard - ADXT_DiscardSmpl(adxt, discard);
            frm.cnt = nsmpl;
            frm.unit = sfreq;
            SFTST_GoNextFrame(SFADXT_TST(sfd), &frm);
        }
        break;
    }
    return 0;
}

/* Holds the sound back until SFADXT_Start. The user's pause stays. (PS2 0x1A5D28) */
static void sfadxt_WaitStart(SFD sfd, Sint32 sw) {
    SFADXT_WORK *wk;
    ADXT adxt;
    SFTST tst;

    wk = SFADXT_WK(sfd);
    adxt = wk->adxt;
    tst = SFADXT_TST(sfd);
    wk->waitflg = sw;
    if (sw != 0 || sfd->pause_sw != 1) {
        sfadxt_WtPause(adxt, tst, sw);
    }
}

/* The user's pause. The sound does not go on before SFADXT_Start. (PS2 0x1A5D78) */
static void sfadxt_DoPause(SFD sfd, Sint32 sw) {
    SFADXT_WORK *wk;
    ADXT adxt;
    SFTST tst;

    wk = SFADXT_WK(sfd);
    adxt = wk->adxt;
    tst = SFADXT_TST(sfd);
    if (sw != 0 || wk->waitflg != 1) {
        sfadxt_WtPause(adxt, tst, sw);
    }
}

/* (PS2 0x1A5DC0) */
static void sfadxt_WtPause(ADXT adxt, SFTST tst, Sint32 sw) {
    ADXT_Pause(adxt, sw);
    SFTST_Pause(tst, sw);
}

/* The number of samples that are played while a picture is shown. (PS2 0x1A5E00) */
static void sfadxt_GetTimeOneFrmAudio(SFD sfd, Sint32 *nsmpl, Sint32 sfreq) {
    Sint32 ncount;
    Sint32 tscale;

    SFTIM_GetTimeOneFrmVideo(sfd, &ncount, &tscale);
    *nsmpl = UTY_MulDiv(sfreq, ncount, tscale);
}

static Sint32 SFADXT_GetWrite(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000C03);
}

static Sint32 SFADXT_AddWrite(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000C03);
}

static Sint32 SFADXT_GetRead(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000C03);
}

static Sint32 SFADXT_AddRead(SFD sfd) {
    return SFLIB_SetErr(sfd, 0xFF000C03);
}

/* For a start in the middle of the stream: gives the decoder a header with the values that are
 * known from the beginning of the file. */
static Sint32 SFADXT_Seek(SFD sfd) {
    SFADXT_WORK *wk;
    ADXT adxt;
    SFSEE_AHDR *hd;

    wk = SFADXT_WK(sfd);
    hd = sfadxt_GetHd(sfd);
    if (hd == NULL) {
        return 0;
    }
    adxt = wk->adxt;
    if (wk->seekflg != 0) {
        return 0;
    }
    if (hd->analyzed == 0) {
        return 0;
    }
    ADXT_InsertHdrSfa(adxt, hd->nch, hd->sfreq, hd->nsmpl);
    ADXT_SetTimeOfst(adxt, 0);
    wk->seekflg = 1;
    wk->func = sfadxt_ExcludeSilence;
    return 0;
}

/* The values of the sound's header, NULL without SFD_EntrySeek. (PS2 0x1A5F60) */
static SFSEE_AHDR *sfadxt_GetHd(SFD sfd) {
    SFSEE_WORK *see;
    SFADXT_WORK *wk;

    see = sfd->see.wk;
    wk = SFADXT_WK(sfd);
    if (see == NULL) {
        return NULL;
    }
    if (wk->x40 > 0) {
        return NULL;
    }
    return &see->aud;
}
