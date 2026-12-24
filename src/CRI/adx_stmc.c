/* CRI ADXT (adx_stmc.c): the stream controller. It loads a file or a part of it, sector by sector,
 * into a stream joint. The server (ADXSTM_ExecServer) does all the work: it opens and closes the
 * files, asks the file system for the next sectors when the joint has little data, and passes on
 * what has arrived. The functions with "Nw" in their name only leave a request for it, the others
 * call it until that is done.
 *
 * ADXSTM_ExecFsSvr has its name from Xenoblade Chronicles. Inferred are the names of
 * adxstm_init_cnt, adxstm_lock, adxstm_unlock, adxstm_test_and_set, adxstm_enter and adxstm_leave,
 * and those of adxt_SetNumRetry and all functions adxstm_X that a public function ADXSTM_X calls.
 * They follow ADXT and ADXF, where the messages show such pairs of names. */
#include <string.h>

#include "CRI/adx.h"
#include "CRI/adx_stm.h"
#include "CRI/adx_t.h"
#include "CRI/cvfs.h"
#include "CRI/sj.h"
#include "CRI/svm.h"
#include "layout_check.h"

#define ADXSTM_MAX_OBJ 40
#define ADXSTM_SCT_SIZE 2048
#define ADXSTM_MIN(a, b) ((a) < (b) ? (a) : (b))

/* The names of rtim, fnsct and the members behind eosobj are inferred. */
typedef struct _adxstm_file {
    Sint8 used;                 /* 0x00 */
    Sint8 stat;                 /* 0x01 ADXSTM_STAT_* */
    Sint8 rdflg;                /* 0x02 a read request is running */
    Sint8 rtim;                 /* 0x03 real-time slot (inferred) */
    SJ sj;                      /* 0x04 */
    CVFS fp;                    /* 0x08 */
    Sint32 fofst;               /* 0x0C first sector of the range in the file */
    Sint32 fsize;               /* 0x10 length of the range in bytes */
    Sint32 fnsct;               /* 0x14 and in sectors */
    Sint32 maxsize;             /* 0x18 size of the requested chunk */
    Sint32 minsize;             /* 0x1C level of the buffer below which it is read */
    Sint32 reqsct;              /* 0x20 sectors of the running request */
    SJCK reqck;                 /* 0x24 and its chunk */
    Sint32 rdsct;               /* 0x2C most sectors of a request */
    Sint32 esct;                /* 0x30 sector at which eosfunc is called */
    Sint32 tbyte;               /* 0x34 bytes read in total */
    void (*eosfunc)(void *obj); /* 0x38 */
    void *eosobj;               /* 0x3C */
    Sint32 buf_size;            /* 0x40 */
    Sint8 pause;                /* 0x44 ADXSTM_SetPause */
    Sint8 bind_req;             /* 0x45 */
    Sint8 release_req;          /* 0x46 */
    Sint8 start_req;            /* 0x47 */
    Sint8 stop_req;             /* 0x48 */
    Sint8 bound;                /* 0x49 */
    Uint8 pad4a[2];             /* 0x4A */
    Sint32 errcnt;              /* 0x4C failed reads in a row */
    const Char8 *fname;         /* 0x50 */
    void *dir;                  /* 0x54 */
    Sint32 pos;                 /* 0x58 */
    Uint32 lim_nsct;            /* 0x5C */
} ADXSTM_FILE;

typedef ADXSTM_FILE *ADXSTMF;

CHECK_SIZEOF(ADXSTM_FILE, 0x60);

static Sint32 adxstm_init_cnt = 0;

/* the first controllers are for ADXT, the others for ADXF */
Sint32 adxstmf_rtim_ofst = 0;
Sint32 adxstmf_rtim_num = 24;
Sint32 adxstmf_nrml_ofst = 24;
Sint32 adxstmf_nrml_num = 16;

/* the server is running */
Sint32 adxstmf_execsvr_flg = 0;

