/* CRI Sofdec (sfd_tmr.c): the clock for measurements, and the sum, minimum, maximum and number of
 * the measured times (SFD_TMRINF).
 *
 * The names of SFTMR_GetTmr and SFTMR_GetTmrUnit are known from Xenoblade Chronicles, that of
 * sftmr_unit is inferred. */
#include <stddef.h>

#include "CRI/sfd.h"
#include "CRI/uty.h"

#define SFTMR_MAX(a, b) ((a) > (b) ? (a) : (b))

/* Clock units per second of the last clock read; 0 until the first read. */
static Sint64 sftmr_unit;

/* Reads the clock and records its units per second. Without a usable UTY timer the clock is the
 * external clock source of the last handle, or else the vsync count x 1000 in units of the refresh
 * rate x 1000 per second. */
Sint64 SFTMR_GetTmr(void) {
    SFD hn;
    Sint32 count;
    Sint32 unit;

    if (!UTY_IsTmrVoid()) {
        sftmr_unit = UTY_GetTmrUnit();
        return UTY_GetTmr();
    }
    hn = sfd_hn_last;
    if (hn != NULL && hn->stat != SFD_STAT_NONE && SFD_TIM(hn)->extfn != NULL) {
        SFD_TIM(hn)->extfn(SFD_TIM(hn)->ext_obj, &count, &unit);
        sftmr_unit = unit;
        return count;
    }
    sftmr_unit = SFTIM_LIBWK->vrate;
    return SFTIM_LIBWK->vcnt * 1000;
}

/* Clock units per second; reads the clock once to find them. */
Sint64 SFTMR_GetTmrUnit(void) {
    if (sftmr_unit == 0) {
        SFTMR_GetTmr();
    }
    return sftmr_unit;
}

/* Empty statistics (min = INT64_MAX). */
void SFTMR_InitTsum(SFTMR_TSUM *ts) {
    ts->sum = 0;
    ts->min = 0x7FFFFFFFFFFFFFFF;
    ts->max = 0;
    ts->cnt = 0;
}

/* Adds one measured duration to the statistics. */
void SFTMR_AddTsum(SFTMR_TSUM *ts, Sint64 t) {
    Sint64 min;

    ts->sum += t;
    min = ts->min;
    if (t < min) {
        min = t;
    }
    ts->min = min;
    ts->max = SFTMR_MAX(t, ts->max);
    ts->cnt++;
}
