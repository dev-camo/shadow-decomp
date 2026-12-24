/* CRI ADX stream controller (adx_stmc.c, ADXSTM): keeps one file range flowing from the CVFS into a
 * ring-buffer stream joint. A controller is bound to a file (name, device, sector offset/count),
 * started, and then every file-server pass issues one asynchronous sector read when the ring is
 * below its refill level and publishes completed reads as DATA chunks. Bind/release/stop requests
 * are deferred to the server pass so the callers never block on the DVD; the blocking variants pump
 * ADXT_ExecFsSvr until the request has settled. 40 controllers: 24 real-time (ADXT streams), 16
 * normal (ADXF files).
 *
 * Source from the RE4 GameCube decompilation, structured after The World Ends With You's
 * adx_stmc.c (public ADXSTM_* entries over adxstm_* workers). The file is compiled with
 * -inline noauto: only the `inline` helpers are expanded.
 */
#include <string.h>

#include "CRI/adx.h"
#include "CRI/adx_stm.h"
#include "CRI/adx_t.h"
#include "CRI/cvfs.h"
#include "CRI/sj.h"
#include "CRI/svm.h"
#include "layout_check.h"

#define ADXSTM_MAX_OBJ 40
#define ADXSTM_SCT_SHIFT 11
#define ADXSTM_SCT_SIZE 2048
#define ADXSTM_MIN(a, b) ((a) < (b) ? (a) : (b))

typedef struct ADXSTM_OBJ {
    Sint8 used;                  /* 0x00 */
    Sint8 stat;                  /* 0x01 */
    Sint8 rd_flg;                /* 0x02 read request outstanding */
    Sint8 rtim;                  /* 0x03 real-time slot */
    SJ sj;                       /* 0x04 */
    CVFS_OBJ *fs;                /* 0x08 */
    Sint32 ofst;                 /* 0x0C file offset (sectors) */
    Sint32 fsize;                /* 0x10 bytes */
    Sint32 nsct;                 /* 0x14 */
    Sint32 rd_max;               /* 0x18 chunk request size */
    Sint32 rd_min;               /* 0x1C buffer level below which reads are issued */
    Sint32 rd_nsct;              /* 0x20 sectors of the outstanding request */
    SJCK ck;                     /* 0x24 */
    Sint32 rd_lim;               /* 0x2C sectors per request */
    Sint32 eos_nsct;             /* 0x30 */
    Sint32 rd_byte;              /* 0x34 total bytes read */
    void (*eos_func)(void *obj); /* 0x38 */
    void *eos_obj;               /* 0x3C */
    Sint32 buf_size;             /* 0x40 */
    Sint8 pause;                 /* 0x44 ADXSTM_SetPause */
    Sint8 bind_req;              /* 0x45 */
    Sint8 release_req;           /* 0x46 */
    Sint8 start_req;             /* 0x47 */
    Sint8 stop_req;              /* 0x48 */
    Sint8 bound;                 /* 0x49 */
    Uint8 pad4a[2];              /* 0x4A */
    Sint32 rtry_cnt;             /* 0x4C */
    const Char8 *fname;          /* 0x50 */
    void *dir;                   /* 0x54 */
    Sint32 pos;                  /* 0x58 */
    Uint32 lim_nsct;             /* 0x5C */
} ADXSTM_OBJ;
CHECK_SIZEOF(ADXSTM_OBJ, 0x60);

static Sint32 adxstm_init_cnt = 0; /* name inferred */
static Sint32 adxstmf_rtim_ofst = 0;
static Sint32 adxstmf_rtim_num = 24;
static Sint32 adxstmf_nrml_ofst = 24;
static Sint32 adxstmf_nrml_num = 16;
Sint32 adxstmf_execsvr_flg = 0;
Sint32 adxstmf_num_rtry = 0;
static Sint32 adxstm_sj_internal_error_cnt = 0;
ADXSTM_OBJ adxstmf_obj[ADXSTM_MAX_OBJ];

void ADXSTMF_ExecHndl(ADXSTM stm);
void adxstmf_stat_exec(ADXSTM stm);

