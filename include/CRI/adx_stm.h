#ifndef CRI_ADX_STM_H
#define CRI_ADX_STM_H

/* CRI ADXT: the stream controller (adx_stmc.c), which loads files into stream joints. */
#include "CRI/cri_xpt.h"
#include "CRI/sj.h"

typedef void *ADXSTM;

/* ADXSTM_GetStat */
#define ADXSTM_STAT_STOP 0
#define ADXSTM_STAT_PREP 1
#define ADXSTM_STAT_EXEC 2
#define ADXSTM_STAT_END 3
#define ADXSTM_STAT_ERROR 4

/* number of sectors for a whole file (ADXSTM_BindFile, LSC_EntryFileRange) */
#define ADXSTM_NSCT_INF 0xFFFFF
/* ADXSTM_SetEos: the end of the file is the only one */
#define ADXSTM_EOS_INF 0x7FFFFFFF

#ifdef __cplusplus
extern "C" {
#endif

Sint32 ADXSTM_Init(void);
void ADXSTM_Finish(void);
void ADXSTM_ExecServer(void);
void ADXSTM_ExecFsSvr(void);
ADXSTM ADXSTM_Create(SJ sj, Sint32 mode);
void ADXSTM_Destroy(ADXSTM stm);
void ADXSTM_SetSj(ADXSTM stm, SJ sj);
void ADXSTM_SetPause(ADXSTM stm, Sint32 sw);
Sint32 ADXSTM_SetReqRdSize(ADXSTM stm, Sint32 sct);
Sint32 ADXSTM_GetFileLen(ADXSTM stm);
Sint32 ADXSTM_GetFileSct(ADXSTM stm);
void ADXSTM_OpenCvfs(ADXSTM stm);
Sint32 ADXSTM_SetBufSize(ADXSTM stm, Sint32 min, Sint32 max);
void ADXSTM_SetEos(ADXSTM stm, Sint32 esct);
void ADXSTM_EntryEosFunc(ADXSTM stm, void (*func)(void *obj), void *obj);
void ADXSTM_Stop(ADXSTM stm);
void ADXSTM_StopNw(ADXSTM stm);
Sint32 ADXSTM_Start2(ADXSTM stm, Sint32 nsct);
Sint32 ADXSTM_Start(ADXSTM stm);
Sint32 ADXSTM_Tell(ADXSTM stm);
Sint32 ADXSTM_Seek(ADXSTM stm, Sint32 ofst);
Sint32 ADXSTM_GetStat(ADXSTM stm);
void ADXSTM_ReleaseFile(ADXSTM stm);
void ADXSTM_ReleaseFileNw(ADXSTM stm);
void ADXSTM_BindFile(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct);
void ADXSTM_BindFileNw(ADXSTM stm, const Char8 *fname, void *dir, Sint32 ofst, Sint32 nsct);

#ifdef __cplusplus
}
#endif

#endif
