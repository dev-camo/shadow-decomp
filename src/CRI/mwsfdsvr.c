/* CRI Sofdec MW player (mwsfdsvr.c): the functions that the player enters into the server manager.
 * At a vertical sync the decoder's clock goes on. The main or the idle server, whichever the
 * library is set to, gives each player one step of the decoder (SFD_ExecOne) and one of its own
 * states: PREP starts the stream and the decoder, PLAYING waits for the end of the streams.
 *
 * The name of mwsfsvr_ExecCbFnDecSvrIdle is inferred. */
#include <stddef.h>

#include "CRI/adx.h"
#include "CRI/mwsfd.h"
#include "CRI/mwsfdrsc.h"
#include "CRI/mwsfdsvm.h"
#include "CRI/mwstm.h"
#include "CRI/sfd.h"

Sint32 mwg_field_no = 0;
Sint32 mwg_vcnt = 0;
MWPLY mwsfd_hn_last = NULL; /* the handle whose step ran last */

/* Nothing in this game uses it. */
static Sint32 mwsfd_svr_bdr_cnt = 0;

static void mwsfsvr_ExecForceSvrBdr(MWPLY_OBJ *mwply);
static void mwlSfdExecDecSvrPrep(MWPLY_OBJ *mwply);
static void mwsfsvr_StartPlayback(MWPLY_OBJ *mwply);
static void mwsfsvr_SyncStartSst(MWPLY_OBJ *mwply);
static void mwsfsvr_StartSfd(MWPLY_OBJ *mwply);
static Sint32 mwsfsvr_StartStream(MWPLY_OBJ *mwply);
static void mwlSfdExecDecSvrPlaying(MWPLY_OBJ *mwply);
static void mwsfd_CheckFsErr(MWPLY_OBJ *mwply);
static void mwsfsvr_ExecCbFnDecSvrTop(void);
static void mwsfsvr_ExecCbFnDecSvrEnd(void);
static void mwsfsvr_ExecCbFnDecSvrIdle(void);

/* Waits for the end of the handle's server step if it is running. (PS2 0x1A34C0) */
void MWSFSVR_CheckForceSvrBdr(MWPLY_OBJ *mwply) {
    if (mwply->mwply_svr_flg == TRUE) {
        mwsfsvr_ExecForceSvrBdr(mwply);
    }
}

/* Waits up to 10 vsyncs for the end of the handle's server step. (PS2 0x1A34E8) */
static void mwsfsvr_ExecForceSvrBdr(MWPLY_OBJ *mwply) {
    Sint32 i;

    for (i = 0; i < 10; i++) {
        MWSFD_SetReqSvrBdrHn(mwply, TRUE);
        ADXM_WaitVsync();
        MWSFD_SetReqSvrBdrHn(mwply, FALSE);
        if (mwply->mwply_svr_flg != TRUE) {
            break;
        }
    }
}

/* The PREP step: starts the file stream on request and the decoder once its input is ready. The
 * player is PLAYING as soon as the decoder is. (PS2 0x1A3560) */
static void mwlSfdExecDecSvrPrep(MWPLY_OBJ *mwply) {
    SFD sfd = mwply->sfd;
    Sint32 stat;

    if (mwply->stm_start_req == 1) {
        if (mwsfsvr_StartStream(mwply) == 1) {
            mwply->stm_start_req = 0;
        }
    }
    mwsfsvr_StartPlayback(mwply);
    stat = SFD_GetHnStat(sfd);
    if (stat == SFD_STAT_PLAYING || stat == SFD_STAT_PLAYEND) {
        mwply->stat = MWSFD_STAT_PLAYING;
    }
}

/* Starts the decoder, together with the side stream if the handle has one. (PS2 0x1A35E0) */
static void mwsfsvr_StartPlayback(MWPLY_OBJ *mwply) {
    if (mwply->sst.used == TRUE) {
        mwsfsvr_SyncStartSst(mwply);
    } else {
        mwsfsvr_StartSfd(mwply);
    }
}

/* Starts the decoder and the side stream once both are ready; a side stream without data does not
 * hold the decoder back. (PS2 0x1A3608) */
