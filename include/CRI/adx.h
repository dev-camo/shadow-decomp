#ifndef CRI_ADX_H
#define CRI_ADX_H

/* Services that the files of CRI's ADX library share: the lock (adx_crs.c), the threads
 * (adx_mgc.c), the file system of the GameCube (adx_sugc.c) and the error messages (adx_errs.c) */
#include "CRI/cri_xpt.h"
#include "layout_check.h"

/* Priorities of the threads that ADXM_SetupThrd starts (OSSetThreadPriority) */
typedef struct {
    Sint32 prio_lock;   /* 0x00 of whoever has the lock */
    Sint32 prio_safe;   /* 0x04 */
    Sint32 prio_vsync;  /* 0x08 */
    Sint32 prio_fs;     /* 0x0C */
    Sint32 prio_main;   /* 0x10 of the game's own thread; nothing uses it */
    Sint32 prio_mwidle; /* 0x14 */
} ADXM_TPRM;
CHECK_SIZEOF(ADXM_TPRM, 0x18);

/* Parameters of ADXGC_SetupDvdFs. */
typedef struct {
    Sint32 rdmode; /* 0x00 */
} ADXGC_DVDFS_PRM;
CHECK_SIZEOF(ADXGC_DVDFS_PRM, 0x4);

#ifdef __cplusplus
extern "C" {
#endif

/* adx_crs.c */
void ADXCRS_Init(void);
void ADXCRS_Finish(void);
void ADXCRS_Lock(void);
void ADXCRS_Unlock(void);
void ADXCRS_Enter(void);
void ADXCRS_Leave(void);

/* adx_mgc.c */
void ADXM_WaitVsync(void);
Sint32 ADXM_ExecMain(void);
void ADXM_SetCbSleepMwIdle(void (*func)(void *obj), void *obj);
void ADXM_SetupThrd(ADXM_TPRM *tprm);

/* adx_sugc.c */
void ADXGC_SetupDvdFs(ADXGC_DVDFS_PRM *prm);

/* adx_errs.c */
void ADXERR_Init(void);
void ADXERR_Finish(void);
void ADXERR_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj);
void ADXERR_CallErrFunc1(const Char8 *msg);
void ADXERR_CallErrFunc2(const Char8 *msg1, const Char8 *msg2);
void ADXERR_ItoA(Sint32 val, Char8 *str, Sint32 len);
void ADXERR_ItoA2(Sint32 val, Sint32 val2, Char8 *str, Sint32 len);

#ifdef __cplusplus
}
#endif

#endif