/* A controller gives up after this number of failed reads in a row and one more; with a negative
 * number it never does. */
Sint32 adxstmf_num_rtry = 0;

/* reads without a stream joint */
Sint32 adxstm_sj_internal_error_cnt = 0;

ADXSTM_FILE adxstmf_obj[ADXSTM_MAX_OBJ];

ADXSTM adxstm_Create(SJ sj, Sint32 mode);
void adxstm_Destroy(ADXSTM stm);
static void adxstm_BindFileNw(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct);
static void adxstm_BindFile(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct);
static void adxstm_ReleaseFileNw(ADXSTM stm);
static void adxstm_ReleaseFile(ADXSTM stm);
static Sint32 adxstm_GetStat(ADXSTM stm);
static Sint32 adxstm_Seek(ADXSTM stm, Sint32 ofst);
static Sint32 adxstm_Tell(ADXSTM stm);
static Sint32 adxstm_Start(ADXSTM stm);
static Sint32 adxstm_Start2(ADXSTM stm, Sint32 nsct);
static void adxstm_StopNw(ADXSTM stm);
static void adxstm_Stop(ADXSTM stm);
static void adxstm_EntryEosFunc(ADXSTM stm, void (*func)(void *obj), void *obj);
static void adxstm_SetEos(ADXSTM stm, Sint32 esct);
static void adxstm_ExecServer(void);
static void adxstm_ExecFsSvr(void);
static Sint32 adxstm_SetBufSize(ADXSTM stm, Sint32 min, Sint32 max);
static Sint32 adxstm_SetReqRdSize(ADXSTM stm, Sint32 sct);
static Sint32 adxstm_GetFileLen(ADXSTM stm);
static Sint32 adxstm_GetFileSct(ADXSTM stm);
static void adxstm_SetPause(ADXSTM stm, Sint32 sw);
static void adxstm_SetSj(ADXSTM stm, SJ sj);
static void adxt_SetNumRetry(Sint32 num);
static void adxstm_OpenCvfs(ADXSTM stm);

/* (PS2 0x142808, 0x142820, 0x142838) */
static void adxstm_lock(void) {
    SVM_Lock();
}

static void adxstm_unlock(void) {
    SVM_Unlock();
}

static Sint32 adxstm_test_and_set(Sint32 *flag) {
    return SVM_TestAndSet(flag);
}

/* The public functions call these around the function that does the work. They do nothing, on the
 * PlayStation 2 neither. (PS2 0x142850, 0x142858) */
static void adxstm_enter(void) {}

static void adxstm_leave(void) {}

/* The number of controllers for ADXT. (PS2 0x142860) */
void ADXT_SetupRtimeNumStm(Sint32 num) {
    adxstmf_rtim_num = num;
}

/* The number of controllers for ADXF, which are the last ones. (PS2 0x142870) */
void ADXT_SetupNrmlNumStm(Sint32 num) {
    adxstmf_nrml_ofst = ADXSTM_MAX_OBJ - num;
    adxstmf_nrml_num = num;
}

Sint32 ADXSTM_Init(void) {
    if (++adxstm_init_cnt == 1) {
        memset(adxstmf_obj, 0, sizeof(adxstmf_obj));
    }
    return 1;
}

void ADXSTM_Finish(void) {
    if (--adxstm_init_cnt == 0) {
        memset(adxstmf_obj, 0, sizeof(adxstmf_obj));
    }
}

