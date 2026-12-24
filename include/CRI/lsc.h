#ifndef CRI_LSC_H
#define CRI_LSC_H

/* CRI LSC, the load scheduler (lsc.c, lsc_svr.c, lsc_ini.c, lsc_err.c, lsc_crs.c): it has a stream
 * controller load a list of files one after the other into the same stream joint. */
#include "CRI/cri_xpt.h"
#include "CRI/sj.h"
#include "CRI/adx_stm.h"
#include "layout_check.h"

#define LSC_OBJ_MAX 32
#define LSC_STM_MAX 16 /* files in the list of a scheduler */

/* LSC_GetStat */
#define LSC_STAT_STOP 0
#define LSC_STAT_WAIT 1 /* the list is empty */
#define LSC_STAT_EXEC 2
#define LSC_STAT_ERR 3

/* LSC_GetStmStat */
#define LSC_STM_STAT_WAIT 0
#define LSC_STM_STAT_READ 1
#define LSC_STM_STAT_END 2

typedef Sint32 LSC_CRS;

typedef void (*LSC_ERRFN)(void *obj, Char8 *msg);
typedef void (*LSC_STATFN)(void *obj1, void *obj2);

/* A file or a part of it. */
typedef struct _lsc_sinfo {
    Sint32 sid;       /* 0x00 */
    Char8 *fname;     /* 0x04 */
    Uint32 fname_sum; /* 0x08 sum of the characters of fname (name inferred) */
    void *dir;        /* 0x0C */
    Sint32 ofst;      /* 0x10 first sector */
    Sint32 fsct;      /* 0x14 number of sectors */
    Sint32 stat;      /* 0x18 LSC_STM_STAT_* */
    Sint32 rdsct;     /* 0x1C sectors loaded */
} LSC_SINFO;
CHECK_SIZEOF(LSC_SINFO, 0x20);

typedef struct _lsc_obj {
    Sint8 used;    /* 0x00 */
    Sint8 stat;    /* 0x01 LSC_STAT_* */
    Sint8 rdflg;   /* 0x02 the stream controller was started */
    Sint8 lpflg;   /* 0x03 a file goes back to the end of the list when it is loaded */
    Sint8 pause;   /* 0x04 */
    Sint8 rsv1;    /* 0x05 */
    Sint16 rsv2;   /* 0x06 */
    SJ sj;         /* 0x08 */
    SJCK ck;       /* 0x0C */
    Sint32 bufmin; /* 0x14 loads when the joint has less than this */
    Sint32 bsize;  /* 0x18 size of the joint's buffer */
    Sint32 wpos;   /* 0x1C the next file goes to this place of sinfo */
    Sint32 rpos;   /* 0x20 the file that is loading */
    Sint32 nstm;   /* 0x24 number of files in the list */
    ADXSTM fp;     /* 0x28 the stream controller */
    Sint32 fsct;   /* 0x2C sectors of the file that is loading */
    Sint32 reqsct; /* 0x30 */
    Sint32 errcnt; /* 0x34 */
    LSC_SINFO sinfo[LSC_STM_MAX]; /* 0x38 */
} LSC_OBJ;
CHECK_SIZEOF(LSC_OBJ, 0x238);

typedef LSC_OBJ *LSC;

#ifdef __cplusplus
extern "C" {
#endif

/* lsc_ini.c */
extern LSC_OBJ lsc_obj[LSC_OBJ_MAX];

void LSC_Init(void);
void LSC_Finish(void);

/* lsc.c */
LSC LSC_Create(SJ sj);
void LSC_Destroy(LSC lsc);
void LSC_SetStmHndl(LSC lsc, ADXSTM stm);
Sint32 LSC_EntryFileRange(LSC lsc, Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct);
void LSC_ResetEntry(LSC lsc);
void LSC_Start(LSC lsc);
void LSC_Stop(LSC lsc);
void LSC_Pause(LSC lsc, Sint32 sw);
void LSC_ExecServer(void);
Sint32 LSC_GetStat(LSC lsc);
Sint32 LSC_GetNumStm(LSC lsc);
Sint32 LSC_GetStmId(LSC lsc, Sint32 no);
Char8 *LSC_GetStmFname(LSC lsc, Sint32 sid);
Sint32 LSC_GetStmStat(LSC lsc, Sint32 sid);
Sint32 LSC_GetStmRdSct(LSC lsc, Sint32 sid);
void LSC_SetFlowLimit(LSC lsc, Sint32 min_val);
Sint32 LSC_GetFlowLimit(LSC lsc);
void LSC_EntryChgStatFunc(LSC_STATFN statfn, void *obj1, void *obj2);
void LSC_CallStatFunc(void);
void LSC_SetLpFlg(LSC lsc, Sint32 flg);

/* lsc_svr.c */
void lsc_ExecHndl(LSC lsc);

/* lsc_err.c */
void LSC_EntryErrFunc(LSC_ERRFN errfn, void *obj);
void LSC_CallErrFunc(Char8 *fmt, ...);

/* lsc_crs.c */
void LSC_LockCrs(LSC_CRS *crs);
void LSC_UnlockCrs(LSC_CRS *crs);

#ifdef __cplusplus
}
#endif

#endif