/* Gives the controller a new stream joint; the read policy becomes the joint's whole size. */
void ADXSTM_SetSj(ADXSTM stm, SJ sj) {
    stm->sj = sj;
    ADXCRS_Lock();
    stm->buf_size = SJ_GetNumData(sj, SJ_LIN_FREE) + SJ_GetNumData(sj, SJ_LIN_DATA);
    ADXCRS_Unlock();
    stm->rd_min = stm->rd_max = stm->buf_size;
}

/* Pauses (no new reads are issued) or resumes the controller. */
void ADXSTM_SetPause(ADXSTM stm, Sint32 sw) {
    stm->pause = sw;
}

/* Sectors per read request. */
Sint32 ADXSTM_SetReqRdSize(ADXSTM stm, Sint32 nsct) {
    stm->rd_lim = nsct;
    return 1;
}

/* Sets the read policy in bytes: issue a read when less than `min_nsct` bytes are buffered, and ask
 * the stream joint for at most `max_nsct` bytes per request (ADXT passes sectors << 11). */
Sint32 ADXSTM_SetBufSize(ADXSTM stm, Sint32 min_nsct, Sint32 max_nsct) {
    stm->rd_min = min_nsct;
    stm->rd_max = max_nsct;
    return 1;
}

/* Runs one CVFS server pass (name unknown). */
void fn_803BF934(void) {
    cvFsExecServer();
}

/* File-server pass: runs ADXSTMF_ExecHndl on every live controller; a test-and-set flag rejects
 * re-entry. Called twice per ADXT_ExecFsSvr. */
static inline void adxstm_ExecServer(void) {
    Sint32 i;

    if (SVM_TestAndSet(&adxstmf_execsvr_flg) == 0) {
        return;
    }
    for (i = 0; i < ADXSTM_MAX_OBJ; i++) {
        if (adxstmf_obj[i].used == 1) {
            ADXSTMF_ExecHndl(&adxstmf_obj[i]);
        }
    }
    adxstmf_execsvr_flg = 0;
}

void ADXSTM_ExecServer(void) {
    adxstm_ExecServer();
}

/* Per-controller step of the deferred (no-wait) requests once no read is in flight: stop_req ->
 * PREP, release_req -> cvFsClose, bind_req -> cvFsOpen the bound file, measure it (whole file when
 * the range was "infinite", clamp ofst/nsct to the file) and rewind; then, in EXEC and bound, run
 * the reading state (adxstmf_stat_exec). */
void ADXSTMF_ExecHndl(ADXSTM stm) {
    void *fs;
    Sint32 fnsct;
    Sint32 fsize;

    if (stm->rd_flg == 0) {
        if (stm->stop_req == 1) {
            stm->stop_req = 0;
            if (stm->start_req == 0) {
                stm->stat = ADXSTM_STAT_PREP;
            }
        }
        if (stm->release_req == 1) {
            fs = stm->fs;
            if (fs != 0) {
                stm->fs = 0;
                cvFsClose(fs);
            }
            stm->release_req = 0;
            stm->bound = 0;
        }
        SVM_Lock();
        if (stm->bind_req == 1) {
            stm->bound = 1;
            SVM_Unlock();
            if (stm->fs == 0) {
                fs = cvFsOpen(stm->fname, stm->dir, 0);
                stm->fs = fs;
                if (fs == 0) {
                    ADXERR_CallErrFunc2("E02110501 adxstmf_stat_exec: can't open ", stm->fname);
                    stm->stat = ADXSTM_STAT_ERROR;
                    stm->bound = 0;
                    stm->bind_req = 0;
                    return;
                }
                cvFsSeek(stm->fs, 0, CVFS_SEEK_END);
                fnsct = cvFsTell(stm->fs);
                if (stm->dir == 0) {
                    fsize = cvFsGetFileSize(stm->fname);
                } else {
                    fsize = fnsct << ADXSTM_SCT_SHIFT;
                }
                cvFsSeek(stm->fs, 0, CVFS_SEEK_SET);
                if (stm->fsize == (ADXSTM_NSCT_INF << ADXSTM_SCT_SHIFT)) {
                    stm->fsize = fsize;
                    stm->nsct = fnsct;
                }
                if (stm->ofst > fnsct) {
                    stm->ofst = fnsct;
                }
                if (stm->nsct + stm->ofst > fnsct) {
                    stm->nsct = fnsct - stm->ofst;
                    stm->fsize = stm->nsct << ADXSTM_SCT_SHIFT;
                }
                stm->pos = 0;
                if (stm->pos > stm->nsct) {
                    stm->pos = stm->nsct;
                }
                stm->bind_req = 0;
            }
        } else {
            SVM_Unlock();
        }
        if (stm->start_req == 1) {
            stm->start_req = 0;
        }
    }
    if (stm->stat == ADXSTM_STAT_EXEC && stm->bound == 1) {
        adxstmf_stat_exec(stm);
    }
}

