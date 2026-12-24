/* CRI MPV (mpv_bdec.c): enters the tables for the block decoder into a handle: the zigzag order,
 * the default quantiser matrix and the tables of the variable-length codes. */
#include <string.h>

#include "CRI/cri_xpt.h"
#include "CRI/dct.h"
#include "CRI/mpv.h"
#include "CRI/uty.h"

static const Sint16 mpvbdec_bitmsk[16] = {
    (Sint16)0xFFFF, 0x7FFF, 0x3FFF, 0x1FFF, 0x0FFF, 0x07FF, 0x03FF, 0x01FF,
    0x00FF,         0x007F, 0x003F, 0x001F, 0x000F, 0x0007, 0x0003, 0x0001,
};

static const Sint8 zigzag2seq[64] = {
    0,  1,  8,  16, 9,  2,  3,  10, 17, 24, 32, 25, 18, 11, 4,  5,  12, 19, 26, 33, 40, 48,
    41, 34, 27, 20, 13, 6,  7,  14, 21, 28, 35, 42, 49, 56, 57, 50, 43, 36, 29, 22, 15, 23,
    30, 37, 44, 51, 58, 59, 52, 45, 38, 31, 39, 46, 53, 60, 61, 54, 47, 55, 62, 63,
};

static const Uint8 org_iqm[64] = {
    8,  16, 19, 22, 26, 27, 29, 34, 16, 16, 22, 24, 27, 29, 34, 37, 19, 22, 26, 27, 29, 34,
    34, 38, 22, 22, 26, 27, 29, 34, 37, 40, 22, 26, 27, 29, 32, 35, 40, 48, 26, 27, 29, 32,
    35, 40, 48, 58, 26, 27, 29, 34, 38, 46, 56, 69, 27, 29, 35, 38, 46, 56, 69, 83,
};

static const Uint8 group_tbl[32] = {
    5, 4, 3, 3, 2, 2, 2, 2, 1, 1, 1, 1, 1, 1, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
};

Sint8 mpvbdec_zigzag[64];
Uint8 mpvbdec_dfl_iqm[64];

static void mpvbdec_SetupIxa(MPV_IXA *ixa);

/* Brings the zigzag order and the default matrix into the order in which the inverse transform has
 * its coefficients (DCT_FsriInitScanTbl). */
void MPVBDEC_Init(MPV_IXA *ixa) {
    Sint8 seq[64];
    Sint8 scan[64];
    Sint32 i;

    for (i = 0; i < 64; i++) {
        seq[i] = i;
    }
    DCT_FsriInitScanTbl(seq, scan);
    for (i = 0; i < 64; i++) {
        mpvbdec_zigzag[i] = scan[zigzag2seq[i]];
        mpvbdec_dfl_iqm[scan[i]] = org_iqm[i];
    }
    mpvbdec_SetupIxa(ixa);
}

/* Enters the tables into the memory that all handles share. (Xbox 0x3663F0) */
static void mpvbdec_SetupIxa(MPV_IXA *ixa) {
    Sint8 *zigzag;
    Sint16 *bitmsk;

    zigzag = ixa->zigzag;
    if (zigzag != NULL) {
        UTY_MemcpyDword((Uint32 *)zigzag, (Uint32 *)mpvbdec_zigzag, sizeof(mpvbdec_zigzag) / 4);
    }
    bitmsk = ixa->bitmsk;
    if (bitmsk != NULL) {
        UTY_MemcpyDword((Uint32 *)bitmsk, (Uint32 *)mpvbdec_bitmsk, sizeof(mpvbdec_bitmsk) / 4);
    }
    memcpy(ixa->group_tbl, group_tbl, sizeof(group_tbl));
    ixa->rl[0].tbl = mpvvlc_run_level_4 - 8;
    ixa->rl[0].bits = 21;
    ixa->rl[1].tbl = mpvvlc_run_level_2 - 16;
    ixa->rl[1].bits = 19;
    ixa->rl[2].tbl = mpvvlc_run_level_1 - 16;
    ixa->rl[2].bits = 18;
    ixa->rl[3].tbl = mpvvlc_run_level_0a - 16;
    ixa->rl[3].bits = 17;
    ixa->rl[4].tbl = mpvvlc_run_level_0b - 16;
    ixa->rl[4].bits = 16;
    ixa->rl[5].tbl = mpvvlc_run_level_0c - 16;
    ixa->rl[5].bits = 15;
}
