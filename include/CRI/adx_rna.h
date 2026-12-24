#ifndef CRI_ADX_RNA_H
#define CRI_ADX_RNA_H

/* The sound output: the interface that the ADX library uses on every console (adx_rnaa.c) and what
 * is behind it on the GameCube, which plays the samples with Nintendo's AX library (ax_rna.c,
 * rna_*.c) */
#include "CRI/cri_xpt.h"
#include "CRI/sj.h"

typedef void *ADXRNA;
typedef struct AXRNA_OBJ *AXRNA;
typedef struct RNARES_OBJ *RNARES; /* the name of the type is inferred */

#ifdef __cplusplus
extern "C" {
#endif

/* adx_rnaa.c */
void ADXRNA_Init(void);
void ADXRNA_Finish(void);
void ADXRNA_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj);
ADXRNA ADXRNA_Create(SJ *sjo, Sint32 maxnch, void *work);
void ADXRNA_Destroy(ADXRNA rna);
void ADXRNA_SetTransSw(ADXRNA rna, Sint32 sw);
void ADXRNA_SetPlaySw(ADXRNA rna, Sint32 sw);
Sint32 ADXRNA_GetNumData(ADXRNA rna);
Sint32 ADXRNA_GetNumRoom(ADXRNA rna);
void ADXRNA_ExecServer(void);
void ADXRNA_SetNumChan(ADXRNA rna, Sint32 nch);
void ADXRNA_SetSfreq(ADXRNA rna, Sint32 sfreq);
void ADXRNA_SetOutVol(ADXRNA rna, Sint32 vol);
void ADXRNA_SetOutPan(ADXRNA rna, Sint32 chno, Sint32 pan);
void ADXRNA_SetOutBalance(ADXRNA rna, Sint32 bal);
void ADXRNA_SetBitPerSmpl(ADXRNA rna, Sint32 bps);
Sint32 ADXRNA_DiscardData(ADXRNA rna, Sint32 nsmpl);
void ADXRNA_SetTotalNumSmpl(ADXRNA rna, Sint32 nsmpl);
Sint32 ADXRNA_SetStmHdInfo(ADXRNA rna, void *snddat);
void ADXRNA_SetAdjsfreqFlg(ADXRNA rna, Sint32 flg);

/* ax_rna.c */
void AXRNA_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj);
void AXRNA_Init(void);
void AXRNA_Finish(void);
AXRNA AXRNA_Create(SJ *sj, Sint32 maxnch);
void AXRNA_Destroy(AXRNA rna);
void AXRNA_SetTransSw(AXRNA rna, Sint32 sw);
void AXRNA_SetPlaySw(AXRNA rna, Sint32 sw);
Sint32 AXRNA_GetNumData(AXRNA rna);
Sint32 AXRNA_GetNumRoom(AXRNA rna);
void AXRNA_ExecHndl(AXRNA rna);
void AXRNA_ExecServer(void);
void AXRNA_SetNumChan(AXRNA rna, Sint32 nch);
void AXRNA_SetSfreq(AXRNA rna, Sint32 sfreq);
void AXRNA_SetOutVol(AXRNA rna, Sint32 vol);
void AXRNA_SetOutPan(AXRNA rna, Sint32 chno, Sint32 pan);
void AXRNA_SetBitPerSmpl(AXRNA rna, Sint32 bps);
Sint32 AXRNA_SetStmHdInfo(AXRNA rna, void *snddat);
Sint32 AXRNA_DiscardData(AXRNA rna, Sint32 nsmpl);
Sint32 AXRNA_GetTransSw(AXRNA rna);
Sint32 AXRNA_GetPlaySw(AXRNA rna);
void AXRNA_SetSrcType(AXRNA rna, Sint32 type);
void AXRNA_SetAdjsfreqFlg(AXRNA rna, Sint32 flg);

/* rna_res.c: the ring buffers in the audio memory (ARAM) */
void RNARES_Init(void);
void RNARES_Finish(void);
RNARES RNARES_Create(void);
void RNARES_Destroy(RNARES res);
Uint32 RNARES_GetBuf(RNARES res);
Sint32 RNARES_GetBufSize(RNARES res);

/* rna_err.c */
void RNAERR_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj);
void RNAERR_CallErrFunc(Char8 *msg);

/* rna_crs.c */
void GCRNA_LockCs(void);
void GCRNA_UnlockCs(void);

#ifdef __cplusplus
}
#endif

#endif