/* A failed CVFS read: counts a retry until the count exceeds adxstmf_num_rtry. With the default 0,
 * the first failure only raises the count to 1 and the second consecutive failure goes to
 * ADXSTM_STAT_ERROR (a successful read resets the count). */
static inline void adxstmf_retry(ADXSTM stm) {
    if (0 <= adxstmf_num_rtry && stm->rtry_cnt > adxstmf_num_rtry) {
        stm->stat = ADXSTM_STAT_ERROR;
    } else if (stm->rtry_cnt < 0x7FFFFFFF) {
        stm->rtry_cnt++;
    }
}

/* The reading state: if a request is outstanding, on CVFS completion publish the sectors read as
 * DATA in the stream joint, advance pos, fire the end-of-stream callback at eos_nsct and go to END
 * at the range end or the read limit; on CVFS error give the chunk back and retry. Otherwise, when
 * the ring holds less than rd_min bytes, take a FREE chunk (<= rd_max), clamp to eos/range/rd_lim
 * (0x200 sectors) and issue cvFsReqRd at ofst + pos. */
void adxstmf_stat_exec(ADXSTM stm) {
    SJ sj;
    Sint32 fstat;
    Sint32 nbyte;
    Sint32 nsct;
    Sint32 rd;
    Sint32 n;
    SJCK ck1;
    SJCK ck2;
    SJCK ck;

    sj = stm->sj;
    fstat = cvFsGetStat(stm->fs);
    SVM_Lock();
    if (stm->rd_flg == 1) {
        if (fstat == CVFS_STAT_COMPLETE) {
            stm->rd_flg = 0;
            SVM_Unlock();
            nbyte = stm->rd_nsct << ADXSTM_SCT_SHIFT;
            SJ_SplitChunk(&stm->ck, nbyte, &ck1, &ck2);
            SJ_PutChunk(sj, SJ_LIN_DATA, &ck1);
            SJ_UngetChunk(sj, SJ_LIN_FREE, &ck2);
            stm->pos += stm->rd_nsct;
            stm->rd_byte += nbyte;
            stm->ck.data = 0;
            stm->ck.len = 0;
            nsct = stm->nsct;
            if (stm->pos == stm->eos_nsct && stm->eos_func != 0) {
                stm->eos_func(stm->eos_obj);
            }
            if (stm->pos >= nsct) {
                stm->stat = ADXSTM_STAT_END;
            } else if ((Uint32)stm->rd_byte >> ADXSTM_SCT_SHIFT >= stm->lim_nsct &&
                       stm->lim_nsct < ADXSTM_NSCT_INF) {
                stm->stat = ADXSTM_STAT_END;
            }
            stm->rtry_cnt = 0;
        } else if (fstat == CVFS_STAT_ERROR) {
            stm->rd_flg = 0;
            SVM_Unlock();
            SJ_UngetChunk(sj, SJ_LIN_FREE, &stm->ck);
            stm->ck.data = 0;
            stm->ck.len = 0;
            adxstmf_retry(stm);
        } else {
            SVM_Unlock();
        }
        return;
    }
    stm->rd_flg = 1;
    stm->ck.data = 0;
    stm->ck.len = 0;
    SVM_Unlock();
    if (stm->pause == 1 || stm->stop_req == 1) {
        stm->rd_flg = 0;
        return;
    }
    if (stm->nsct == 0) {
        stm->rd_flg = 0;
        stm->rd_nsct = 0;
        stm->stat = ADXSTM_STAT_END;
        return;
    }
    if (sj == 0 || sj->vtbl == 0) {
        stm->rd_flg = 0;
        adxstm_sj_internal_error_cnt++;
        return;
    }
    if (stm->buf_size - SJ_GetNumData(sj, SJ_LIN_FREE) >= stm->rd_min) {
        stm->rd_flg = 0;
        return;
    }
    SJ_GetChunk(sj, SJ_LIN_FREE, stm->rd_max, &ck);
    n = ck.len / ADXSTM_SCT_SIZE;
    n = ADXSTM_MIN(n, stm->eos_nsct - stm->pos);
    n = ADXSTM_MIN(n, stm->nsct - stm->pos);
    rd = ADXSTM_MIN(n, stm->rd_lim);
    cvFsSeek(stm->fs, stm->ofst + stm->pos, CVFS_SEEK_SET);
    if (stm->lim_nsct != ADXSTM_NSCT_INF) {
        n = stm->lim_nsct - stm->rd_byte / ADXSTM_SCT_SIZE;
        if (rd < n) {
            n = rd;
        }
        rd = n;
    }
    stm->rd_nsct = cvFsReqRd(stm->fs, rd, ck.data);
    stm->ck.data = ck.data;
    stm->ck.len = ck.len;
    if (stm->rd_nsct <= 0) {
        SJ_UngetChunk(sj, SJ_LIN_FREE, &stm->ck);
        stm->ck.data = 0;
        stm->ck.len = 0;
        stm->rd_flg = 0;
        if (cvFsGetStat(stm->fs) == CVFS_STAT_ERROR) {
            adxstmf_retry(stm);
        }
    }
}