/* The joint is filled whenever it has room. */
static void ADXSTMF_SetupHandleMember(ADXSTMF stmf, CVFS fp, Sint32 fofst, Sint32 fsize, SJ sj) {
    ADXCRS_Lock();
    stmf->stat = ADXSTM_STAT_PREP;
    stmf->rdflg = 0;
    stmf->sj = sj;
    stmf->fp = fp;
    stmf->fofst = fofst;
    stmf->fsize = fsize;
    stmf->fnsct = fsize / ADXSTM_SCT_SIZE;
    if (fsize % ADXSTM_SCT_SIZE > 0) {
        stmf->fnsct++;
    }
    stmf->rdsct = 512;
    stmf->pos = 0;
    stmf->lim_nsct = ADXSTM_NSCT_INF;
    stmf->esct = stmf->fnsct;
    if (stmf->sj != NULL) {
        stmf->buf_size = SJ_GetNumData(sj, SJ_LIN_FREE) + SJ_GetNumData(sj, SJ_LIN_DATA);
        stmf->minsize = stmf->maxsize = stmf->buf_size;
    }
    stmf->pause = 0;
    stmf->used = 1;
    ADXCRS_Unlock();
}

/* Takes a free controller for ADXT; NULL when all are in use. */
static ADXSTMF ADXSTMF_CreateCvfsRt(CVFS fp, Sint32 fofst, Sint32 fsize, SJ sj) {
    ADXSTMF stmf;
    Sint32 no;

    stmf = NULL;
    for (no = 0; no < adxstmf_rtim_num; no++) {
        stmf = &adxstmf_obj[adxstmf_rtim_ofst + no];
        if (stmf->used == 0) {
            break;
        }
    }
    if (no == adxstmf_rtim_num) {
        return NULL;
    }
    ADXSTMF_SetupHandleMember(stmf, fp, fofst, fsize, sj);
    stmf->rtim = 1;
    return stmf;
}

/* The same for ADXF. */
static ADXSTMF ADXSTMF_CreateCvfs(CVFS fp, Sint32 fofst, Sint32 fsize, SJ sj) {
    ADXSTMF stmf;
    Sint32 no;

    stmf = NULL;
    for (no = 0; no < adxstmf_nrml_num; no++) {
        stmf = &adxstmf_obj[adxstmf_nrml_ofst + no];
        if (stmf->used == 0) {
            break;
        }
    }
    if (no == adxstmf_nrml_num) {
        return NULL;
    }
    ADXSTMF_SetupHandleMember(stmf, fp, fofst, fsize, sj);
    stmf->rtim = 0;
    return stmf;
}

ADXSTM ADXSTM_Create(SJ sj, Sint32 mode) {
    ADXSTM ret;

    adxstm_enter();
    ret = adxstm_Create(sj, mode);
    adxstm_leave();
    return ret;
}

/* ADXT gives 0 for mode, ADXF 0x100 and no joint (ADXSTM_SetSj). */
ADXSTM adxstm_Create(SJ sj, Sint32 mode) {
    if (mode < 0x100) {
        return ADXSTMF_CreateCvfsRt(NULL, 0, 0, sj);
    }
    return ADXSTMF_CreateCvfs(NULL, 0, 0, sj);
}

void ADXSTM_Destroy(ADXSTM stm) {
    adxstm_enter();
    adxstm_Destroy(stm);
    adxstm_leave();
}

void adxstm_Destroy(ADXSTM stm) {
    ADXSTMF stmf = stm;

    if (stmf == NULL) {
        return;
    }
    ADXSTM_Stop(stm);
    ADXSTM_ReleaseFile(stm);
    stmf->used = 0;
    memset(stmf, 0, sizeof(ADXSTM_FILE));
}

void ADXSTM_BindFileNw(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct) {
    adxstm_enter();
    adxstm_BindFileNw(stm, fname, dir, ofst, nsct);
    adxstm_leave();
}

/* Asks the server to open a file, of which nsct sectors from ofst on are to be loaded. The name has
 * to stay where it is until then. */
static void adxstm_BindFileNw(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct) {
    ADXSTMF stmf = stm;

    adxstm_lock();
    stmf->fofst = ofst;
    stmf->fsize = nsct * ADXSTM_SCT_SIZE;
    stmf->fnsct = nsct;
    stmf->fname = fname;
    stmf->dir = dir;
    stmf->bind_req = 1;
    adxstm_unlock();
}