static void mwsfsvr_SyncStartSst(MWPLY_OBJ *mwply) {
    MWSST sst = &mwply->sst;
    Sint32 sfdstat;
    Sint32 sststat;
    Sint32 err;

    sfdstat = SFD_GetHnStat(mwply->sfd);
    sststat = MWSST_GetStat(sst);
    if (sfdstat == SFD_STAT_STBY && (sststat == 2 || SJ_GetNumData(sst->sj, SJ_LIN_DATA) == 0)) {
        mwPlySfdStart(mwply);
        if (mwply->pause_flg == 0) {
            mwPlyPause(mwply, 0);
        }
        if (mwply->linkstm == 1) {
            err = SFD_SetConcatPlay(mwply->sfd);
            if (err != 0) {
                MWSFSVM_Error("E99072103 mwPlyStartXX: can't link stream");
            }
        }
        if (mwply->pause_flg == 0) {
            MWSST_Pause(sst, 0);
        }
    }
}

/* Starts the decoder once it is ready. (PS2 0x1A3700) */
static void mwsfsvr_StartSfd(MWPLY_OBJ *mwply) {
    Sint32 err;

    if (SFD_GetHnStat(mwply->sfd) == SFD_STAT_STBY) {
        mwPlySfdStart(mwply);
        if (mwply->pause_flg == 0) {
            mwPlyPause(mwply, 0);
        }
        if (mwply->linkstm == 1) {
            err = SFD_SetConcatPlay(mwply->sfd);
            if (err != 0) {
                MWSFSVM_Error("E99072103 mwPlyStartXX: can't link stream");
            }
        }
    }
}

/* Starts the file stream with the handle's file range and makes it the decoder's input. Returns 1
 * once it is started, -1 while the last transfer is still running or after an error.
 * (PS2 0x1A3788) */
static Sint32 mwsfsvr_StartStream(MWPLY_OBJ *mwply) {
    if (MWSTM_GetStat(mwply->stm) == ADXSTM_STAT_EXEC) {
        return -1;
    }
    if (mwply->sji != NULL) {
        SJ_Reset(mwply->sji);
    }
    MWSTM_SetFileRange(mwply->stm, mwply->fname, mwply->dir, mwply->ofst, mwply->nsct);
    if (MWSTM_ReqStart(mwply->stm) == -1) {
        mwply->stat = MWSFD_STAT_ERROR;
        MWSFLIB_SetErrCode(-0x66);
        MWSFSVM_Error("E211141 MWSTM_ReqStart: can't start '%s'", mwply->fname);
        mwply->stm_start_req = 0;
        return -1;
    }
    MWSFCRE_SetSupplySj(mwply);
    return 1;
}

/* The PLAYING step: once the load scheduler has no streams left, ends the supply of linked streams
 * (on request) or checks the supply of a single one. The player is at the end of the play when the
 * decoder is. (PS2 0x1A3848) */
static void mwlSfdExecDecSvrPlaying(MWPLY_OBJ *mwply) {
    SFD sfd = mwply->sfd;
    Sint32 err;

    if (mwply->linkstm_req == 1) {
        if (LSC_GetNumStm(mwply->lsc) == 0) {
            err = SFD_TermSupply(sfd);
            if (err != 0) {
                MWSFSVM_Error("E99072102 mwlSfdExecDecSvrPlaying: can't term");
            }
            mwply->linkstm_req = 0;
        }
    }
    if (mwply->linkstm == 0 && mwply->linkstm_req == 0 && LSC_GetNumStm(mwply->lsc) == 0) {
        mwPlyChkSupply(mwply);
    }
    if (SFD_GetHnStat(sfd) == SFD_STAT_PLAYEND) {
        mwply->stat = MWSFD_STAT_PLAYEND;
    }
}

/* One step of the player's state machine. (PS2 0x1A38F0) */
static Sint32 mwSfdExecDecSvrHndl(MWPLY_OBJ *mwply) {
    switch (mwply->stat) {
    case MWSFD_STAT_STOP:
        break;
    case MWSFD_STAT_PREP:
        mwlSfdExecDecSvrPrep(mwply);
        break;
    case MWSFD_STAT_PLAYING:
        mwlSfdExecDecSvrPlaying(mwply);
        break;
    case MWSFD_STAT_PLAYEND:
        break;
    case MWSFD_STAT_ERROR:
        break;
    }
    mwsfd_CheckFsErr(mwply);
    MWSFSEE_ChkSupply(mwply);
    return 0;
}

/* Puts the player into the error state after a read error of its stream or load scheduler.
 * (PS2 0x1A3968) */
static void mwsfd_CheckFsErr(MWPLY_OBJ *mwply) {
    if (mwply->stm != NULL && MWSTM_IsFsStatErr(mwply->stm) != FALSE) {
        mwply->stat = MWSFD_STAT_ERROR;
    }
    if (mwply->lsc != NULL && MWSFLSC_IsFsStatErr(mwply->lsc) == TRUE) {
        mwply->stat = MWSFD_STAT_ERROR;
    }
}

