/* CRI Sofdec MW player (mwsfdply.c): starts the playback of a file, of a file in a partition, of
 * memory or of a joint, stops it and pauses it. A public function mwPlyX calls its worker mwSfdX
 * and stands directly in front of it.
 *
 * Results are kept in locals before they are tested: with the calls in the conditions, mwPlyStartSj
 * would be small enough to be expanded in mwPlyStartAfs and mwPlyStartFnameRange, which would move
 * the messages. */
#include <stdio.h>
#include <string.h>

#include "CRI/adx_f.h"
#include "CRI/mwsfd.h"
#include "CRI/mwsfdsvm.h"
#include "CRI/mwstm.h"
#include "CRI/sj.h"

static void mw_sfd_start_ex(MWPLY_OBJ *mwply);
static void mwsfd_InitForStart(MWPLY_OBJ *mwply);
void mwSfdStartMem(MWPLY mwply, void *addr, Sint32 len);
void mwSfdStartSj(MWPLY mwply, SJ sj);
void mwSfdStop(MWPLY mwply);
void MWSFPLY_RecordFname(MWPLY_OBJ *mwply, const Char8 *fname);
void MWSFPLY_ReqStartFname(MWPLY_OBJ *mwply, const Char8 *fname);
void MWSFPLY_ReqStartFnameRange(MWPLY_OBJ *mwply, const Char8 *fname, Sint32 ofst, Sint32 nsct);
void MWSFPLY_ReqStartAfs(MWPLY_OBJ *mwply, Sint32 patid, Sint32 fid);

/* Puts the decoder in standby; -0x137 when it cannot. */
Sint32 mwPlySfdStandby(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;
    Sint32 err;

    err = SFD_Standby(obj->sfd);
    if (err != 0) {
        MWSFLIB_SetErrCode(-0x137);
        MWSFSVM_Error("E20010703F mwPlySfdStandby: ");
        return -0x137;
    }
    return 0;
}

/* Starts the decoder once it is in standby; -0x133 when it cannot. */
Sint32 mwPlySfdStart(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;
    Sint32 err;

    err = SFD_Start(obj->sfd);
    if (err != 0) {
        MWSFLIB_SetErrCode(-0x133);
        MWSFSVM_Error("E20010703G mwPlySfdStart: ");
        return -0x133;
    }
    return 0;
}

/* Whether the decoder is paused. An unknown state is reported and counts as not paused. */
Bool mwPlyIsPause(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;
    Sint32 stat;

    if (obj->sfd == NULL) {
        return FALSE;
    }
    stat = SFD_GetPaStat(obj->sfd);
    switch (stat) {
    case 1:
        return TRUE;
    case 0:
        return FALSE;
    default:
        MWSFSVM_Error("E10821A : Invalid value of SFD_GetPaStat : %d", stat);
        break;
    }
    return FALSE;
}

/* Prepares the handle for a new play: resets the decoder handle and the additional information
 * stream joint, puts the decoder in standby and the side audio stream in pause, and marks the
 * play as preparing. Stops early, with the play state untouched, when a reset fails. */
static void mw_sfd_start_ex(MWPLY_OBJ *mwply) {
    MWSFD_LIBWORK *libwork = MWSFLIB_GetLibWorkPtr(); /* unused, in the PS2 release as well */
    SFD sfd = mwply->sfd;
    Sint32 err;

    if (sfd != NULL) {
        err = MWSFCRE_ResetSfdHn(mwply);
        if (err != 0) {
            MWSFSVM_Error("E0203263: mw_sfd_start_ex: RESET failed.");
            return;
        }
        MWSST_Reset(mwply);
        MWSFTAG_ResetAinfSj(mwply);
        err = MWSFTAG_SetAinfSj(mwply);
        if (err != 0) {
            MWSFSVM_Error("E201213 mw_sfd_start_ex: can't set AddInfSJ");
            return;
        }
        MWSFTAG_InitTagInf(mwply);
        MWSFFRM_InitSfhInfTable(mwply);
    }
    mwsfd_InitForStart(mwply);
    mwPlySfdStandby(mwply);
    mwPlyPause(mwply, mwply->pause_flg);
    MWSST_Pause(&mwply->sst, 1);
    MWSST_StartSj(&mwply->sst);
    mwply->nskipdisp = 0;
    mwply->linkstm_req = 0;
    mwply->stat = MWSFD_STAT_PREP;
    mwply->frmapi = 0;
}

static void mwsfd_InitForStart(MWPLY_OBJ *mwply) {
    mwply->ngetfrm = 0;
    mwply->nrelfrm = 0;
}

void mwPlyStartFname(MWPLY mwply, const Char8 *fname) {
    mwSfdStartFname(mwply, fname);
}