void ADXSTM_BindFile(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct) {
    adxstm_enter();
    adxstm_BindFile(stm, fname, dir, ofst, nsct);
    adxstm_leave();
}

static void adxstm_BindFile(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct) {
    ADXSTMF stmf = stm;

    ADXSTM_BindFileNw(stm, fname, dir, ofst, nsct);
    do {
        ADXT_ExecFsSvr();
    } while (stmf->bind_req != 0);
}

void ADXSTM_ReleaseFileNw(ADXSTM stm) {
    adxstm_enter();
    adxstm_ReleaseFileNw(stm);
    adxstm_leave();
}

/* Stops and asks the server to close the file. */
static void adxstm_ReleaseFileNw(ADXSTM stm) {
    ADXSTMF stmf = stm;

    ADXSTM_StopNw(stm);
    adxstm_lock();
    if (stmf->bound == 1) {
        stmf->release_req = 1;
    }
    stmf->bind_req = 0;
    adxstm_unlock();
}

void ADXSTM_ReleaseFile(ADXSTM stm) {
    adxstm_enter();
    adxstm_ReleaseFile(stm);
    adxstm_leave();
}

static void adxstm_ReleaseFile(ADXSTM stm) {
    ADXSTMF stmf = stm;

    ADXSTM_Stop(stm);
    ADXSTM_ReleaseFileNw(stm);
    while (1) {
        if (stmf->bound == 0) {
            break;
        }
        ADXT_ExecFsSvr();
    }
}

Sint32 ADXSTM_GetStat(ADXSTM stm) {
    Sint32 ret;

    adxstm_enter();
    ret = adxstm_GetStat(stm);
    adxstm_leave();
    return ret;
}

/* ADXSTM_STAT_* */
static Sint32 adxstm_GetStat(ADXSTM stm) {
    ADXSTMF stmf = stm;

    return stmf->stat;
}

Sint32 ADXSTM_Seek(ADXSTM stm, Sint32 ofst) {
    Sint32 ret;

    adxstm_enter();
    ret = adxstm_Seek(stm, ofst);
    adxstm_leave();
    return ret;
}

/* The next sector to load, counted from the start of the bound part. Returns it, not above the
 * end. */
static Sint32 adxstm_Seek(ADXSTM stm, Sint32 ofst) {
    ADXSTMF stmf = stm;

    stmf->pos = ofst;
    if (stmf->pos > stmf->fnsct) {
        stmf->pos = stmf->fnsct;
    }
    return stmf->pos;
}

Sint32 ADXSTM_Tell(ADXSTM stm) {
    Sint32 ret;

    adxstm_enter();
    ret = adxstm_Tell(stm);
    adxstm_leave();
    return ret;
}

static Sint32 adxstm_Tell(ADXSTM stm) {
    ADXSTMF stmf = stm;

    if (stmf->fp != NULL) {
        return stmf->pos;
    }
    return 0;
}

void adxstm_start_sub(ADXSTM stm) {
    ADXSTMF stmf = stm;

    stmf->tbyte = 0;
    stmf->errcnt = 0;
    if (stmf->fnsct == 0) {
        stmf->stat = ADXSTM_STAT_END;
    } else {
        stmf->stat = ADXSTM_STAT_EXEC;
    }
    stmf->rdflg = 0;
    stmf->reqck.data = NULL;
    stmf->reqck.len = 0;
    stmf->start_req = 1;
}

Sint32 ADXSTM_Start(ADXSTM stm) {
    Sint32 ret;

    adxstm_enter();
    ret = adxstm_Start(stm);
    adxstm_leave();
    return ret;
}

static Sint32 adxstm_Start(ADXSTM stm) {
    ADXSTMF stmf = stm;

    ADXCRS_Lock();
    adxstm_start_sub(stm);
    stmf->lim_nsct = ADXSTM_NSCT_INF;
    ADXCRS_Unlock();
    return 1;
}

