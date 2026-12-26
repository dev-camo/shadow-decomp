/* CRI ADXT (adx_lsc.c): seamless playback. Files are entered into a list, and the load scheduler
 * (lsc.c) loads one after the other into the input of the same decoder.
 *
 * The linker dropped most of these functions. adxt_StartAfsLp and adxt_StartFnameRangeLp have left
 * the order of the messages in this file: the first makes that of adxt_StartSeamless come in front
 * of those of adxt_EntryFnameRange, the second makes these come in front of that of
 * adxt_SetSeamlessLp.
 *
 * (sic) adxt_EntryFnameRange, adxt_EntryAfs and adxt_StartSeamless read a member of the handle
 * before they test it.
 *
 * The names that no message has are inferred from the others: adxt_EntryFname, adxt_StartFnameLp,
 * adxt_ExecLscSvr, ADXT_EntryFnameRange, ADXT_StartFnameRangeLp and ADXT_StartAfsLp. */
/* cppcheck-suppress-file nullPointerRedundantCheck ; (sic) see above */
#include <stddef.h>

#include "CRI/adx.h"
#include "CRI/adx_f.h"
#include "CRI/adx_t.h"
#include "CRI/lsc.h"
#include "CRI/sj.h"

static void adxt_EntryFname(ADXT adxt, Char8 *fname);
static void adxt_EntryFnameRange(ADXT adxt, Char8 *fname, Sint32 ofst_sct, Sint32 range_sct);
static void adxt_EntryAfs(ADXT adxt, Sint32 patid, Sint32 fid);
static void adxt_StartSeamless(ADXT adxt);
static void adxt_SetSeamlessLp(ADXT adxt, Sint32 flg);
static void adxt_StartFnameLp(ADXT adxt, Char8 *fname);
static void adxt_StartFnameRangeLp(ADXT adxt, Char8 *fname, Sint32 ofst_sct, Sint32 range_sct);
static void adxt_StartAfsLp(ADXT adxt, Sint32 patid, Sint32 fid);
static Sint32 adxt_GetNumFiles(ADXT adxt);
static void adxt_ResetEntry(ADXT adxt);
static void adxt_ExecLscSvr(void);

void ADXT_EntryFname(ADXT adxt, Char8 *fname) {
    ADXCRS_Enter();
    adxt_EntryFname(adxt, fname);
    ADXCRS_Leave();
}

/* (PS2 0x13BB58) */
static void adxt_EntryFname(ADXT adxt, Char8 *fname) {
    adxt_EntryFnameRange(adxt, fname, 0, ADXSTM_NSCT_INF);
}

/* (PS2 0x13BB78) */
void ADXT_EntryFnameRange(ADXT adxt, Char8 *fname, Sint32 ofst_sct, Sint32 range_sct) {
    ADXCRS_Enter();
    adxt_EntryFnameRange(adxt, fname, ofst_sct, range_sct);
    ADXCRS_Leave();
}

/* Enters range_sct sectors of a file from sector ofst_sct on. (PS2 0x13BBD8) */
static void adxt_EntryFnameRange(ADXT adxt, Char8 *fname, Sint32 ofst_sct, Sint32 range_sct) {
    LSC lsc;

    lsc = adxt->lsc;
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080848 adxt_EntryFnameRange: parameter error");
        return;
    }
    if (LSC_EntryFileRange(lsc, fname, NULL, ofst_sct, range_sct) < 0) {
        ADXERR_CallErrFunc2("E4063001:Can't entry file ", fname);
    }
}

/* (PS2 0x13BC48) */
void ADXT_EntryAfs(ADXT adxt, Sint32 patid, Sint32 fid) {
    ADXCRS_Enter();
    adxt_EntryAfs(adxt, patid, fid);
    ADXCRS_Leave();
}

/* Enters file fid of the archive that is loaded as partition patid. (PS2 0x13BC98) */
static void adxt_EntryAfs(ADXT adxt, Sint32 patid, Sint32 fid) {
    LSC lsc;
    Sint32 nsct;
    Sint32 ofst;
    void *dir;
    Char8 msg[16];

    lsc = adxt->lsc;
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080855 adxt_EntryAfs: parameter error");
        return;
    }
    if (ADXF_GetFnameRangeEx(patid, fid, adxt->fnamebuf, &dir, &ofst, &nsct) == 0) {
        LSC_EntryFileRange(lsc, ADXF_GetFnameFromPt(patid), dir, ofst, nsct);
    } else {
        ADXERR_ItoA2(patid, fid, msg, 16);
        ADXERR_CallErrFunc2("E0071301 adxt_EntryAfs: can't entry ", msg);
    }
}

void ADXT_StartSeamless(ADXT adxt) {
    ADXCRS_Enter();
    adxt_StartSeamless(adxt);
    ADXCRS_Leave();
}

