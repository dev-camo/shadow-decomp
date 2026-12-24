/* CRI LSC (lsc.c): the functions of the load scheduler.
 *
 * Nothing in this game calls LSC_Pause, LSC_GetStmId, LSC_GetStmFname, LSC_GetStmStat,
 * LSC_GetStmRdSct, LSC_GetFlowLimit or LSC_EntryChgStatFunc, so the linker dropped them. The
 * messages of the first six are still there, and so are the variables that the last one sets. */
#include <string.h>

#include "CRI/lsc.h"

LSC_STATFN lsc_stat_func = NULL;
void *lsc_stat_obj1 = NULL;
void *lsc_stat_obj2 = NULL;

LSC lsc_Alloc(void) {
    LSC lsc;
    Sint32 i;

    lsc = NULL;
    for (i = 0; i < LSC_OBJ_MAX; i++) {
        if (lsc_obj[i].used == FALSE) {
            lsc = &lsc_obj[i];
            break;
        }
    }
    return lsc;
}

LSC LSC_Create(SJ sj) {
    LSC lsc;
    LSC_CRS crs;
    Sint32 i;

    if (sj == NULL) {
        LSC_CallErrFunc("E2005012801: Illigal parameter=sj (LSC_Create)\n");
        return NULL;
    }
    LSC_LockCrs(&crs);
    lsc = lsc_Alloc();
    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012802: Not enough instance (LSC_Create)\n");
    } else {
        lsc->sj = sj;
        lsc->stat = LSC_STAT_STOP;
        lsc->bsize = SJ_GetNumData(sj, SJ_LIN_FREE) + SJ_GetNumData(sj, SJ_LIN_DATA);
        lsc->bufmin = lsc->bsize * 8 / 10;
        for (i = 0; i < LSC_STM_MAX; i++) {
            lsc->sinfo[i].stat = LSC_STM_STAT_WAIT;
        }
        lsc->used = TRUE;
    }
    LSC_UnlockCrs(&crs);
    return lsc;
}

void LSC_Destroy(LSC lsc) {
    if (lsc != NULL) {
        LSC_Stop(lsc);
        lsc->used = FALSE;
        memset(lsc, 0, sizeof(LSC_OBJ));
    }
}

void LSC_SetStmHndl(LSC lsc, ADXSTM stm) {
    lsc->fp = stm;
}

/* Puts nsct sectors of a file, from ofst on, at the end of the list and returns a number for them,
 * or -1 when the list is full. The name has to stay where it is until the file is loaded,
 * unchanged: see lsc_StatWait. */
Sint32 LSC_EntryFileRange(LSC lsc, Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct) {
    LSC_SINFO *sinfo;
    Sint32 sid;
    Sint32 pre_sid;
    Uint32 len;
    Uint32 i;

    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012803: Illigal parameter lsc=NULL\n");
        return -1;
    }
    if (lsc->nstm >= LSC_STM_MAX) {
        return -1;
    }
    if (fname == NULL) {
        LSC_CallErrFunc("E2005012804: Illigal parameter fname=%s\n", fname);
        return -1;
    }
    pre_sid = lsc->sinfo[(lsc->wpos + (LSC_STM_MAX - 1)) % LSC_STM_MAX].sid;
    if (pre_sid == 0x7FFFFFFF) {
        sid = 0;
    } else {
        sid = pre_sid + 1;
    }
    sinfo = &lsc->sinfo[lsc->wpos];
    sinfo->sid = sid;
    sinfo->fname = fname;
    len = strlen(fname);
    sinfo->fname_sum = 0;
    for (i = 0; i < len; i++) {
        sinfo->fname_sum += (Uint8)fname[i];
    }
    sinfo->ofst = ofst;
    sinfo->fsct = nsct;
    sinfo->dir = dir;
    sinfo->stat = LSC_STM_STAT_WAIT;
    sinfo->rdsct = 0;
    lsc->nstm++;
    lsc->wpos = (lsc->wpos + 1) % LSC_STM_MAX;
    if (lsc->stat == LSC_STAT_WAIT) {
        lsc->stat = LSC_STAT_EXEC;
    }
    return sid;
}

/* Empties the list, if the scheduler is stopped. */
void LSC_ResetEntry(LSC lsc) {
    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012805: Illigal parameter lsc=NULL\n");
        return;
    }
    if (lsc->stat == LSC_STAT_STOP) {
        lsc->wpos = 0;
        lsc->rpos = 0;
        lsc->nstm = 0;
    }
}

void LSC_Start(LSC lsc) {
    LSC_CRS crs;

    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012806: Illigal parameter lsc=NULL\n");
        return;
    }
    LSC_LockCrs(&crs);
    if (lsc->stat != LSC_STAT_STOP) {
        LSC_Stop(lsc);
    }
    if (lsc->nstm > 0) {
        lsc->stat = LSC_STAT_EXEC;
    } else {
        lsc->stat = LSC_STAT_WAIT;
    }
    LSC_UnlockCrs(&crs);
}

void LSC_Stop(LSC lsc) {
    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012807: Illigal parameter lsc=NULL\n");
        return;
    }
    if (lsc->stat != LSC_STAT_STOP) {
        lsc->stat = LSC_STAT_STOP;
        if (lsc->fp != NULL && lsc->rdflg == 1) {
            ADXSTM_Stop(lsc->fp);
            lsc->rdflg = 0;
        }
        lsc->fsct = 0;
        LSC_ResetEntry(lsc);
        lsc->errcnt = 0;
    }
}