Sint32 ADXSTM_Start2(ADXSTM stm, Sint32 nsct) {
    Sint32 ret;

    adxstm_enter();
    ret = adxstm_Start2(stm, nsct);
    adxstm_leave();
    return ret;
}

/* Loads no more than nsct sectors. */
static Sint32 adxstm_Start2(ADXSTM stm, Sint32 nsct) {
    ADXSTMF stmf = stm;

    ADXCRS_Lock();
    adxstm_start_sub(stm);
    stmf->lim_nsct = nsct;
    ADXCRS_Unlock();
    return 1;
}

void ADXSTM_StopNw(ADXSTM stm) {
    adxstm_enter();
    adxstm_StopNw(stm);
    adxstm_leave();
}

static void adxstm_StopNw(ADXSTM stm) {
    ADXSTMF stmf = stm;

    adxstm_lock();
    if (stmf->stat == ADXSTM_STAT_EXEC && stmf->rdflg == 1) {
        stmf->stop_req = 1;
        if (stmf->start_req == 1) {
            stmf->start_req = 0;
        }
    } else {
        stmf->stat = ADXSTM_STAT_PREP;
    }
    adxstm_unlock();
}

void ADXSTM_Stop(ADXSTM stm) {
    adxstm_enter();
    adxstm_Stop(stm);
    adxstm_leave();
}

static void adxstm_Stop(ADXSTM stm) {
    ADXSTMF stmf = stm;

    if (stmf->fp != NULL && stmf->release_req == 0) {
        cvFsStopTr(stmf->fp);
    }
    adxstm_lock();
    stmf->stat = ADXSTM_STAT_PREP;
    stmf->rdflg = 0;
    stmf->reqck.data = NULL;
    adxstm_unlock();
    ADXSTM_StopNw(stm);
    do {
        ADXT_ExecFsSvr();
    } while (stmf->stat != ADXSTM_STAT_PREP || stmf->reqck.data != NULL);
}

void ADXSTM_EntryEosFunc(ADXSTM stm, void (*func)(void *obj), void *obj) {
    adxstm_enter();
    adxstm_EntryEosFunc(stm, func, obj);
    adxstm_leave();
}

/* The function is called when the sector of ADXSTM_SetEos is reached. */
static void adxstm_EntryEosFunc(ADXSTM stm, void (*func)(void *obj), void *obj) {
    ADXSTMF stmf = stm;

    stmf->eosfunc = func;
    stmf->eosobj = obj;
}

void ADXSTM_SetEos(ADXSTM stm, Sint32 esct) {
    adxstm_enter();
    adxstm_SetEos(stm, esct);
    adxstm_leave();
}

/* A negative number stands for the end of the bound part. */
static void adxstm_SetEos(ADXSTM stm, Sint32 esct) {
    ADXSTMF stmf = stm;

    if (esct >= 0) {
        stmf->esct = esct;
    } else {
        stmf->esct = stmf->fnsct;
    }
}

void adxstm_sj_internal_error(void) {
    adxstm_sj_internal_error_cnt++;
}

/* ADXSTM_STAT_EXEC: passes on what a read has brought, or starts the next one when the joint has
 * less than minsize bytes. It never reads across the sector of ADXSTM_SetEos, so that eosfunc can
 * change the position there. */
