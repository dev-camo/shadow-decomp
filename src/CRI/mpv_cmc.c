/* CRI MPV (mpv_cmc.c): sets up the motion compensation: the descriptions of the six output blocks,
 * and the table of the functions for blocks of 8x8 with one reference. */
#include "CRI/mpv.h"

static void (*mpvcmc_oneref[8])(MPVMC *mc);

static void mpvcmc_InitMcOiTa(MPV_OBJ *mpv);

/* Library table of the 8x8 one-reference kernels by half-pel case: 1p, H2, V2, 4p, then 1p, H2,
 * V2 and V2 again (entry 7 repeats V2 rather than 4p). */
void MPVCMC_Init(void) {
    mpvcmc_oneref[0] = MPVMC08_OneRef1p_TuneC;
    mpvcmc_oneref[1] = MPVMC08_OneRefH2_TuneC;
    mpvcmc_oneref[2] = MPVMC08_OneRefV2_TuneC;
    mpvcmc_oneref[3] = MPVMC08_OneRef4p_TuneC;
    mpvcmc_oneref[4] = MPVMC08_OneRef1p_TuneC;
    mpvcmc_oneref[5] = MPVMC08_OneRefH2_TuneC;
    mpvcmc_oneref[6] = MPVMC08_OneRefV2_TuneC;
    mpvcmc_oneref[7] = MPVMC08_OneRefV2_TuneC;
}

/* Per-handle motion-compensation setup: installs the 8x8 and 16x16 kernel tables. */
void MPVCMC_InitObj(MPV_OBJ *mpv) {
    MPVMC08_Init(&mpv->mc);
    MPVMC16_Init(&mpv->mc);
    mpvcmc_InitMcOiTa(mpv);
}

/* Points the six output block descriptors at the work buffer with 8-pixel rows.
 * (Xbox 0x3662A0) */
static void mpvcmc_InitMcOiTa(MPV_OBJ *mpv) {
    MPVCMC_OUTBLK *ob = &mpv->ob;
    MPVCMC_REF *oi = ob->oi;
    Uint8 *work = mpv->work;
    Sint32 ccnt;
    Sint32 i;

    if (mpv->cond[MPV_COND_ADJUST_Y16] == 0) {
        ccnt = -1;
    } else {
        ccnt = 4;
    }
    ob->ccnt = ccnt;
    for (i = 0; i < 6; i++) {
        oi[i].p = work;
    }
    for (i = 0; i < 6; i++) {
        oi[i].n = 8;
    }
}

/* The real-time output table: chroma count and the chroma/luma pitches of frm.rfb[1] as the block
 * strides. */
void MPVCMC_InitMcOiRt(MPV_OBJ *mpv) {
    MPVCMC_OUTBLK *ob = &mpv->ob_rt;
    MPVCMC_REF *oi = ob->oi;
    Sint32 ccnt;
    Sint32 i;
    Sint32 w;
    Sint32 h;

    if (mpv->cond[MPV_COND_ADJUST_Y16] == 0) {
        ccnt = -1;
    } else {
        ccnt = 4;
    }
    ob->ccnt = ccnt;
    w = mpv->frm.rfb[1].cpitch;
    for (i = 0; i < 2; i++) {
        oi[i].n = w;
    }
    h = mpv->frm.rfb[1].ypitch;
    for (i = 2; i < 6; i++) {
        oi[i].n = h;
    }
}

/* Sets the count of both output block tables for MPV_COND_ADJUST_Y16: 4, the number of luma blocks,
 * or -1. Nothing in this game reads it. */
void MPVCMC_SetCcnt(MPV_OBJ *mpv) {
    Sint32 ccnt;

    if (mpv->cond[MPV_COND_ADJUST_Y16] == 0) {
        ccnt = -1;
    } else {
        ccnt = 4;
    }
    mpv->ob.ccnt = ccnt;
    mpv->ob_rt.ccnt = ccnt;
}
