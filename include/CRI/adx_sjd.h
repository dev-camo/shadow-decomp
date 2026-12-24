#ifndef CRI_ADX_SJD_H
#define CRI_ADX_SJD_H

/* CRI ADXSJD (adx_sjd.c), the decoder between stream joints. Only adx_sjd.c knows its record. */
#include "CRI/adx_b.h"
#include "CRI/cri_xpt.h"
#include "CRI/sj.h"

typedef struct ADX_SJDEC *ADXSJD;

/* ADXSJD_GetStat */
#define ADXSJD_STAT_STOP 0
#define ADXSJD_STAT_PREP 1
#define ADXSJD_STAT_DECODE 2
#define ADXSJD_STAT_END 3
#define ADXSJD_STAT_ERROR 4

#ifdef __cplusplus
extern "C" {
#endif

void ADXSJD_Init(void);
void ADXSJD_Finish(void);
ADXSJD ADXSJD_Create(SJ sji, Sint32 maxnch, SJ *sjo);
void ADXSJD_Destroy(ADXSJD sjd);
Sint32 ADXSJD_GetStat(ADXSJD sjd);
void ADXSJD_SetInSj(ADXSJD sjd, SJ sj);
void ADXSJD_SetMaxDecSmpl(ADXSJD sjd, Sint32 nsmpl);
void ADXSJD_TermSupply(ADXSJD sjd);
void ADXSJD_Start(ADXSJD sjd);
void ADXSJD_Stop(ADXSJD sjd);
void ADXSJD_ExecHndl(ADXSJD sjd);
void ADXSJD_ExecServer(void);
Sint32 ADXSJD_GetDecDtLen(ADXSJD sjd);
Sint32 ADXSJD_GetDecNumSmpl(ADXSJD sjd);
void ADXSJD_SetDecPos(ADXSJD sjd, Sint32 decpos);
void ADXSJD_SetLnkSw(ADXSJD sjd, Sint32 sw);
void ADXSJD_SetExtString(ADXSJD sjd, const Char8 *str);
void ADXSJD_SetCbDec(ADXSJD sjd, ADXB_DECODE_FUNC func, void *obj);
void ADXSJD_EntryTrapFunc(ADXSJD sjd, void (*f)(void *obj), void *obj);
void ADXSJD_SetTrapNumSmpl(ADXSJD sjd, Sint32 nsmpl);
void ADXSJD_SetTrapCnt(ADXSJD sjd, Sint32 nsmpl);
void ADXSJD_SetTrapDtLen(ADXSJD sjd, Sint32 nbyte);
Sint32 ADXSJD_GetFormat(ADXSJD sjd);
Sint32 ADXSJD_GetSfreq(ADXSJD sjd);
Sint32 ADXSJD_GetNumChan(ADXSJD sjd);
Sint32 ADXSJD_GetOutBps(ADXSJD sjd);
Sint32 ADXSJD_GetBlkSmpl(ADXSJD sjd);
Sint32 ADXSJD_GetTotalNumSmpl(ADXSJD sjd);
Sint32 ADXSJD_GetNumLoop(ADXSJD sjd);
Sint32 ADXSJD_GetLpStartPos(ADXSJD sjd);
Sint32 ADXSJD_GetLpStartOfst(ADXSJD sjd);
Sint32 ADXSJD_GetLpEndPos(ADXSJD sjd);
Sint32 ADXSJD_GetLpEndOfst(ADXSJD sjd);
Sint16 ADXSJD_GetDefOutVol(ADXSJD sjd);
Sint16 ADXSJD_GetDefPan(ADXSJD sjd, Sint32 chno);
Sint32 ADXSJD_GetHdrLen(ADXSJD sjd);
Sint32 ADXSJD_GetFmtBps(ADXSJD sjd);
void *ADXSJD_GetSpsdInfo(ADXSJD sjd);
void ADXSJD_TakeSnapshot(ADXSJD sjd);
void ADXSJD_RestoreSnapshot(ADXSJD sjd);

#ifdef __cplusplus
}
#endif

#endif
