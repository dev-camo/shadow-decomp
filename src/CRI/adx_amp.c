/* CRI ADXAMP (adx_amp.c): the loudness of the sound that is being played. This game never creates a
 * handle. Only the functions that the ADXT files call are left, and none of those that do the
 * work. */
#include <string.h>

#include "CRI/adx.h"
#include "CRI/adx_amp.h"

void ADXAMP_Destroy(ADXAMP amp) {
    if (amp != NULL) {
        ADXCRS_Lock();
        memset(amp, 0, sizeof(ADX_AMP));
        ADXCRS_Unlock();
    }
}

/* Starts from the beginning, with empty joints. */
void ADXAMP_Start(ADXAMP amp) {
    SJCK ck;
    Sint32 chno;
    SJ sj;
    Sint32 nroom;

    for (chno = 0; chno < amp->maxnch; chno++) {
        amp->total_exsmpl[chno] = 0;
    }
    amp->frm_no = 0;
    for (chno = 0; chno < amp->maxnch; chno++) {
        sj = amp->sji[chno];
        SJ_Reset(sj);
        nroom = SJ_GetNumData(sj, SJ_LIN_FREE);
        SJ_GetChunk(sj, SJ_LIN_FREE, nroom, &ck);
        memset(ck.data, 0, ck.len);
        SJ_UngetChunk(sj, SJ_LIN_FREE, &ck);
    }
    for (chno = 0; chno < amp->maxnch; chno++) {
        sj = amp->sjo[chno];
        SJ_Reset(sj);
        nroom = SJ_GetNumData(sj, SJ_LIN_FREE);
        SJ_GetChunk(sj, SJ_LIN_FREE, nroom, &ck);
        memset(ck.data, 0, ck.len);
        SJ_UngetChunk(sj, SJ_LIN_FREE, &ck);
    }
    amp->stat = 2;
}

void ADXAMP_Stop(ADXAMP amp) {
    amp->stat = 0;
}

void ADXAMP_SetSfreq(ADXAMP amp, Sint32 sfreq) {
    amp->sfreq = sfreq;
}