/* Sector count at which eos_func fires (ADXT uses 25 sectors before the end to arm the loop/link
 * trap); negative = the range end. */
void ADXSTM_SetEos(ADXSTM stm, Sint32 nsct) {
    if (nsct >= 0) {
        stm->eos_nsct = nsct;
    } else {
        stm->eos_nsct = stm->nsct;
    }
}

/* Registers the end-of-stream callback (func(obj)). */
void ADXSTM_EntryEosFunc(ADXSTM stm, void (*func)(void *obj), void *obj) {
    stm->eos_func = func;
    stm->eos_obj = obj;
}

/* Non-blocking stop: defers to the server if a read is in flight (stop_req), else PREP at once. */
static inline void adxstm_stop_nw(ADXSTM stm) {
    SVM_Lock();
    if (stm->stat == ADXSTM_STAT_EXEC && stm->rd_flg == 1) {
        stm->stop_req = 1;
        if (stm->start_req == 1) {
            stm->start_req = 0;
        }
    } else {
        stm->stat = ADXSTM_STAT_PREP;
    }
    SVM_Unlock();
}

/* Blocking stop: cancels the CVFS transfer, forces PREP and pumps ADXT_ExecFsSvr until the
 * controller has settled with no chunk held. */
static inline void adxstm_stop(ADXSTM stm) {
    if (stm->fs != 0 && stm->release_req == 0) {
        cvFsStopTr(stm->fs);
    }
    SVM_Lock();
    stm->stat = ADXSTM_STAT_PREP;
    stm->rd_flg = 0;
    stm->ck.data = 0;
    SVM_Unlock();
    adxstm_stop_nw(stm);
    do {
        ADXT_ExecFsSvr();
    } while (stm->stat != ADXSTM_STAT_PREP || stm->ck.data != 0);
}

/* Non-blocking unbind: stop, then ask the server to close the CVFS file (release_req). */
static inline void adxstm_release_nw(ADXSTM stm) {
    adxstm_stop_nw(stm);
    SVM_Lock();
    if (stm->bound == 1) {
        stm->release_req = 1;
    }
    stm->bind_req = 0;
    SVM_Unlock();
}

