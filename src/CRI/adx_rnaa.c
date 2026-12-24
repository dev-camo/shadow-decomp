/* CRI ADXRNA (adx_rnaa.c): the sound output of the ADX library. On the GameCube it hands everything
 * on to AXRNA (ax_rna.c). */
#include "CRI/adx_rna.h"

void ADXRNA_Init(void) {
    AXRNA_Init();
}

void ADXRNA_Finish(void) {
    AXRNA_Finish();
}

void ADXRNA_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj) {
    AXRNA_EntryErrFunc(func, obj);
}

/* sjo are the joints that bring the samples of the maxnch channels. The GameCube does not need
 * work. */
ADXRNA ADXRNA_Create(SJ *sjo, Sint32 maxnch, void *work) {
    return AXRNA_Create(sjo, maxnch);
}

void ADXRNA_Destroy(ADXRNA rna) {
    AXRNA_SetPlaySw(rna, 0);
    AXRNA_SetTransSw(rna, 0);
    AXRNA_Destroy(rna);
}

void ADXRNA_SetTransSw(ADXRNA rna, Sint32 sw) {
    AXRNA_SetTransSw(rna, sw);
}

void ADXRNA_SetPlaySw(ADXRNA rna, Sint32 sw) {
    AXRNA_SetPlaySw(rna, sw);
}

Sint32 ADXRNA_GetNumData(ADXRNA rna) {
    return AXRNA_GetNumData(rna);
}

Sint32 ADXRNA_GetNumRoom(ADXRNA rna) {
    return AXRNA_GetNumRoom(rna);
}

void ADXRNA_ExecServer(void) {
    AXRNA_ExecServer();
}

void ADXRNA_SetNumChan(ADXRNA rna, Sint32 nch) {
    AXRNA_SetNumChan(rna, nch);
}

void ADXRNA_SetSfreq(ADXRNA rna, Sint32 sfreq) {
    AXRNA_SetSfreq(rna, sfreq);
}

void ADXRNA_SetOutVol(ADXRNA rna, Sint32 vol) {
    AXRNA_SetOutVol(rna, vol);
}

void ADXRNA_SetOutPan(ADXRNA rna, Sint32 chno, Sint32 pan) {
    AXRNA_SetOutPan(rna, chno, pan);
}

/* The GameCube has no balance. */
void ADXRNA_SetOutBalance(ADXRNA rna, Sint32 bal) {}

void ADXRNA_SetBitPerSmpl(ADXRNA rna, Sint32 bps) {
    AXRNA_SetBitPerSmpl(rna, bps);
}

Sint32 ADXRNA_DiscardData(ADXRNA rna, Sint32 nsmpl) {
    return AXRNA_DiscardData(rna, nsmpl);
}

/* The GameCube does not need this number. */
void ADXRNA_SetTotalNumSmpl(ADXRNA rna, Sint32 nsmpl) {}

Sint32 ADXRNA_SetStmHdInfo(ADXRNA rna, void *snddat) {
    AXRNA_SetStmHdInfo(rna, snddat);
    return 0;
}

void ADXRNA_SetAdjsfreqFlg(ADXRNA rna, Sint32 flg) {
    AXRNA_SetAdjsfreqFlg(rna, flg);
}
