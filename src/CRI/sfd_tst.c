/* CRI Sofdec (sfd_tst.c): the time stabiliser. It smooths the master clock with a second clock: it
 * averages the last differences of the two and moves its own time towards the result in small
 * steps. */
#include <stdio.h>
#include <string.h>

#include "CRI/cri_xpt.h"
#include "CRI/sfd.h"
#include "CRI/sfd_tst.h"
#include "CRI/uty.h"

#define ABS(x) (((x) < 0) ? -(x) : (x))
#define MAX(a, b) (((a) > (b)) ? (a) : (b))
#define MIN(a, b) (((a) < (b)) ? (a) : (b))

/* A time in units of 1 / unit seconds */
#define SFTST_CONV(t, newunit) ((newunit) * (t).cnt / (t).unit)

Sint32 sftst_debout_siz = 0;
Char8 *sftst_debout_buf = NULL;
SFTST sftst_last;
Char8 *sftst_debout_write;
Char8 *sftst_debout_round;

static void sftst_ResetHist(SFTST tst);
static Sint32 sftst_UpdateMovAve(SFTST tst, Sint32 diff);
static void sftst_ModifyHist(SFTST tst, Sint32 step);
static Sint32 sftst_CalcMovAve(SFTST tst);
static void sftst_DebInit(void);
static void sftst_DebWrite(SFTST tst);

void SFTST_Create(SFTST tst) {
    memset(tst, 0, sizeof(SFTST_WORK));
    tst->tstflg = 1;
    tst->pastat = 0;
    tst->adjmode = 0;
    tst->adjflg = 1;
    tst->movave_range = 10;
    sftst_ResetHist(tst);
    tst->mt.cnt = 0;
    tst->mt.unit = 1;
    tst->hlp.cnt = 0;
    tst->hlp.unit = 1;
    tst->out.cnt = 0;
    tst->out.unit = 1;
    tst->tolerance.cnt = 16683;
    tst->tolerance.unit = 1000000;
    tst->excesserr.cnt = 200000;
    tst->excesserr.unit = 1000000;
    tst->adjstart.cnt = -16683;
    tst->adjstart.unit = 1000000;
    tst->adjpoff.cnt = -16683;
    tst->adjpoff.unit = 1000000;
    tst->base_hlp = -1;
    tst->base_out = 0;
    tst->mt_max = 0;
    tst->adj_limit = 0;
    tst->adj_front = 0;
    tst->adj_rear = 0;
    tst->resethist = 0;
    tst->excesserr_cnt = 0;
    tst->movave_1st = 0;
    tst->movave_2nd = 0;
    tst->diff_l_max = 0;
    tst->diff_l_min = 0;
    tst->diff_a_max = 0;
    tst->diff_a_min = 0;
    sftst_DebInit();
}

static void sftst_ResetHist(SFTST tst) {
    memset(tst->hist, 0, sizeof(tst->hist));
    tst->hist_idx = 0;
    tst->resethist++;
}

/* Stabiliser enable flag. */
void SFTST_SetTstFlg(SFTST tst, Sint32 flg) {
    tst->tstflg = flg;
}

/* Deviation threshold for a correction; a correction shifts the base by a multiple of half of
 * it. */
void SFTST_SetTolerance(SFTST tst, SFTST_TIME *t) {
    tst->tolerance = *t;
}

/* Difference treated as a gross error (history reset). */
void SFTST_SetExcessErr(SFTST tst, SFTST_TIME *t) {
    tst->excesserr = *t;
}

/* Offset added to the master time to form the base when the first adjustment starts. */
void SFTST_SetAdjStart(SFTST tst, SFTST_TIME *t) {
    tst->adjstart = *t;
}

/* Offset added to the master time to form the new base when a later adjustment starts. */
void SFTST_SetAdjPoff(SFTST tst, SFTST_TIME *t) {
    tst->adjpoff = *t;
}

/* Moving-average window (frames) for the difference history. */
void SFTST_SetMovaveRange(SFTST tst, Sint32 range) {
    if (range > 0) {
        tst->movave_range = range;
    }
}