/* Blocking unbind: stop, request the release and pump the file server until `bound` clears. */
static inline void adxstm_release(ADXSTM stm) {
    adxstm_stop(stm);
    adxstm_release_nw(stm);
    for (;;) {
        if (stm->bound == 0) {
            break;
        }
        ADXT_ExecFsSvr();
    }
}

/* Blocking stop (adxstm_stop). */
void ADXSTM_Stop(ADXSTM stm) {
    adxstm_stop(stm);
}

/* Non-blocking stop (adxstm_stop_nw). */
void ADXSTM_StopNw(ADXSTM stm) {
    adxstm_stop_nw(stm);
}

/* Starts streaming the bound range with a read limit of nsct sectors. */
Sint32 ADXSTM_Start2(ADXSTM stm, Sint32 nsct) {
    ADXCRS_Lock();
    stm->rd_byte = 0;
    stm->rtry_cnt = 0;
    if (stm->nsct == 0) {
        stm->stat = ADXSTM_STAT_END;
    } else {
        stm->stat = ADXSTM_STAT_EXEC;
    }
    stm->rd_flg = 0;
    stm->ck.data = 0;
    stm->ck.len = 0;
    stm->start_req = 1;
    stm->lim_nsct = nsct;
    ADXCRS_Unlock();
    return 1;
}

/* Starts streaming the bound range: clears the byte/retry counters and the read limit, EXEC (or END
 * for an empty range); the actual open happens in the next server pass. */
Sint32 ADXSTM_Start(ADXSTM stm) {
    ADXCRS_Lock();
    stm->rd_byte = 0;
    stm->rtry_cnt = 0;
    if (stm->nsct == 0) {
        stm->stat = ADXSTM_STAT_END;
    } else {
        stm->stat = ADXSTM_STAT_EXEC;
    }
    stm->rd_flg = 0;
    stm->ck.data = 0;
    stm->ck.len = 0;
    stm->start_req = 1;
    stm->lim_nsct = ADXSTM_NSCT_INF;
    ADXCRS_Unlock();
    return 1;
}

/* Current position in sectors from the range start (0 when no file is open). */
Sint32 ADXSTM_Tell(ADXSTM stm) {
    if (stm->fs != 0) {
        return stm->pos;
    }
    return 0;
}

/* Sets the position in sectors (clamped to the range length); the next read starts there. */
Sint32 ADXSTM_Seek(ADXSTM stm, Sint32 pos) {
    stm->pos = pos;
    if (stm->pos > stm->nsct) {
        stm->pos = stm->nsct;
    }
    return stm->pos;
}

/* ADXSTM_STAT_STOP/PREP/EXEC/END/ERROR. */
Sint32 ADXSTM_GetStat(ADXSTM stm) {
    return stm->stat;
}

/* Blocking unbind of the file (adxstm_release). */
void ADXSTM_ReleaseFile(ADXSTM stm) {
    adxstm_release(stm);
}

/* Non-blocking unbind (adxstm_release_nw). */
void ADXSTM_ReleaseFileNw(ADXSTM stm) {
    adxstm_release_nw(stm);
}

/* Blocking bind: records the file like ADXSTM_BindFileNw and pumps the file server until it is
 * open. */
void ADXSTM_BindFile(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct) {
    SVM_Lock();
    stm->ofst = ofst;
    stm->fsize = nsct << ADXSTM_SCT_SHIFT;
    stm->nsct = nsct;
    stm->fname = fname;
    stm->dir = dir;
    stm->bind_req = 1;
    SVM_Unlock();
    do {
        ADXT_ExecFsSvr();
    } while (stm->bind_req != 0);
}

/* Records the file to stream (`fname` on CVFS device `dir`, `ofst`/`nsct` in sectors; nsct
 * ADXSTM_NSCT_INF = whole file) and asks the server to open it (bind_req). */