void adxstmf_stat_exec(ADXSTMF stmf) {
    SJ sj;
    Sint32 stat;
    Sint32 rbyte;
    Sint32 fnsct;
    Sint32 nsct;
    Sint32 n;
    SJCK ck;
    SJCK ck2;
    SJCK rdck;

    sj = stmf->sj;
    stat = cvFsGetStat(stmf->fp);
    adxstm_lock();
    if (stmf->rdflg == 1) {
        if (stat == CVE_FS_ST_COMPLETE) {
            stmf->rdflg = 0;
            adxstm_unlock();
            rbyte = stmf->reqsct * ADXSTM_SCT_SIZE;
            SJ_SplitChunk(&stmf->reqck, rbyte, &ck, &ck2);
            SJ_PutChunk(sj, SJ_LIN_DATA, &ck);
            SJ_UngetChunk(sj, SJ_LIN_FREE, &ck2);
            stmf->pos += stmf->reqsct;
            stmf->tbyte += rbyte;
            stmf->reqck.data = NULL;
            stmf->reqck.len = 0;
            fnsct = stmf->fnsct;
            if (stmf->pos == stmf->esct && stmf->eosfunc != NULL) {
                stmf->eosfunc(stmf->eosobj);
            }
            if (stmf->pos >= fnsct) {
                stmf->stat = ADXSTM_STAT_END;
            } else if ((Uint32)stmf->tbyte / ADXSTM_SCT_SIZE >= stmf->lim_nsct &&
                       stmf->lim_nsct < ADXSTM_NSCT_INF) {
                stmf->stat = ADXSTM_STAT_END;
            }
            stmf->errcnt = 0;
        } else if (stat == CVE_FS_ST_ERR) {
            stmf->rdflg = 0;
            adxstm_unlock();
            SJ_UngetChunk(sj, SJ_LIN_FREE, &stmf->reqck);
            stmf->reqck.data = NULL;
            stmf->reqck.len = 0;
            if (adxstmf_num_rtry >= 0 && stmf->errcnt > adxstmf_num_rtry) {
                stmf->stat = ADXSTM_STAT_ERROR;
            } else if (stmf->errcnt < 0x7FFFFFFF) {
                stmf->errcnt++;
            }
        } else {
            adxstm_unlock();
        }
        return;
    }
    stmf->rdflg = 1;
    stmf->reqck.data = NULL;
    stmf->reqck.len = 0;
    adxstm_unlock();
    if (stmf->pause == 1 || stmf->stop_req == 1) {
        stmf->rdflg = 0;
        return;
    }
    if (stmf->fnsct == 0) {
        stmf->rdflg = 0;
        stmf->reqsct = 0;
        stmf->stat = ADXSTM_STAT_END;
        return;
    }
    if (sj == NULL || sj->vtbl == NULL) {
        stmf->rdflg = 0;
        adxstm_sj_internal_error();
        return;
    }
    if (stmf->buf_size - SJ_GetNumData(sj, SJ_LIN_FREE) >= stmf->minsize) {
        stmf->rdflg = 0;
        return;
    }
    SJ_GetChunk(sj, SJ_LIN_FREE, stmf->maxsize, &rdck);
    n = rdck.len / ADXSTM_SCT_SIZE;
    n = ADXSTM_MIN(n, stmf->esct - stmf->pos);
    n = ADXSTM_MIN(n, stmf->fnsct - stmf->pos);
    nsct = ADXSTM_MIN(n, stmf->rdsct);
    cvFsSeek(stmf->fp, stmf->fofst + stmf->pos, CVE_FS_SK_SET);
    if (stmf->lim_nsct != ADXSTM_NSCT_INF) {
        n = stmf->lim_nsct - stmf->tbyte / ADXSTM_SCT_SIZE;
        if (nsct < n) {
            n = nsct;
        }
        nsct = n;
    }
    stmf->reqsct = cvFsReqRd(stmf->fp, nsct, rdck.data);
    stmf->reqck.data = rdck.data;
    stmf->reqck.len = rdck.len;
    if (stmf->reqsct <= 0) {
        SJ_UngetChunk(sj, SJ_LIN_FREE, &stmf->reqck);
        stmf->reqck.data = NULL;
        stmf->reqck.len = 0;
        stmf->rdflg = 0;
        if (cvFsGetStat(stmf->fp) == CVE_FS_ST_ERR) {
            if (adxstmf_num_rtry >= 0 && stmf->errcnt > adxstmf_num_rtry) {
                stmf->stat = ADXSTM_STAT_ERROR;
            } else if (stmf->errcnt < 0x7FFFFFFF) {
                stmf->errcnt++;
            }
        }
    }
}