/* Pause state of the stabiliser (differences are not accumulated while paused). */
void SFTST_Pause(SFTST tst, Sint32 sw) {
    tst->pastat = sw;
}

/* Adjustment on/off. */
void SFTST_SetAdjFlg(SFTST tst, Sint32 flg) {
    tst->adjflg = flg;
}

/* Advances the output clock by one frame duration when the stabiliser is not adjusting. */
void SFTST_GoNextFrame(SFTST tst, SFTST_TIME *frm) {
    if (tst->adjflg == 0) {
        tst->out.cnt += tst->out.unit * frm->cnt / frm->unit;
    }
}

void SFTST_Calc(SFTST tst, SFTST_TIME *mt, SFTST_TIME *hlp, SFTST_TIME *out) {
    Sint64 est;
    Sint64 q;
    Sint64 adj;
    Sint64 ave;
    Sint64 tol;
    Sint64 step;
    Sint32 diff;

    if (hlp->unit == 1 || tst->tstflg == 0) {
        *out = *mt;
        return;
    }
    mt->cnt = MAX(tst->mt_max, mt->cnt);
    if (tst->pastat == 1) {
        tst->adjmode = 0;
    } else if (tst->adjmode == 0) {
        if (mt->cnt > tst->mt_max) {
            tst->adjmode = 1;
            if (tst->base_hlp == -1) {
                adj = SFTST_CONV(tst->adjstart, mt->unit);
            } else {
                adj = SFTST_CONV(tst->adjpoff, mt->unit);
            }
            tst->base_hlp = hlp->cnt;
            tst->base_out = mt->cnt + adj;
            sftst_ResetHist(tst);
        } else if (tst->adjflg == 0) {
            tst->adjmode = 1;
        }
    }
    tst->mt_max = MAX(tst->mt_max, mt->cnt);
    est = (tst->base_hlp == -1) ? 0
                                : tst->base_out + mt->unit * (hlp->cnt - tst->base_hlp) / hlp->unit;
    if (tst->adjmode == 0) {
        if (tst->mt_max < est) {
            if (tst->adjflg != 0) {
                tst->base_hlp = hlp->cnt;
                tst->base_out = tst->mt_max;
            } else {
                tst->base_hlp = hlp->cnt;
                tst->base_out = tst->out.cnt;
            }
            tst->adj_limit++;
        }
    } else if (tst->adjflg == 1) {
        if (SFTST_CONV(tst->excesserr, mt->unit) < ABS(mt->cnt - est)) {
            tst->base_hlp = hlp->cnt;
            tst->base_out = mt->cnt;
            sftst_ResetHist(tst);
            tst->excesserr_cnt++;
        } else {
            ave = sftst_UpdateMovAve(tst, (Sint32)(mt->cnt - est));
            tol = SFTST_CONV(tst->tolerance, mt->unit);
            if (tol < ABS(ave)) {
                if (tol < ave) {
                    q = ave * 2 / tol - 1;
                    tst->adj_front += (Sint32)q;
                } else {
                    q = ave * 2 / tol + 1;
                    tst->adj_rear += (Sint32)-q;
                }
                step = q * tol / 2;
                tst->base_hlp = hlp->cnt;
                tst->base_out = est + step;
                sftst_ModifyHist(tst, (Sint32)step);
            }
        }
    }
    out->cnt = (tst->base_hlp == -1)
                   ? 0
                   : tst->base_out + mt->unit * (hlp->cnt - tst->base_hlp) / hlp->unit;
    out->unit = mt->unit;
    if (out->cnt < tst->out.cnt) {
        *out = tst->out;
    }
    tst->mt = *mt;
    tst->hlp = *hlp;
    tst->out = *out;
    diff = (Sint32)(mt->cnt - out->cnt);
    if (tst->adjmode == 0) {
        tst->diff_l_max = MAX(tst->diff_l_max, diff);
        tst->diff_l_min = MIN(tst->diff_l_min, diff);
    } else {
        tst->diff_a_max = MAX(tst->diff_a_max, diff);
        tst->diff_a_min = MIN(tst->diff_a_min, diff);
    }
    sftst_last = tst;
    sftst_DebWrite(tst);
}