/* The SVM's vsync callback. (PS2 0x1A39D0) */
Sint32 MWSFSVR_VsyncThrdProc(void *obj) {
    return MWSFSVR_TimeServer(obj);
}

/* The SVM's main callback: decodes if the library is set to decode there. (PS2 0x1A39E8) */
Sint32 MWSFSVR_MainThrdProc(void *obj) {
    Sint32 ret = 0;

    if (MWSFSVR_GetDecSvrFromIprm() == MWSFD_DEC_SVR_MAIN) {
        ret = MWSFSVR_DecodeServer(obj);
    }
    return ret;
}

/* The SVM's idle callback: decodes unless the main callback does. (PS2 0x1A3A30) */
Sint32 MWSFSVR_IdleThrdProc(void *obj) {
    Sint32 ret = 0;

    if (MWSFSVR_GetDecSvrFromIprm() != MWSFD_DEC_SVR_MAIN) {
        ret = MWSFSVR_DecodeServer(obj);
    }
    return ret;
}

/* The decode server that the initialisation parameters chose. (PS2 0x1A3A78) */
Sint32 MWSFSVR_GetDecSvrFromIprm(void) {
    return MWSFLIB_GetLibWorkPtr()->iprm.dec_svr;
}

/* (PS2 0x1A3A98) */
Sint32 MWSFSVR_TimeServer(void *obj) {
    mwSfdVsync();
    return 0;
}

/* Counts the vsync and advances the decoder's clock. (PS2 0x1A3AB8) */
void mwSfdVsync(void) {
    MWSFD_LIBWORK *lw;

    mwg_field_no++;
    mwg_vcnt++;
    if (mwsfd_init_flag == TRUE) {
        lw = MWSFLIB_GetLibWorkPtr();
        if (MWSFSVM_TestAndSet(&lw->vsync_flg) == TRUE) {
            if (mwsfd_init_flag == TRUE) {
                SFD_VbIn();
            }
            lw->vsync_flg = FALSE;
        }
    }
}

/* Runs the user's callback in front of the decode server's pass. (PS2 0x1A3BD0) */
static void mwsfsvr_ExecCbFnDecSvrTop(void) {
    MWSFD_LIBWORK *lw = MWSFLIB_GetLibWorkPtr();
    Sint32 (*func)(void *obj) = lw->pre_func;
    void *obj = lw->pre_obj;

    if (func != NULL) {
        func(obj);
    }
}

/* Runs the user's callback behind the decode server's pass. (PS2 0x1A3C00) */
static void mwsfsvr_ExecCbFnDecSvrEnd(void) {
    MWSFD_LIBWORK *lw = MWSFLIB_GetLibWorkPtr();
    Sint32 (*func)(void *obj) = lw->post_func;
    void *obj = lw->post_obj;

    if (func != NULL) {
        func(obj);
    }
}

/* Runs the user's callback for a pass after which no handle has work left. (PS2 0x1A3C68) */
static void mwsfsvr_ExecCbFnDecSvrIdle(void) {
    MWSFD_LIBWORK *lw = MWSFLIB_GetLibWorkPtr();
    Sint32 (*func)(void *obj) = lw->idle_func;
    void *obj = lw->idle_obj;

    if (func != NULL) {
        func(obj);
    }
}

/* One pass of the decode server: a step of every handle. Returns TRUE while a handle has work left.
 * (PS2 0x1A3C98) */
Sint32 MWSFSVR_DecodeServer(void *obj) {
    MWSFD_LIBWORK *lw;
    MWPLY_OBJ *mwply;
    Sint32 i;
    Bool busy;

    if (mwsfd_init_flag != TRUE) {
        return FALSE;
    }
    lw = MWSFLIB_GetLibWorkPtr();
    if (MWSFSVM_TestAndSet(&lw->svr_flg) != TRUE) {
        return FALSE;
    }
    mwsfsvr_ExecCbFnDecSvrTop();
    for (i = 0; i < MWSFD_MAX_HN; i++) {
        mwply = &lw->hn[i];
        if (mwply != NULL) {
            mwPlyExecSvrHndl(mwply);
        }
    }
    MWSFSVR_SetMwsfdSvrFlg(FALSE);
    busy = SFD_IsSvrWait() != TRUE;
    mwsfsvr_ExecCbFnDecSvrEnd();
    if (busy != TRUE) {
        if (MWSFD_GetReqSvrBdrLib() != TRUE) {
            mwsfsvr_ExecCbFnDecSvrIdle();
        }
    }
    return busy;
}