/* The scheduler loads again when the input buffer has less than minsct sectors. */
static void adxt_StartSeamless(ADXT adxt) {
    LSC lsc;

    lsc = adxt->lsc;
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080850 adxt_StartSeamless: parameter error");
        return;
    }
    ADXT_StopWithoutLsc(adxt);
    ADXCRS_Lock();
    adxt_start_sj(adxt, adxt->sjf);
    SJ_Reset(adxt->sji);
    adxt->pmode = ADXT_PMODE_SLFILE;
    LSC_SetFlowLimit(lsc, adxt->minsct * ADXT_SCT_SIZE);
    LSC_Start(lsc);
    ADXT_SetLnkSw(adxt, 1);
    ADXCRS_Unlock();
}

void ADXT_SetSeamlessLp(ADXT adxt, Sint32 flg) {
    ADXCRS_Enter();
    adxt_SetSeamlessLp(adxt, flg);
    ADXCRS_Leave();
}

/* On: the list is played again and again. */
static void adxt_SetSeamlessLp(ADXT adxt, Sint32 flg) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080851 adxt_SetSeamlessLp: parameter error");
        return;
    }
    LSC_SetLpFlg(adxt->lsc, flg);
}

/* (PS2 0x13BEB0) */
void ADXT_StartFnameLp(ADXT adxt, Char8 *fname) {
    ADXCRS_Enter();
    adxt_StartFnameLp(adxt, fname);
    ADXCRS_Leave();
}

/* (PS2 0x13BEF0) */
static void adxt_StartFnameLp(ADXT adxt, Char8 *fname) {
    adxt_StartFnameRangeLp(adxt, fname, 0, ADXSTM_NSCT_INF);
}

/* (PS2 0x13BF10) */
void ADXT_StartFnameRangeLp(ADXT adxt, Char8 *fname, Sint32 ofst_sct, Sint32 range_sct) {
    ADXCRS_Enter();
    adxt_StartFnameRangeLp(adxt, fname, ofst_sct, range_sct);
    ADXCRS_Leave();
}

/* Plays the sectors of a file again and again. (PS2 0x13BF70) */
static void adxt_StartFnameRangeLp(ADXT adxt, Char8 *fname, Sint32 ofst_sct, Sint32 range_sct) {
    LSC lsc;

    if (adxt == NULL || fname == NULL) {
        ADXERR_CallErrFunc1("E02080852 adxt_StartFnameRangeLp: parameter error");
        return;
    }
    lsc = adxt->lsc;
    LSC_Stop(lsc);
    adxt_EntryFnameRange(adxt, fname, ofst_sct, range_sct);
    LSC_SetLpFlg(lsc, 1);
    adxt_StartSeamless(adxt);
}

/* (PS2 0x13C020) */
void ADXT_StartAfsLp(ADXT adxt, Sint32 patid, Sint32 fid) {
    ADXCRS_Enter();
    adxt_StartAfsLp(adxt, patid, fid);
    ADXCRS_Leave();
}

/* Plays a file of an archive again and again. (PS2 0x13C070)
 * (sic) Partitions above 0 are refused, and not those below it. */
static void adxt_StartAfsLp(ADXT adxt, Sint32 patid, Sint32 fid) {
    LSC lsc;

    if (adxt == NULL || patid > 0 || fid < 0 || fid > 0x10000) {
        ADXERR_CallErrFunc1("E0405100 adxt_StartAfsLp: parameter error");
        return;
    }
    lsc = adxt->lsc;
    LSC_Stop(lsc);
    adxt_EntryAfs(adxt, patid, fid);
    LSC_SetLpFlg(lsc, 1);
    adxt_StartSeamless(adxt);
}

/* Does nothing any more. (PS2 0x13C120) */
void ADXT_ReleaseSeamless(ADXT adxt) {}

Sint32 ADXT_GetNumFiles(ADXT adxt) {
    Sint32 ret;

    ADXCRS_Enter();
    ret = adxt_GetNumFiles(adxt);
    ADXCRS_Leave();
    return ret;
}

/* Number of files in the list. */
static Sint32 adxt_GetNumFiles(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080854 adxt_GetNumFiles: parameter error");
        return -1;
    }
    return LSC_GetNumStm(adxt->lsc);
}

void ADXT_ResetEntry(ADXT adxt) {
    ADXCRS_Enter();
    adxt_ResetEntry(adxt);
    ADXCRS_Leave();
}

/* Empties the list of a handle that is stopped. */
static void adxt_ResetEntry(ADXT adxt) {
    if (adxt == NULL) {
        ADXERR_CallErrFunc1("E02080849 adxt_ResetEntry: parameter error");
        return;
    }
    if (adxt->stat == ADXT_STAT_STOP) {
        LSC_ResetEntry(adxt->lsc);
    }
}

void ADXT_ExecLscSvr(void) {
    ADXCRS_Enter();
    adxt_ExecLscSvr();
    ADXCRS_Leave();
}

/* The server of the load scheduler, which the main server calls. */
static void adxt_ExecLscSvr(void) {
    LSC_ExecServer();
}