/* Starts a play of the whole file fname. */
void mwSfdStartFname(MWPLY mwply, const Char8 *fname) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122601: mwPlyStartFname: handle is invalid.");
        return;
    }
    if (fname == NULL) {
        MWSFSVM_Error("E10915C: mwPlyStartFname: fname is NULL.");
        return;
    }
    mwSfdStartFnameSub(obj, fname, 0, -1);
}

/* Starts a play from a file: stops the previous play, prepares the handle, takes over the file
 * name and asks the decode server to start the file stream. */
void mwSfdStartFnameSub(MWPLY_OBJ *mwply, const Char8 *fname, Sint32 ofst, Sint32 nsct) {
    mwply->sji = mwply->file_sj;
    mwSfdStopDec(mwply);
    mw_sfd_start_ex(mwply);
    MWSFPLY_ReqStartFname(mwply, fname);
    MWSFSEE_StartFnameSub1(mwply, ofst, nsct);
    MWSFSEE_StartFnameSub2(mwply, ofst, nsct);
}

void mwPlyStartMem(MWPLY mwply, void *addr, Sint32 len) {
    mwSfdStartMem(mwply, addr, len);
}

/* Starts a play of the len bytes at addr. (PS2 0x19E2D8) */
void mwSfdStartMem(MWPLY mwply, void *addr, Sint32 len) {
    MWPLY_OBJ *obj = mwply;
    SJ sj;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122610 mwPlyStartMem: handle is invalid.");
        return;
    }
    if (obj->prm.ftype == MWSFD_FTYPE_MPV) {
        MWSFSVM_Error(
            "E4111701 mwPlyStartMem: can't play file type MPV. Use memory file system(MFS).");
        return;
    }
    mwSfdStopDec(mwply);
    SJ_Destroy(obj->mem_sj);
    sj = SJMEM_Create(addr, len);
    obj->mem_sj = sj;
    obj->mem_buf = addr;
    obj->mem_size = len;
    obj->sji = sj;
    mw_sfd_start_ex(obj);
    MWSFCRE_SetSupplySj(obj);
}

void mwPlyStartSj(MWPLY mwply, SJ sji) {
    mwSfdStartSj(mwply, sji);
}

/* Starts a play of what the caller writes into the stream joint sj. (PS2 0x19E3C8) */
void mwSfdStartSj(MWPLY mwply, SJ sj) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122609 mwPlyStartSj: handle is invalid.");
        return;
    }
    mwSfdStopDec(mwply);
    obj->sji = sj;
    obj->sup_kind = 2;
    obj->sup_ofst = 0;
    obj->sup_size = 0;
    obj->sup_xsize = 0;
    mw_sfd_start_ex(obj);
    MWSFCRE_SetSupplySj(obj);
}

/* Stops the decoder side of the handle: the decoder, the side audio stream, the file stream
 * controller and the load scheduler. */
void mwSfdStopDec(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;
    SFD sfd = obj->sfd;
    ADXSTM stm;
    LSC lsc;
    Sint32 err;

    if (sfd != NULL) {
        mwlSfdSleepDecSvr(obj);
        obj->stat = MWSFD_STAT_STOP;
        obj->sfd = NULL;
        err = SFD_Stop(sfd);
        if (err != 0) {
            MWSFLIB_SetErrCode(-0x134);
            MWSFSVM_Error("E2003 mwSfdStop:can't stop SFD");
        }
        obj->sfd = sfd;
        MWSST_Stop(&obj->sst);
        obj->x2a0 = 0;
        stm = obj->stm;
        if (stm != NULL) {
            MWSTM_ReqStop(stm);
        }
        lsc = obj->lsc;
        if (lsc != NULL) {
            LSC_Stop(lsc);
        }
    }
}

void mwPlyStop(MWPLY mwply) {
    mwSfdStop(mwply);
}

/* Stops the play and ends a chain of linked streams. (PS2 0x19E510) */
void mwSfdStop(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122602 mwSfdStop: handle is invalid.");
        return;
    }
    mwSfdStopDec(mwply);
    mwPlyLinkStm(mwply, 0);
    obj->x74 = 0;
    LSC_Stop(obj->lsc);
}

/* Pauses or resumes the decoder and the side audio stream. With the pause border set and a Sofdec
 * stream it first sleeps the decode server when the audio is on, or when that condition cannot be
 * read. */