/* One step of a handle. Returns TRUE while it has work left. (PS2 0x1A3D60) */
Bool mwPlyExecSvrHndl(MWPLY mwply) {
    return mwSfdExecSvrHndl(mwply);
}

/* Refuses a step while the handle's last one is still running and while a function waits for the
 * server border. (PS2 0x1A3D78) */
Sint32 mwSfdExecSvrHndl(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;

    if (mwsfd_init_flag != TRUE) {
        return FALSE;
    }
    if (obj == NULL) {
        MWSFSVM_Error("E1071901 mwPlyExecSvrHndl: NULL handle.");
        return FALSE;
    }
    if (obj->used != TRUE) {
        return FALSE;
    }
    if (MWSFSVR_GetHnMwplySvrFlg(obj) == TRUE) {
        return FALSE;
    }
    if (MWSFD_GetReqSvrBdrLib() == TRUE) {
        return FALSE;
    }
    return mwsfd_ExecSvrHndl(mwply);
}

/* (PS2 0x1A3E18) */
Sint32 mwsfd_ExecSvrHndl(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;
    SFD sfd = obj->sfd;

    MWSFSVR_SetHnMwplySvrFlg(obj, TRUE);
    if (obj->used != TRUE) {
        MWSFSVR_SetHnMwplySvrFlg(obj, FALSE);
        return FALSE;
    }
    mwsfd_hn_last = obj;
    MWSFSVR_SetHnSfdSvrFlg(obj, TRUE);
    SFD_ExecOne(sfd);
    MWSFSVR_SetHnSfdSvrFlg(obj, FALSE);
    if (obj->stat == MWSFD_STAT_STOP) {
        obj->dec_svr_flg = FALSE;
    } else {
        obj->dec_svr_flg = TRUE;
        mwSfdExecDecSvrHndl(obj);
    }
    MWSFSVR_SetHnMwplySvrFlg(obj, FALSE);
    return SFD_IsHnSvrWait(sfd) != TRUE;
}

/* Whether the decode server is running. (PS2 0x1A3F10) */
void MWSFSVR_SetMwsfdSvrFlg(Sint32 flg) {
    MWSFD_LIBWORK *lw = MWSFLIB_GetLibWorkPtr();

    lw->svr_flg = flg;
}

/* Whether the handle's step is running. (PS2 0x1A3F58) */
void MWSFSVR_SetHnMwplySvrFlg(MWPLY_OBJ *mwply, Sint32 flg) {
    mwply->mwply_svr_flg = flg;
}

/* (PS2 0x1A3F60) */
Sint32 MWSFSVR_GetHnMwplySvrFlg(MWPLY_OBJ *mwply) {
    return mwply->mwply_svr_flg;
}

/* Whether the decoder's part of the handle's step is running. (PS2 0x1A3F68) */
void MWSFSVR_SetHnSfdSvrFlg(MWPLY_OBJ *mwply, Sint32 flg) {
    mwply->sfd_svr_flg = flg;
}

/* Whether the handle is at the server border, which means outside its server step.
 * (PS2 0x1A3F78) */
Bool MWSFSVR_IsSvrBdrHndl(MWPLY_OBJ *mwply) {
    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E2011101: MWSFSVR_IsSvrBdrHndl: handle is invalid.");
        return FALSE;
    }
    return MWSFSVR_GetHnMwplySvrFlg(mwply) != TRUE;
}

/* Asks the server to start no further step, for the handle and the library. (PS2 0x1A3FE0) */
void MWSFD_SetReqSvrBdrHn(MWPLY_OBJ *mwply, Sint32 sw) {
    MWSFD_LIBWORK *lw = MWSFLIB_GetLibWorkPtr();

    if (mwply != NULL) {
        mwply->sleep_bdr = sw;
    }
    lw->svr_bdr = sw;
}

/* (PS2 0x1A4028) */
Sint32 MWSFD_GetReqSvrBdrLib(void) {
    return MWSFLIB_GetLibWorkPtr()->svr_bdr;
}

/* Waits until the decode server is outside its pass, so that the caller can stop or pause the
 * decoder. (PS2 0x1A4070) */
void mwlSfdSleepDecSvr(MWPLY_OBJ *mwply) {
    mwPlySaveRsc();
    MWSFD_SetReqSvrBdrHn(mwply, TRUE);
    MWSFSVM_GotoIdleBorder();
    MWSFD_SetReqSvrBdrHn(mwply, FALSE);
    mwPlyRestoreRsc();
    MWSFSVR_CheckForceSvrBdr(mwply);
}