/* Does what was asked for as soon as no read is running, then goes on loading. The bound part of a
 * file is cut off at its end. */
void ADXSTMF_ExecHndl(ADXSTMF stmf) {
    CVFS fp;
    Sint32 fnsct;
    Sint32 fsize;

    if (stmf->rdflg == 0) {
        if (stmf->stop_req == 1) {
            stmf->stop_req = 0;
            if (stmf->start_req == 0) {
                stmf->stat = ADXSTM_STAT_PREP;
            }
        }
        if (stmf->release_req == 1) {
            fp = stmf->fp;
            if (fp != NULL) {
                stmf->fp = NULL;
                cvFsClose(fp);
            }
            stmf->release_req = 0;
            stmf->bound = 0;
        }
        adxstm_lock();
        if (stmf->bind_req == 1) {
            stmf->bound = 1;
            adxstm_unlock();
            if (stmf->fp == NULL) {
                fp = cvFsOpen(stmf->fname, stmf->dir, CVE_FS_OP_READ);
                stmf->fp = fp;
                if (fp == NULL) {
                    ADXERR_CallErrFunc2("E02110501 adxstmf_stat_exec: can't open ", stmf->fname);
                    stmf->stat = ADXSTM_STAT_ERROR;
                    stmf->bound = 0;
                    stmf->bind_req = 0;
                    return;
                }
                cvFsSeek(stmf->fp, 0, CVE_FS_SK_END);
                fnsct = cvFsTell(stmf->fp);
                if (stmf->dir == NULL) {
                    fsize = cvFsGetFileSize(stmf->fname);
                } else {
                    fsize = fnsct * ADXSTM_SCT_SIZE;
                }
                cvFsSeek(stmf->fp, 0, CVE_FS_SK_SET);
                if (stmf->fsize == ADXSTM_NSCT_INF * ADXSTM_SCT_SIZE) {
                    stmf->fsize = fsize;
                    stmf->fnsct = fnsct;
                }
                if (stmf->fofst > fnsct) {
                    stmf->fofst = fnsct;
                }
                if (stmf->fnsct + stmf->fofst > fnsct) {
                    stmf->fnsct = fnsct - stmf->fofst;
                    stmf->fsize = stmf->fnsct * ADXSTM_SCT_SIZE;
                }
                ADXSTM_Seek(stmf, 0);
                stmf->bind_req = 0;
            }
        } else {
            adxstm_unlock();
        }
        if (stmf->start_req == 1) {
            stmf->start_req = 0;
        }
    }
    if (stmf->stat == ADXSTM_STAT_EXEC && stmf->bound == 1) {
        adxstmf_stat_exec(stmf);
    }
}

void ADXSTM_ExecServer(void) {
    adxstm_enter();
    adxstm_ExecServer();
    adxstm_leave();
}

static void adxstm_ExecServer(void) {
    Sint32 no;

    if (adxstm_test_and_set(&adxstmf_execsvr_flg) == 0) {
        return;
    }
    for (no = 0; no < ADXSTM_MAX_OBJ; no++) {
        if (adxstmf_obj[no].used == 1) {
            ADXSTMF_ExecHndl(&adxstmf_obj[no]);
        }
    }
    adxstmf_execsvr_flg = 0;
}

void ADXSTM_ExecFsSvr(void) {
    adxstm_enter();
    adxstm_ExecFsSvr();
    adxstm_leave();
}

static void adxstm_ExecFsSvr(void) {
    cvFsExecServer();
}

Sint32 ADXSTM_SetBufSize(ADXSTM stm, Sint32 min, Sint32 max) {
    Sint32 ret;

    adxstm_enter();
    ret = adxstm_SetBufSize(stm, min, max);
    adxstm_leave();
    return ret;
}