void mwPlyPause(MWPLY mwply, Sint32 sw) {
    MWPLY_OBJ *obj = mwply;
    SFD sfd;
    Sint32 val;
    Sint32 err;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122604 mwPlyPause; handle is invalid.");
        return;
    }
    sfd = obj->sfd;
    if (obj->pause_flg == 0 && sw == 0) {
        return;
    }
    if (MWSFD_GetPauseBdr() == 1 && obj->prm.ftype == MWSFD_FTYPE_SFD) {
        err = SFD_GetCond(sfd, SFD_COND_AUDIO_ON, &val);
        if (err == 0) {
            if (val == 1) {
                mwlSfdSleepDecSvr(obj);
            }
        } else {
            mwlSfdSleepDecSvr(obj);
        }
    }
    err = SFD_Pause(sfd, sw);
    if (err != 0) {
        MWSFLIB_SetErrCode(-0x136);
        MWSFSVM_Error("E2007 mwPlyPause; can't pause (%s)", (sw == 1) ? "ON" : "OFF");
    }
    MWSST_Pause(&obj->sst, sw);
    obj->pause_flg = sw;
}

/* Starts a play of file fid of the partition patid. (PS2 0x19E6A0) */
void mwPlyStartAfs(MWPLY mwply, Sint32 patid, Sint32 fid) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122638: mwPlyStartAfs: handle is invalid.");
        return;
    }
    mwPlyStartSj(mwply, mwPlyGetInputSj(mwply));
    MWSFPLY_ReqStartAfs(obj, patid, fid);
}

/* Keeps the input buffer filled to at least 80%. */
void MWSFPLY_SetFlowLimit(MWPLY_OBJ *mwply) {
    Sint32 max = mwply->sisj_size;

    MWSFD_SetFlowLimit(mwply, (Sint32)(max * 0.8), max);
}

/* Ends the SFD supply once the file stream controller has read its whole range. */
void mwPlyChkSupply(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;
    ADXSTM stm = obj->stm;
    SFD sfd = obj->sfd;

    if (stm != NULL && MWSTM_GetStat(stm) == ADXSTM_STAT_END) {
        SFD_TermSupply(sfd);
    }
}

/* Takes over the file name, cut to the player's buffer. */
void MWSFPLY_RecordFname(MWPLY_OBJ *mwply, const Char8 *fname) {
    if ((Sint32)strlen(fname) > mwply->fname_siz) {
        MWSFSVM_Error("E211121: filename is longer.");
        strncpy(mwply->fname, fname, mwply->fname_siz);
    } else {
        strcpy(mwply->fname, fname);
    }
}

/* Asks the server to start the file stream with the whole file fname. */
void MWSFPLY_ReqStartFname(MWPLY_OBJ *mwply, const Char8 *fname) {
    MWSFPLY_ReqStartFnameRange(mwply, fname, 0, ADXSTM_NSCT_INF);
}

/* Asks the server to start the file stream with nsct sectors of the file fname from sector ofst
 * on. (name inferred) */
void MWSFPLY_ReqStartFnameRange(MWPLY_OBJ *mwply, const Char8 *fname, Sint32 ofst, Sint32 nsct) {
    MWSFPLY_RecordFname(mwply, fname);
    mwply->dir = NULL;
    mwply->ofst = ofst;
    mwply->nsct = nsct;
    mwply->stm_start_req = 1;
}

/* Asks the server to start the file stream with file fid of the partition patid. (PS2 0x19E8C0) */
void MWSFPLY_ReqStartAfs(MWPLY_OBJ *mwply, Sint32 patid, Sint32 fid) {
    void *dir;
    Sint32 ofst;
    Sint32 nsct;

    if (ADXF_GetFnameRangeEx(patid, fid, mwply->fname, &dir, &ofst, &nsct) != 0) {
        MWSFSVM_Error("E211151: ADXF_GetFnameRangeEx() faild.");
        return;
    }
    mwply->dir = dir;
    mwply->ofst = ofst;
    mwply->nsct = nsct;
    mwply->stm_start_req = 1;
}

/* Starts a play of the len bytes at addr through the memory file system, whose file names consist
 * of an address and a number of sectors. (PS2 0x19E938, name inferred) */
void mwPlyStartMfs(MWPLY mwply, void *addr, Sint32 len) {
    Char8 fname[32];

    sprintf(fname, "%08x.%08x", addr, (len + ADXF_SCT_SIZE - 1) / ADXF_SCT_SIZE);
    mwPlyStartFname(mwply, fname);
}

/* Starts a play of nsct sectors of the file fname from sector ofst on. (PS2 0x19E988) */
void mwPlyStartFnameRange(MWPLY mwply, const Char8 *fname, Sint32 offset_sct, Sint32 range_sct) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E407021: mwPlyStartFnameRange: handle is invalid.");
        return;
    }
    if (fname == NULL) {
        MWSFSVM_Error("E407022: mwPlyStartFnameRange: fname is NULL.");
        return;
    }
    mwPlyStartSj(mwply, mwPlyGetInputSj(mwply));
    MWSFPLY_ReqStartFnameRange(obj, fname, offset_sct, range_sct);
}
