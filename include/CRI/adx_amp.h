#ifndef CRI_ADX_AMP_H
#define CRI_ADX_AMP_H

/* CRI ADXAMP (adx_amp.c): the loudness of the sound that is being played, for display. For each
 * stretch of the decoded samples it gives the largest one. */
#include "CRI/cri_xpt.h"
#include "CRI/sj.h"
#include "layout_check.h"

typedef struct {
    Sint8 used;             /* 0x00 */
    Sint8 stat;             /* 0x01 0: stopped, 2: running */
    Sint8 maxnch;           /* 0x02 */
    Sint8 rsrv;             /* 0x03 */
    SJ sji[2];              /* 0x04 samples of the channels */
    SJ sjo[2];              /* 0x0C results of the channels */
    Sint32 total_exsmpl[2]; /* 0x14 samples looked at so far */
    Sint32 nch;             /* 0x1C */
    Sint32 sfreq;           /* 0x20 */
    Float32 frm_len;        /* 0x24 length of a stretch in seconds */
    Float32 frm_prd;        /* 0x28 */
    Sint32 frm_no;          /* 0x2C results so far */
} ADX_AMP;
CHECK_SIZEOF(ADX_AMP, 0x30);
typedef ADX_AMP *ADXAMP;

#ifdef __cplusplus
extern "C" {
#endif

void ADXAMP_Destroy(ADXAMP amp);
void ADXAMP_Start(ADXAMP amp);
void ADXAMP_Stop(ADXAMP amp);
void ADXAMP_SetSfreq(ADXAMP amp, Sint32 sfreq);

#ifdef __cplusplus
}
#endif

#endif
