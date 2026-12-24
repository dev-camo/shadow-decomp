#ifndef CRI_ADX_SJE_H
#define CRI_ADX_SJE_H

/* The ADX encoder (adx_sje.c), which ADXT_InsertHdrSfa uses for its header */
#include "CRI/cri_xpt.h"
#include "CRI/sj.h"

typedef struct ADXSJE_OBJ *ADXSJE;

#ifdef __cplusplus
extern "C" {
#endif

void ADXSJE_Init(void);
void ADXSJE_Finish(void);
ADXSJE ADXSJE_Create(Sint32 maxnch, SJ *sji, SJ sjo);
void ADXSJE_Destroy(ADXSJE sje);
void ADXSJE_Start(ADXSJE sje);
void ADXSJE_Stop(ADXSJE sje);
void ADXSJE_SetSfreq(ADXSJE sje, Sint32 sfreq);
void ADXSJE_SetHdInfoSize(ADXSJE sje, Sint32 size);
void ADXSJE_SetNumChan(ADXSJE sje, Sint32 nch);
void ADXSJE_SetTotalNumSmpl(ADXSJE sje, Sint32 nsmpl);
void ADXSJE_SetConfigSfa(ADXSJE sje, Sint32 nch, Sint32 sfreq, Sint32 nsmpl);
void ADXSJE_ExecHndl(ADXSJE sje);
void ADXSJE_ExecServer(void);

#ifdef __cplusplus
}
#endif

#endif