/* sw: 1 pauses, anything else goes on. (PS2 0x151CA0) */
void LSC_Pause(LSC lsc, Sint32 sw) {
    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012808: Illigal parameter lsc=NULL\n");
        return;
    }
    if (sw == 1) {
        lsc->pause = TRUE;
    } else {
        lsc->pause = FALSE;
    }
}

void LSC_ExecServer(void) {
    LSC_CRS crs;
    LSC lsc;
    Sint32 i;

    LSC_LockCrs(&crs);
    for (i = 0; i < LSC_OBJ_MAX; i++) {
        lsc = &lsc_obj[i];
        if (lsc->used == TRUE) {
            lsc_ExecHndl(lsc);
        }
    }
    LSC_UnlockCrs(&crs);
}

/* LSC_STAT_* */
Sint32 LSC_GetStat(LSC lsc) {
    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012809: Illigal parameter lsc=NULL\n");
        return -1;
    }
    return lsc->stat;
}

/* Number of files that are not loaded yet. */
Sint32 LSC_GetNumStm(LSC lsc) {
    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012810: Illigal parameter lsc=NULL\n");
        return -1;
    }
    return lsc->nstm;
}

/* The number (see LSC_EntryFileRange) of a file in the list. (PS2 0x151DA0) */
Sint32 LSC_GetStmId(LSC lsc, Sint32 no) {
    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012811: Illigal parameter lsc=NULL\n");
        return -1;
    }
    if (no < 0 || no >= lsc->nstm) {
        LSC_CallErrFunc("E2005012812: Illigal parameter no=%d\n", no);
        return -1;
    }
    return lsc->sinfo[(lsc->rpos + no) % LSC_STM_MAX].sid;
}

/* (PS2 0x151E30) */
Char8 *LSC_GetStmFname(LSC lsc, Sint32 sid) {
    Sint32 i;

    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012813: Illigal parameter lsc=NULL\n");
        return NULL;
    }
    for (i = 0; i < LSC_STM_MAX; i++) {
        if (lsc->sinfo[i].sid == sid) {
            break;
        }
    }
    if (i == LSC_STM_MAX) {
        LSC_CallErrFunc("E2005012814: Can not find stream ID =%d\n", sid);
        return NULL;
    }
    return lsc->sinfo[i].fname;
}

/* LSC_STM_STAT_* (PS2 0x151EC8) */
Sint32 LSC_GetStmStat(LSC lsc, Sint32 sid) {
    Sint32 i;

    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012815: Illigal parameter lsc=NULL\n");
        return -1;
    }
    for (i = 0; i < LSC_STM_MAX; i++) {
        if (lsc->sinfo[i].sid == sid) {
            break;
        }
    }
    if (i == LSC_STM_MAX) {
        LSC_CallErrFunc("E2005012816: Can not find stream ID =%d\n", sid);
        return -1;
    }
    return lsc->sinfo[i].stat;
}

/* Sectors loaded. (PS2 0x151F60) */
Sint32 LSC_GetStmRdSct(LSC lsc, Sint32 sid) {
    Sint32 i;

    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012817: Illigal parameter lsc=NULL\n");
        return 0;
    }
    for (i = 0; i < LSC_STM_MAX; i++) {
        if (lsc->sinfo[i].sid == sid) {
            break;
        }
    }
    if (i == LSC_STM_MAX) {
        LSC_CallErrFunc("E2005012818: Can not find stream ID =%d\n", sid);
        return 0;
    }
    return lsc->sinfo[i].rdsct;
}

/* Loads when the joint has less than min_val bytes. */
void LSC_SetFlowLimit(LSC lsc, Sint32 min_val) {
    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012819: Illigal parameter lsc=NULL\n");
        return;
    }
    if (min_val < 0 || min_val > lsc->bsize) {
        LSC_CallErrFunc("E2005012820: Illigal parameter min_val=%d\n", min_val);
        return;
    }
    lsc->bufmin = min_val;
}

/* (PS2 0x152060) */
Sint32 LSC_GetFlowLimit(LSC lsc) {
    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012821: Illigal parameter lsc=NULL\n");
        return -1;
    }
    return lsc->bufmin;
}

/* The function is called when the last file is loaded. (PS2 0x152090) */
void LSC_EntryChgStatFunc(LSC_STATFN statfn, void *obj1, void *obj2) {
    if (statfn == NULL) {
        lsc_stat_func = NULL;
        lsc_stat_obj1 = NULL;
        lsc_stat_obj2 = NULL;
    } else {
        lsc_stat_func = statfn;
        lsc_stat_obj1 = obj1;
        lsc_stat_obj2 = obj2;
    }
}

void LSC_CallStatFunc(void) {
    if (lsc_stat_func != NULL) {
        lsc_stat_func(lsc_stat_obj1, lsc_stat_obj2);
    }
}

/* flg: 1 loads the files of the list again and again. */
void LSC_SetLpFlg(LSC lsc, Sint32 flg) {
    if (lsc == NULL) {
        LSC_CallErrFunc("E2005012822: Illigal parameter lsc=NULL\n");
        return;
    }
    lsc->lpflg = flg;
}