/* Loads when the joint has less than min bytes, and no more than max bytes at once. */
static Sint32 adxstm_SetBufSize(ADXSTM stm, Sint32 min, Sint32 max) {
    ADXSTMF stmf = stm;

    stmf->minsize = min;
    stmf->maxsize = max;
    return 1;
}

Sint32 ADXSTM_SetReqRdSize(ADXSTM stm, Sint32 sct) {
    Sint32 ret;

    adxstm_enter();
    ret = adxstm_SetReqRdSize(stm, sct);
    adxstm_leave();
    return ret;
}

/* Loads no more than sct sectors at once. */
static Sint32 adxstm_SetReqRdSize(ADXSTM stm, Sint32 sct) {
    ADXSTMF stmf = stm;

    stmf->rdsct = sct;
    return 1;
}

/* The linker dropped this function, the next one and ADXSTM_OpenCvfs together with the functions of
 * adx_fs.c that call them. (PS2 0x143C80) */
Sint32 ADXSTM_GetFileLen(ADXSTM stm) {
    Sint32 ret;

    adxstm_enter();
    ret = adxstm_GetFileLen(stm);
    adxstm_leave();
    return ret;
}

/* Size of the bound part in bytes. */
static Sint32 adxstm_GetFileLen(ADXSTM stm) {
    ADXSTMF stmf = stm;

    return stmf->fsize;
}

/* (PS2 0x143CC0) */
Sint32 ADXSTM_GetFileSct(ADXSTM stm) {
    Sint32 ret;

    adxstm_enter();
    ret = adxstm_GetFileSct(stm);
    adxstm_leave();
    return ret;
}

/* Size of the bound part in sectors. */
static Sint32 adxstm_GetFileSct(ADXSTM stm) {
    ADXSTMF stmf = stm;

    return stmf->fnsct;
}

void ADXSTM_SetPause(ADXSTM stm, Sint32 sw) {
    adxstm_enter();
    adxstm_SetPause(stm, sw);
    adxstm_leave();
}

/* 1: starts no more reads. */
static void adxstm_SetPause(ADXSTM stm, Sint32 sw) {
    ADXSTMF stmf = stm;

    stmf->pause = sw;
}

void ADXSTM_SetSj(ADXSTM stm, SJ sj) {
    adxstm_enter();
    adxstm_SetSj(stm, sj);
    adxstm_leave();
}

/* The new joint is filled whenever it has room. */
static void adxstm_SetSj(ADXSTM stm, SJ sj) {
    ADXSTMF stmf = stm;

    stmf->sj = sj;
    ADXCRS_Lock();
    stmf->buf_size = SJ_GetNumData(sj, SJ_LIN_FREE) + SJ_GetNumData(sj, SJ_LIN_DATA);
    ADXCRS_Unlock();
    stmf->minsize = stmf->maxsize = stmf->buf_size;
}

void ADXT_SetNumRetry(Sint32 num) {
    ADXCRS_Enter();
    adxt_SetNumRetry(num);
    ADXCRS_Leave();
}

/* Sets how often a controller repeats a failed read (adxstmf_num_rtry). (PS2 0x1440D0) */
static void adxt_SetNumRetry(Sint32 num) {
    adxstmf_num_rtry = num;
}

/* (PS2 0x1441B0) */
void ADXSTM_OpenCvfs(ADXSTM stm) {
    adxstm_enter();
    adxstm_OpenCvfs(stm);
    adxstm_leave();
}

/* Opens the bound file again if it is closed. */
static void adxstm_OpenCvfs(ADXSTM stm) {
    ADXSTMF stmf = stm;

    if (stmf->fname == NULL || stmf->fp != NULL) {
        return;
    }
    stmf->bind_req = 1;
    do {
        if (adxstm_test_and_set(&adxstmf_execsvr_flg) == 1) {
            ADXSTMF_ExecHndl(stmf);
            adxstmf_execsvr_flg = 0;
        }
    } while (stmf->bind_req != 0);
}