/* Returns the average of the last differences. */
static Sint32 sftst_UpdateMovAve(SFTST tst, Sint32 diff) {
    Sint32 ave;

    tst->hist[tst->hist_idx++ % tst->movave_range] = diff;
    ave = sftst_CalcMovAve(tst);
    tst->movave_1st = ave;
    tst->movave_2nd = ave;
    return ave;
}

/* Takes a correction step out of the differences that were measured before it. */
static void sftst_ModifyHist(SFTST tst, Sint32 step) {
    Sint32 i;

    for (i = 0; i < tst->movave_range; i++) {
        tst->hist[i] -= step;
    }
    tst->movave_2nd = sftst_CalcMovAve(tst);
}

static Sint32 sftst_CalcMovAve(SFTST tst) {
    Sint32 i;
    Sint32 sum;

    sum = 0;
    for (i = 0; i < tst->movave_range; i++) {
        sum += tst->hist[i];
    }
    return sum / tst->movave_range;
}

/* For the debug output: SFTST_Calc adds a line of text to the buffer. Nothing in this game calls
 * this function, so the linker dropped it. (PS2 0x1BA290) */
void SFDEB_InitTst(Char8 *buf, Sint32 siz) {
    sftst_debout_buf = buf;
    sftst_debout_siz = siz;
}

static void sftst_DebInit(void) {
    Char8 str[] =
        "tst, help_time_sec, help_time_msec, help_time_64, help_time, mt_max, master_time, "
        "out_time,  mt_ot, mtmax_ot,  diff_l_max, diff_l_min, diff_a_max, tst->diff_a_min, "
        "pastat, adjmode, resethist, excesserr, adj_limit, adj_front, adj_rear,  movave_1st, "
        "movave_2nd,  adxt_stat \n\n";

    if (sftst_debout_buf != NULL) {
        memset(sftst_debout_buf, 0, sftst_debout_siz);
        sftst_debout_write = sftst_debout_buf;
        strcpy(sftst_debout_write, str);
        sftst_debout_write += strlen(str);
        sftst_debout_round = sftst_debout_write;
    }
}

static void sftst_DebWrite(SFTST tst) {
    Char8 str[0x100];
    Sint32 len;

    if (sftst_debout_buf != NULL) {
        len = sprintf(
            str,
            "%p, %ld, %ld, %08lX%08lX, %ld, %ld, %ld, %ld,   %ld, %ld,   %ld, %ld, %ld, %ld,   "
            "%ld, %ld,   %ld, %ld, %ld, %ld, %ld,   %ld, %ld,   %ld \n",
            tst, (Sint32)(tst->hlp.cnt / tst->hlp.unit),
            UTY_MulDiv(1000, (Sint32)tst->hlp.cnt, (Sint32)tst->hlp.unit),
            (Sint32)(tst->hlp.cnt >> 32), (Sint32)tst->hlp.cnt, (Sint32)(tst->hlp.cnt & 0x7FFFFFFF),
            (Sint32)tst->mt_max, (Sint32)tst->mt.cnt, (Sint32)tst->out.cnt,
            (Sint32)(tst->mt.cnt - tst->out.cnt), (Sint32)(tst->mt_max - tst->out.cnt),
            tst->diff_l_max, tst->diff_l_min, tst->diff_a_max, tst->diff_a_min, tst->pastat,
            tst->adjmode, tst->resethist, tst->excesserr_cnt, tst->adj_limit, tst->adj_front,
            tst->adj_rear, tst->movave_1st, tst->movave_2nd, sfadxt_stat);
        strcpy(sftst_debout_write, str);
        sftst_debout_write += len;
        if (sftst_debout_write >= sftst_debout_buf + sftst_debout_siz - SFTST_DEBOUT_MARGIN) {
            sftst_debout_write = sftst_debout_round;
        }
    }
}