void ADXSTM_BindFileNw(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct) {
    SVM_Lock();
    stm->ofst = ofst;
    stm->fsize = nsct << ADXSTM_SCT_SHIFT;
    stm->nsct = nsct;
    stm->fname = fname;
    stm->dir = dir;
    stm->bind_req = 1;
    SVM_Unlock();
}

/* Stops and unbinds the controller (blocking) and clears the slot. */
void adxstm_Destroy(ADXSTM stm) {
    if (stm == 0) {
        return;
    }
    adxstm_stop(stm);
    adxstm_release(stm);
    stm->used = 0;
    memset(stm, 0, sizeof(ADXSTM_OBJ));
}

/* Destroys a controller (adxstm_Destroy). */
void ADXSTM_Destroy(ADXSTM stm) {
    adxstm_Destroy(stm);
}

/* Takes a free slot in the given part of adxstmf_obj (real-time slots 0..23, normal 24..39): PREP,
 * unbound, 0x200-sector request limit, read policy = the whole stream joint size. */
static inline ADXSTM adxstmf_create(SJ sj, Sint32 ofst, Sint32 num, Sint32 rtim) {
    ADXSTM stm = 0;
    Sint32 i;

    for (i = 0; i < num; i++) {
        /* Matching workaround: the slot index is converted to unsigned. The original most likely
         * scaled the slot offset with unsigned arithmetic (a byte offset times sizeof, which is
         * unsigned): it steps the 96-byte offset after the `used` test and branch, while with a
         * signed index the compiler
         * hoists the increment above the load of `used` (4 words per expansion of this helper, 8
         * in adxstm_Create). Indexed, pointer-stepped, `ofst + i`, `adxstmf_obj + ofst` and an
         * unsigned parameter were measured and do not match. Revisit when the original slot
         * search is found. */
        stm = &adxstmf_obj[(Uint32)ofst];
        if (stm->used == 0) {
            break;
        }
        ofst++;
    }
    if (i == num) {
        return 0;
    }
    ADXCRS_Lock();
    stm->stat = ADXSTM_STAT_PREP;
    stm->rd_flg = 0;
    stm->sj = sj;
    stm->fs = 0;
    stm->ofst = 0;
    stm->fsize = 0;
    stm->nsct = 0;
    stm->rd_lim = 0x200;
    stm->pos = 0;
    stm->lim_nsct = ADXSTM_NSCT_INF;
    stm->eos_nsct = stm->nsct;
    if (stm->sj != 0) {
        stm->buf_size = SJ_GetNumData(sj, SJ_LIN_FREE) + SJ_GetNumData(sj, SJ_LIN_DATA);
        stm->rd_min = stm->rd_max = stm->buf_size;
    }
    stm->pause = 0;
    stm->used = 1;
    ADXCRS_Unlock();
    stm->rtim = rtim;
    return stm;
}

/* Creates a stream controller writing into `sj`; mode < 0x100 takes a real-time slot (ADXT), higher
 * modes a normal slot. ADXF creates one with sj 0 and supplies the joint per read. */
ADXSTM adxstm_Create(SJ sj, Sint32 mode) {
    if (mode < 0x100) {
        return adxstmf_create(sj, adxstmf_rtim_ofst, adxstmf_rtim_num, 1);
    }
    return adxstmf_create(sj, adxstmf_nrml_ofst, adxstmf_nrml_num, 0);
}

/* Creates a controller (adxstm_Create). */
ADXSTM ADXSTM_Create(SJ sj, Sint32 mode) {
    return adxstm_Create(sj, mode);
}

/* Library shutdown (reference counted): the last user clears the controller slots. */
void ADXSTM_Finish(void) {
    if (--adxstm_init_cnt == 0) {
        memset(adxstmf_obj, 0, sizeof(adxstmf_obj));
    }
}

/* Library init (reference counted): the first user clears the 40 controller slots. */
Sint32 ADXSTM_Init(void) {
    if (++adxstm_init_cnt == 1) {
        memset(adxstmf_obj, 0, sizeof(adxstmf_obj));
    }
    return 1;
}
