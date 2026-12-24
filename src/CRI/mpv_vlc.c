/* CRI MPV (mpv_vlc.c): the tables for the variable-length codes. MPVVLC_Init makes them, and copies
 * the smaller ones into the memory that all handles share (MPV_IXA), when there is one.
 *
 * The client of MapleStory 2 has all functions of this file. The GameCube compiler expanded those
 * that only call others for one group of tables, such as mpvvlc_InitMbai, and those that set the
 * pointers of the decoders.
 *
 * The entries (Sint16 unless noted):
 *   run/level (Uint32):        (len << 16) | (level << 8) | run
 *   run/level, long codes:     (level << 8) | run
 *   DC size (Sint8):           (size << 4) | len
 *   coded block pattern:       (cbp << 8) | len, bits 15 and 14 repeat the two chroma bits
 *   motion code:               (len << 8) | (Uint8)code, 0x7F = invalid
 *   macroblock_type:           (type << 8) | len
 *   macroblock_address_inc:    (type << 10) | (inc << 4) | len
 *                              (inc 34: stuffing, 35: escape, 36: error) */
#include <stddef.h>

#include "CRI/cri_xpt.h"
#include "CRI/mpv.h"
#include "CRI/uty.h"

#define MPVVLC_VLC_AREA_SIZE 0x5B0

#define RL(len, level, run) (((len) << 16) | ((level) << 8) | (run))
#define LEVRUN(level, run) (((level) << 8) | (run))
/* packed table entries; DCSIZ fills Sint8 tables and CBP Sint16 tables, so both narrow
 * explicitly */
#define DCSIZ(size, len) ((Sint8)(((size) << 4) | (len)))
#define CBP(cbp, len) ((Sint16)((((cbp) & 3) << 14) | ((cbp) << 8) | (len)))
#define MV(len, code) (((len) << 8) | (Uint8)(code))
#define MBTYPE(type, len) (((type) << 8) | (len))
#define MBAI(type, inc, len) (((type) << 10) | ((inc) << 4) | (len))

/* run/level tables of the fixed-length code groups (rodata, copied into the VLC area) */
static const Sint16 mpvvlt_run_level_0c[16] = {
    LEVRUN(18, 1), LEVRUN(17, 1), LEVRUN(16, 1), LEVRUN(15, 1), LEVRUN(3, 6),  LEVRUN(2, 16),
    LEVRUN(2, 15), LEVRUN(2, 14), LEVRUN(2, 13), LEVRUN(2, 12), LEVRUN(2, 11), LEVRUN(1, 31),
    LEVRUN(1, 30), LEVRUN(1, 29), LEVRUN(1, 28), LEVRUN(1, 27),
};
static const Sint16 mpvvlt_run_level_0b[16] = {
    LEVRUN(40, 0), LEVRUN(39, 0), LEVRUN(38, 0), LEVRUN(37, 0), LEVRUN(36, 0), LEVRUN(35, 0),
    LEVRUN(34, 0), LEVRUN(33, 0), LEVRUN(32, 0), LEVRUN(14, 1), LEVRUN(13, 1), LEVRUN(12, 1),
    LEVRUN(11, 1), LEVRUN(10, 1), LEVRUN(9, 1),  LEVRUN(8, 1),
};
static const Sint16 mpvvlt_run_level_0a[16] = {
    LEVRUN(31, 0), LEVRUN(30, 0), LEVRUN(29, 0), LEVRUN(28, 0), LEVRUN(27, 0), LEVRUN(26, 0),
    LEVRUN(25, 0), LEVRUN(24, 0), LEVRUN(23, 0), LEVRUN(22, 0), LEVRUN(21, 0), LEVRUN(20, 0),
    LEVRUN(19, 0), LEVRUN(18, 0), LEVRUN(17, 0), LEVRUN(16, 0),
};
static const Sint16 mpvvlt_run_level_1[16] = {
    LEVRUN(2, 10), LEVRUN(2, 9),  LEVRUN(3, 5),  LEVRUN(4, 3),  LEVRUN(5, 2),  LEVRUN(7, 1),
    LEVRUN(6, 1),  LEVRUN(15, 0), LEVRUN(14, 0), LEVRUN(13, 0), LEVRUN(12, 0), LEVRUN(1, 26),
    LEVRUN(1, 25), LEVRUN(1, 24), LEVRUN(1, 23), LEVRUN(1, 22),
};
static const Sint16 mpvvlt_run_level_2[16] = {
    LEVRUN(11, 0), LEVRUN(2, 8),  LEVRUN(3, 4), LEVRUN(10, 0), LEVRUN(4, 2),  LEVRUN(2, 7),
    LEVRUN(1, 21), LEVRUN(1, 20), LEVRUN(9, 0), LEVRUN(1, 19), LEVRUN(1, 18), LEVRUN(5, 1),
    LEVRUN(3, 3),  LEVRUN(8, 0),  LEVRUN(2, 6), LEVRUN(1, 17),
};
static const Sint16 mpvvlt_run_level_4[8] = {
    LEVRUN(1, 16), LEVRUN(2, 5),  LEVRUN(7, 0),  LEVRUN(3, 2),
    LEVRUN(4, 1),  LEVRUN(1, 15), LEVRUN(1, 14), LEVRUN(2, 4),
};

/* the tables that the decoders use: those of this file or their copies */
Sint16 *mpvvlc_mbai_i_0;
Sint16 *mpvvlc_mbai_i_1;
Sint16 *mpvvlc_mbai_p_0;
Sint16 *mpvvlc_mbai_p_1;
Sint16 *mpvvlc_mbai_b_0;
Sint16 *mpvvlc_mbai_b_1;
Sint16 *mpvvlc_p_mbtype;
Sint16 *mpvvlc_b_mbtype;
Sint16 *mpvvlc_motion_0;
Sint16 *mpvvlc_motion_1;
Sint16 *mpvvlc_cbp;
Sint8 *mpvvlc_y_dcsiz;
Sint8 *mpvvlc_c_dcsiz;
Sint8 *mpvvlc2_y_dcsiz;
Sint8 *mpvvlc2_c_dcsiz;
Sint16 *mpvvlc_run_level_0c;
Sint16 *mpvvlc_run_level_0b;
Sint16 *mpvvlc_run_level_0a;
Sint16 *mpvvlc_run_level_1;
Sint16 *mpvvlc_run_level_2;
Sint16 *mpvvlc_run_level_4;
Uint32 *mpvvlc_run_level_8;

static Sint16 mpvvlt_mbai_i_0[0x100];
static Sint16 mpvvlt_mbai_i_1[0x40];
static Sint16 mpvvlt_mbai_p_0[0x80];
static Sint16 mpvvlt_mbai_p_1[0x20];
static Sint16 mpvvlt_mbai_b_0[0x80];
static Sint16 mpvvlt_mbai_b_1[0x20];
static Sint16 mpvvlt_p_mbtype[0x20];
static Sint16 mpvvlt_b_mbtype[0x40];
static Sint16 mpvvlt_motion_0[0x80];
static Sint16 mpvvlt_motion_1[0x20];
static Sint16 mpvvlt_cbp[0x200];
static Sint8 mpvvlt_y_dcsiz[0x80];
static Sint8 mpvvlt_c_dcsiz[0x80];
static Sint8 mpvvlt2_y_dcsiz[0x400];
static Sint8 mpvvlt2_c_dcsiz[0x400];
static Uint32 mpvvlt_run_level_8[0x80];

static void mpvvlc_InitMbai(void);
static void mpvvlc_InitMbaiIpic(void);
static void mpvvlc_InitMbaiPpic(void);
static void mpvvlc_InitMbaiBpic(void);
static void mpvvlc_InitMbType(void);
static void mpvvlc_InitMbTypePpic(void);
static void mpvvlc_InitMbTypeBpic(void);
static void mpvvlc_InitMotion(void);
static void mpvvlc_InitCbp(void);
static Sint16 *mpvvlc_InitCbpSub1(Sint16 *p);
static Sint16 *mpvvlc_InitCbpSub2(Sint16 *p);
static void mpvvlc_InitDcSiz(void);
static void mpvvlc_InitDcSizY(void);
static void mpvvlc_InitDcSizC(void);
static void mpvvlc2_InitDcSizY(void);
static void mpvvlc2_InitDcSizC(void);
static void mpvvlc_InitIntRunLevel(void);
static void mpvvlc_SetDflPtr(void);
static void mpvvlc_SetupVlc(Uint8 *vlc);
static Uint8 *mpvvlc_SetVlcRunLevel(Uint8 *p);
static Uint8 *mpvvlc_SetVlcDcSiz(Uint8 *p);
static Uint8 *mpvvlc_SetVlcMotion(Uint8 *p);
static Uint8 *mpvvlc_SetVlcMbType(Uint8 *p);

/* Whether the tables that mpvvlc_SetupVlc copies are too large for their area. */
Sint32 MPVVLC_IsVlcSizErr(void) {
    Sint32 siz;
    Sint32 sz = sizeof(Sint16);

    if (sz != 2) {
        return TRUE;
    }
    siz = MPVVLC_VLC_AREA_SIZE -
          (sizeof(mpvvlt_run_level_8) + sizeof(mpvvlt_run_level_4) + sizeof(mpvvlt_run_level_2) +
           sizeof(mpvvlt_run_level_1) + sizeof(mpvvlt_run_level_0a) + sizeof(mpvvlt_run_level_0b) +
           sizeof(mpvvlt_run_level_0c) + sizeof(mpvvlt_y_dcsiz) + sizeof(mpvvlt_c_dcsiz) +
           sizeof(mpvvlt_motion_0) + sizeof(mpvvlt_motion_1) + sizeof(mpvvlt_p_mbtype) +
           sizeof(mpvvlt_b_mbtype));
    return siz < 0;
}

/* Makes all tables. vlc is the area for the copies of the smaller ones, or NULL. */
void MPVVLC_Init(Uint8 *vlc, MPV_IXA *ixa) {
    mpvvlc_InitMbai();
    mpvvlc_InitMbType();
    mpvvlc_InitMotion();
    mpvvlc_InitCbp();
    mpvvlc_InitDcSiz();
    mpvvlc_InitIntRunLevel();
    mpvvlc_SetDflPtr();
    if (vlc != NULL) {
        mpvvlc_SetupVlc(vlc);
    }
}

static void mpvvlc_InitMbai(void) {
    mpvvlc_InitMbaiIpic();
    mpvvlc_InitMbaiPpic();
    mpvvlc_InitMbaiBpic();
}

/* The next n entries of a table: the value v. Rows with a single entry are loops, too: written as
 * stores they would make mpvvlc_InitMbTypePpic small enough to be expanded in MPVVLC_Init. */
#define MPVVLC_SET(v, n)                                                                           \
    {                                                                                              \
        Sint32 i;                                                                                  \
        for (i = 0; i < (n); i++) {                                                                \
            *p++ = (v);                                                                            \
        }                                                                                          \
    }

/* I picture: the increments of one code length `len`; `n` entries per macroblock_type ('1' intra,
 * '01' intra+quant) */
#define MPVVLC_SET_MBAI_I(kmax, kmin, len, n)                                                      \
    {                                                                                              \
        Sint32 k;                                                                                  \
        Sint16 v;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            v = MBAI(MPV_MBT_INTRA | MPV_MBT_QUANT, k, (len) + 2);                                 \
            MPVVLC_SET(v, n);                                                                      \
            v = MBAI(MPV_MBT_INTRA, k, (len) + 1);                                                 \
            MPVVLC_SET(v, n);                                                                      \
        }                                                                                          \
    }

/* macroblock_address_increment table for I pictures (type fixed to intra): 12-bit and 8-bit
 * halves. */
static void mpvvlc_InitMbaiIpic(void) {
    Sint16 *p;

    p = mpvvlt_mbai_i_0;
    MPVVLC_SET(MBAI(0, MPV_MBAI_ERROR, 0), 16);
    MPVVLC_SET(MBAI(0, MPV_MBAI_ESCAPE, 11), 2);
    MPVVLC_SET(MBAI(0, MPV_MBAI_ERROR, 0), 12);
    MPVVLC_SET(MBAI(0, MPV_MBAI_STUFFING, 11), 2);
    MPVVLC_SET(MBAI(0, MPV_MBAI_ERROR, 0), 16);
    MPVVLC_SET_MBAI_I(33, 22, 11, 1);
    MPVVLC_SET_MBAI_I(21, 16, 10, 2);
    MPVVLC_SET_MBAI_I(15, 10, 8, 8);
    MPVVLC_SET_MBAI_I(9, 8, 7, 16);

    p = mpvvlt_mbai_i_1;
    MPVVLC_SET(MBAI(0, MPV_MBAI_ERROR, 0), 4);
    MPVVLC_SET_MBAI_I(7, 6, 5, 1);
    MPVVLC_SET_MBAI_I(5, 4, 4, 2);
    MPVVLC_SET_MBAI_I(3, 2, 3, 4);
    MPVVLC_SET_MBAI_I(1, 1, 1, 16);
}

#define MBT_P_MC (MPV_MBT_FIXED | MPV_MBT_FORWARD)
#define MBT_P_PAT (MPV_MBT_FIXED | MPV_MBT_PATTERN)
#define MBT_P_MCPAT (MPV_MBT_FIXED | MPV_MBT_FORWARD | MPV_MBT_PATTERN)

/* P picture: the increments of one code length `len` with 0..4 bits of the macroblock_type
 * ('1' mc+pattern, '01' pattern, '001' mc) in the look-ahead */
#define MPVVLC_SET_MBAI_P0(kmax, kmin, len)                                                        \
    {                                                                                              \
        Sint32 k;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            MPVVLC_SET(MBAI(0, k, (len)), 1);                                                      \
        }                                                                                          \
    }
#define MPVVLC_SET_MBAI_P1(kmax, kmin, len)                                                        \
    {                                                                                              \
        Sint32 k;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            MPVVLC_SET(MBAI(0, k, (len)), 1);                                                      \
            MPVVLC_SET(MBAI(MBT_P_MCPAT, k, (len) + 1), 1);                                        \
        }                                                                                          \
    }
#define MPVVLC_SET_MBAI_P2(kmax, kmin, len)                                                        \
    {                                                                                              \
        Sint32 k;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            MPVVLC_SET(MBAI(0, k, (len)), 1);                                                      \
            MPVVLC_SET(MBAI(MBT_P_PAT, k, (len) + 2), 1);                                          \
            MPVVLC_SET(MBAI(MBT_P_MCPAT, k, (len) + 1), 2);                                        \
        }                                                                                          \
    }
#define MPVVLC_SET_MBAI_P3(kmax, kmin, len)                                                        \
    {                                                                                              \
        Sint32 k;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            MPVVLC_SET(MBAI(0, k, (len)), 1);                                                      \
            MPVVLC_SET(MBAI(MBT_P_MC, k, (len) + 3), 1);                                           \
            MPVVLC_SET(MBAI(MBT_P_PAT, k, (len) + 2), 2);                                          \
            MPVVLC_SET(MBAI(MBT_P_MCPAT, k, (len) + 1), 4);                                        \
        }                                                                                          \
    }
#define MPVVLC_SET_MBAI_P4(kmax, kmin, len)                                                        \
    {                                                                                              \
        Sint32 k;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            MPVVLC_SET(MBAI(0, k, (len)), 2);                                                      \
            MPVVLC_SET(MBAI(MBT_P_MC, k, (len) + 3), 2);                                           \
            MPVVLC_SET(MBAI(MBT_P_PAT, k, (len) + 2), 4);                                          \
            MPVVLC_SET(MBAI(MBT_P_MCPAT, k, (len) + 1), 8);                                        \
        }                                                                                          \
    }

/* macroblock_address_increment table for P pictures. */
static void mpvvlc_InitMbaiPpic(void) {
    Sint16 *p;

    p = mpvvlt_mbai_p_0;
    MPVVLC_SET(MBAI(0, MPV_MBAI_ERROR, 0), 8);
    MPVVLC_SET(MBAI(0, MPV_MBAI_ESCAPE, 11), 1);
    MPVVLC_SET(MBAI(0, MPV_MBAI_ERROR, 0), 6);
    MPVVLC_SET(MBAI(0, MPV_MBAI_STUFFING, 11), 1);
    MPVVLC_SET(MBAI(0, MPV_MBAI_ERROR, 0), 8);
    MPVVLC_SET_MBAI_P0(33, 22, 11);
    MPVVLC_SET_MBAI_P1(21, 16, 10);
    MPVVLC_SET_MBAI_P3(15, 10, 8);
    MPVVLC_SET_MBAI_P4(9, 8, 7);

    p = mpvvlt_mbai_p_1;
    MPVVLC_SET(MBAI(0, MPV_MBAI_ERROR, 0), 2);
    MPVVLC_SET_MBAI_P0(7, 6, 5);
    MPVVLC_SET_MBAI_P1(5, 4, 4);
    MPVVLC_SET_MBAI_P2(3, 2, 3);
    MPVVLC_SET_MBAI_P4(1, 1, 1);
}

#define MBT_B_FWD (MPV_MBT_FIXED | MPV_MBT_FORWARD)
#define MBT_B_FWDPAT (MPV_MBT_FIXED | MPV_MBT_FORWARD | MPV_MBT_PATTERN)
#define MBT_B_BWD (MPV_MBT_FIXED | MPV_MBT_BACKWARD)
#define MBT_B_BWDPAT (MPV_MBT_FIXED | MPV_MBT_BACKWARD | MPV_MBT_PATTERN)
#define MBT_B_BI (MPV_MBT_FIXED | MPV_MBT_FORWARD | MPV_MBT_BACKWARD)
#define MBT_B_BIPAT (MPV_MBT_FIXED | MPV_MBT_FORWARD | MPV_MBT_BACKWARD | MPV_MBT_PATTERN)

/* B picture: the increments of one code length `len` with 0..4 bits of the macroblock_type
 * ('10' fwd+bwd, '11' fwd+bwd+pattern, '010' bwd, '011' bwd+pattern, '0010' fwd, '0011'
 * fwd+pattern) in the look-ahead */
#define MPVVLC_SET_MBAI_B0(kmax, kmin, len)                                                        \
    {                                                                                              \
        Sint32 k;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            MPVVLC_SET(MBAI(0, k, (len)), 1);                                                      \
        }                                                                                          \
    }
#define MPVVLC_SET_MBAI_B1(kmax, kmin, len)                                                        \
    {                                                                                              \
        Sint32 k;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            MPVVLC_SET(MBAI(0, k, (len)), 2);                                                      \
        }                                                                                          \
    }
#define MPVVLC_SET_MBAI_B2(kmax, kmin, len)                                                        \
    {                                                                                              \
        Sint32 k;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            MPVVLC_SET(MBAI(0, k, (len)), 2);                                                      \
            MPVVLC_SET(MBAI(MBT_B_BI, k, (len) + 2), 1);                                           \
            MPVVLC_SET(MBAI(MBT_B_BIPAT, k, (len) + 2), 1);                                        \
        }                                                                                          \
    }
#define MPVVLC_SET_MBAI_B3(kmax, kmin, len)                                                        \
    {                                                                                              \
        Sint32 k;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            MPVVLC_SET(MBAI(0, k, (len)), 2);                                                      \
            MPVVLC_SET(MBAI(MBT_B_BWD, k, (len) + 3), 1);                                          \
            MPVVLC_SET(MBAI(MBT_B_BWDPAT, k, (len) + 3), 1);                                       \
            MPVVLC_SET(MBAI(MBT_B_BI, k, (len) + 2), 2);                                           \
            MPVVLC_SET(MBAI(MBT_B_BIPAT, k, (len) + 2), 2);                                        \
        }                                                                                          \
    }
#define MPVVLC_SET_MBAI_B4(kmax, kmin, len)                                                        \
    {                                                                                              \
        Sint32 k;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            MPVVLC_SET(MBAI(0, k, (len)), 2);                                                      \
            MPVVLC_SET(MBAI(MBT_B_FWD, k, (len) + 4), 1);                                          \
            MPVVLC_SET(MBAI(MBT_B_FWDPAT, k, (len) + 4), 1);                                       \
            MPVVLC_SET(MBAI(MBT_B_BWD, k, (len) + 3), 2);                                          \
            MPVVLC_SET(MBAI(MBT_B_BWDPAT, k, (len) + 3), 2);                                       \
            MPVVLC_SET(MBAI(MBT_B_BI, k, (len) + 2), 4);                                           \
            MPVVLC_SET(MBAI(MBT_B_BIPAT, k, (len) + 2), 4);                                        \
        }                                                                                          \
    }

/* macroblock_address_increment table for B pictures. */
static void mpvvlc_InitMbaiBpic(void) {
    Sint16 *p;

    p = mpvvlt_mbai_b_0;
    MPVVLC_SET(MBAI(0, MPV_MBAI_ERROR, 0), 8);
    MPVVLC_SET(MBAI(0, MPV_MBAI_ESCAPE, 11), 1);
    MPVVLC_SET(MBAI(0, MPV_MBAI_ERROR, 0), 6);
    MPVVLC_SET(MBAI(0, MPV_MBAI_STUFFING, 11), 1);
    MPVVLC_SET(MBAI(0, MPV_MBAI_ERROR, 0), 8);
    MPVVLC_SET_MBAI_B0(33, 22, 11);
    MPVVLC_SET_MBAI_B1(21, 16, 10);
    MPVVLC_SET_MBAI_B3(15, 10, 8);
    MPVVLC_SET_MBAI_B4(9, 8, 7);

    p = mpvvlt_mbai_b_1;
    MPVVLC_SET(MBAI(0, MPV_MBAI_ERROR, 0), 2);
    MPVVLC_SET_MBAI_B0(7, 6, 5);
    MPVVLC_SET_MBAI_B1(5, 4, 4);
    MPVVLC_SET_MBAI_B2(3, 2, 3);
    MPVVLC_SET_MBAI_B4(1, 1, 1);
}

static void mpvvlc_InitMbType(void) {
    mpvvlc_InitMbTypePpic();
    mpvvlc_InitMbTypeBpic();
}

/* macroblock_type table for P pictures (B.2b), 5-bit look-ahead */
static void mpvvlc_InitMbTypePpic(void) {
    Sint16 *p;

    p = mpvvlt_p_mbtype;
    MPVVLC_SET(MBTYPE(MPV_MBT_INTRA | MPV_MBT_QUANT, 6), 1);
    MPVVLC_SET(MBTYPE(MPV_MBT_PATTERN | MPV_MBT_QUANT, 5), 1);
    MPVVLC_SET(MBTYPE(MPV_MBT_FORWARD | MPV_MBT_PATTERN | MPV_MBT_QUANT, 5), 1);
    MPVVLC_SET(MBTYPE(MPV_MBT_INTRA, 5), 1);
    MPVVLC_SET(MBTYPE(MPV_MBT_FORWARD, 3), 4);
    MPVVLC_SET(MBTYPE(MPV_MBT_PATTERN, 2), 8);
    MPVVLC_SET(MBTYPE(MPV_MBT_FORWARD | MPV_MBT_PATTERN, 1), 16);
}

/* B picture macroblock_type, 6-bit look-ahead */
static void mpvvlc_InitMbTypeBpic(void) {
    Sint16 *p;

    p = mpvvlt_b_mbtype;
    MPVVLC_SET(MBTYPE(0x1F, 0), 1);
    MPVVLC_SET(MBTYPE(MPV_MBT_INTRA | MPV_MBT_QUANT, 6), 1);
    MPVVLC_SET(MBTYPE(MPV_MBT_BACKWARD | MPV_MBT_PATTERN | MPV_MBT_QUANT, 6), 1);
    MPVVLC_SET(MBTYPE(MPV_MBT_FORWARD | MPV_MBT_PATTERN | MPV_MBT_QUANT, 6), 1);
    MPVVLC_SET(MBTYPE(MPV_MBT_FORWARD | MPV_MBT_BACKWARD | MPV_MBT_PATTERN | MPV_MBT_QUANT, 5), 2);
    MPVVLC_SET(MBTYPE(MPV_MBT_INTRA, 5), 2);
    MPVVLC_SET(MBTYPE(MPV_MBT_FORWARD, 4), 4);
    MPVVLC_SET(MBTYPE(MPV_MBT_FORWARD | MPV_MBT_PATTERN, 4), 4);
    MPVVLC_SET(MBTYPE(MPV_MBT_BACKWARD, 3), 8);
    MPVVLC_SET(MBTYPE(MPV_MBT_BACKWARD | MPV_MBT_PATTERN, 3), 8);
    MPVVLC_SET(MBTYPE(MPV_MBT_FORWARD | MPV_MBT_BACKWARD, 2), 16);
    MPVVLC_SET(MBTYPE(MPV_MBT_FORWARD | MPV_MBT_BACKWARD | MPV_MBT_PATTERN, 2), 16);
}

/* the +-code pairs of one motion_code length: n entries each */
#define MPVVLC_SET_MOTION(len, kmax, kmin, n)                                                      \
    {                                                                                              \
        Sint32 k;                                                                                  \
        Sint16 v;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            v = MV(len, k);                                                                        \
            MPVVLC_SET(v, n);                                                                      \
            v = MV(len, -k);                                                                       \
            MPVVLC_SET(v, n);                                                                      \
        }                                                                                          \
    }

/* The codes of one motion_code length without a negative half: n entries each. The only one is code
 * 0. The original has the loop over the codes here as well: with a plain row of 16 entries
 * mpvvlc_InitMotion is two instructions shorter. */
#define MPVVLC_SET_MOTION1(len, kmax, kmin, n)                                                     \
    {                                                                                              \
        Sint32 k;                                                                                  \
        Sint16 v;                                                                                  \
        for (k = (kmax); k >= (kmin); k--) {                                                       \
            v = MV(len, k);                                                                        \
            MPVVLC_SET(v, n);                                                                      \
        }                                                                                          \
    }

/* motion_code: 11-bit look-ahead, table 0 for codes with four leading zeros */
static void mpvvlc_InitMotion(void) {
    Sint16 *p;

    p = mpvvlt_motion_0;
    MPVVLC_SET(0x7F, 24);
    MPVVLC_SET_MOTION(11, 16, 11, 1);
    MPVVLC_SET_MOTION(10, 10, 8, 2);
    MPVVLC_SET_MOTION(8, 7, 5, 8);
    MPVVLC_SET_MOTION(7, 4, 4, 16);

    p = mpvvlt_motion_1;
    MPVVLC_SET(0x7F, 2);
    MPVVLC_SET_MOTION(5, 3, 3, 1);
    MPVVLC_SET_MOTION(4, 2, 2, 2);
    MPVVLC_SET_MOTION(3, 1, 1, 4);
    MPVVLC_SET_MOTION1(1, 0, 0, 16);
}

/* coded_block_pattern table (B.3) with the two chrominance bits repeated in bits 15/14 */
static void mpvvlc_InitCbp(void) {
    Sint16 *p;

    p = mpvvlc_InitCbpSub1(mpvvlt_cbp);
    mpvvlc_InitCbpSub2(p);
}

/* coded_block_pattern, 9-bit look-ahead: the 64 entries of the codes with three leading zeros */
static Sint16 *mpvvlc_InitCbpSub1(Sint16 *p) {
    MPVVLC_SET(CBP(0, 0), 2);
    MPVVLC_SET(CBP(39, 9), 1);
    MPVVLC_SET(CBP(27, 9), 1);
    MPVVLC_SET(CBP(59, 9), 1);
    MPVVLC_SET(CBP(55, 9), 1);
    MPVVLC_SET(CBP(47, 9), 1);
    MPVVLC_SET(CBP(31, 9), 1);
    MPVVLC_SET(CBP(58, 8), 2);
    MPVVLC_SET(CBP(54, 8), 2);
    MPVVLC_SET(CBP(46, 8), 2);
    MPVVLC_SET(CBP(30, 8), 2);
    MPVVLC_SET(CBP(57, 8), 2);
    MPVVLC_SET(CBP(53, 8), 2);
    MPVVLC_SET(CBP(45, 8), 2);
    MPVVLC_SET(CBP(29, 8), 2);
    MPVVLC_SET(CBP(38, 8), 2);
    MPVVLC_SET(CBP(26, 8), 2);
    MPVVLC_SET(CBP(37, 8), 2);
    MPVVLC_SET(CBP(25, 8), 2);
    MPVVLC_SET(CBP(43, 8), 2);
    MPVVLC_SET(CBP(23, 8), 2);
    MPVVLC_SET(CBP(51, 8), 2);
    MPVVLC_SET(CBP(15, 8), 2);
    MPVVLC_SET(CBP(42, 8), 2);
    MPVVLC_SET(CBP(22, 8), 2);
    MPVVLC_SET(CBP(50, 8), 2);
    MPVVLC_SET(CBP(14, 8), 2);
    MPVVLC_SET(CBP(41, 8), 2);
    MPVVLC_SET(CBP(21, 8), 2);
    MPVVLC_SET(CBP(49, 8), 2);
    MPVVLC_SET(CBP(13, 8), 2);
    MPVVLC_SET(CBP(35, 8), 2);
    MPVVLC_SET(CBP(19, 8), 2);
    MPVVLC_SET(CBP(11, 8), 2);
    MPVVLC_SET(CBP(7, 8), 2);
    return p;
}

/* the remaining 448 entries (codes 001... to 111...) */
static Sint16 *mpvvlc_InitCbpSub2(Sint16 *p) {
    MPVVLC_SET(CBP(34, 7), 4);
    MPVVLC_SET(CBP(18, 7), 4);
    MPVVLC_SET(CBP(10, 7), 4);
    MPVVLC_SET(CBP(6, 7), 4);
    MPVVLC_SET(CBP(33, 7), 4);
    MPVVLC_SET(CBP(17, 7), 4);
    MPVVLC_SET(CBP(9, 7), 4);
    MPVVLC_SET(CBP(5, 7), 4);
    MPVVLC_SET(CBP(63, 6), 8);
    MPVVLC_SET(CBP(3, 6), 8);
    MPVVLC_SET(CBP(36, 6), 8);
    MPVVLC_SET(CBP(24, 6), 8);
    MPVVLC_SET(CBP(62, 5), 16);
    MPVVLC_SET(CBP(2, 5), 16);
    MPVVLC_SET(CBP(61, 5), 16);
    MPVVLC_SET(CBP(1, 5), 16);
    MPVVLC_SET(CBP(56, 5), 16);
    MPVVLC_SET(CBP(52, 5), 16);
    MPVVLC_SET(CBP(44, 5), 16);
    MPVVLC_SET(CBP(28, 5), 16);
    MPVVLC_SET(CBP(40, 5), 16);
    MPVVLC_SET(CBP(20, 5), 16);
    MPVVLC_SET(CBP(48, 5), 16);
    MPVVLC_SET(CBP(12, 5), 16);
    MPVVLC_SET(CBP(32, 4), 32);
    MPVVLC_SET(CBP(16, 4), 32);
    MPVVLC_SET(CBP(8, 4), 32);
    MPVVLC_SET(CBP(4, 4), 32);
    MPVVLC_SET(CBP(60, 3), 64);
    return p;
}

static void mpvvlc_InitDcSiz(void) {
    mpvvlc_InitDcSizY();
    mpvvlc_InitDcSizC();
    mpvvlc2_InitDcSizY();
    mpvvlc2_InitDcSizC();
}

/* dct_dc_size_luminance, 7-bit look-ahead */
static void mpvvlc_InitDcSizY(void) {
    Sint8 *p;

    p = mpvvlt_y_dcsiz;
    MPVVLC_SET(DCSIZ(1, 2), 32);
    MPVVLC_SET(DCSIZ(2, 2), 32);
    MPVVLC_SET(DCSIZ(0, 3), 16);
    MPVVLC_SET(DCSIZ(3, 3), 16);
    MPVVLC_SET(DCSIZ(4, 3), 16);
    MPVVLC_SET(DCSIZ(5, 4), 8);
    MPVVLC_SET(DCSIZ(6, 5), 4);
    MPVVLC_SET(DCSIZ(7, 6), 2);
    MPVVLC_SET(DCSIZ(8, 7), 2);
}

/* dct_dc_size_chrominance, 7-bit look-ahead */
static void mpvvlc_InitDcSizC(void) {
    Sint8 *p;

    p = mpvvlt_c_dcsiz;
    MPVVLC_SET(DCSIZ(0, 2), 32);
    MPVVLC_SET(DCSIZ(1, 2), 32);
    MPVVLC_SET(DCSIZ(2, 2), 32);
    MPVVLC_SET(DCSIZ(3, 3), 16);
    MPVVLC_SET(DCSIZ(4, 4), 8);
    MPVVLC_SET(DCSIZ(5, 5), 4);
    MPVVLC_SET(DCSIZ(6, 6), 2);
    MPVVLC_SET(DCSIZ(7, 7), 1);
    MPVVLC_SET(DCSIZ(8, 8), 1);
}

/* MPEG-2 dct_dc_size_luminance, 10-bit look-ahead (sizes up to 11) */
static void mpvvlc2_InitDcSizY(void) {
    Sint8 *p;

    p = mpvvlt2_y_dcsiz;
    MPVVLC_SET(DCSIZ(1, 2), 256);
    MPVVLC_SET(DCSIZ(2, 2), 256);
    MPVVLC_SET(DCSIZ(0, 3), 128);
    MPVVLC_SET(DCSIZ(3, 3), 128);
    MPVVLC_SET(DCSIZ(4, 3), 128);
    MPVVLC_SET(DCSIZ(5, 4), 64);
    MPVVLC_SET(DCSIZ(6, 5), 32);
    MPVVLC_SET(DCSIZ(7, 6), 16);
    MPVVLC_SET(DCSIZ(8, 7), 8);
    MPVVLC_SET(DCSIZ(9, 8), 4);
    MPVVLC_SET(DCSIZ(10, 9), 2);
    MPVVLC_SET(DCSIZ(11, 9), 2);
}

/* MPEG-2 dct_dc_size_chrominance, 10-bit look-ahead */
static void mpvvlc2_InitDcSizC(void) {
    Sint8 *p;

    p = mpvvlt2_c_dcsiz;
    MPVVLC_SET(DCSIZ(0, 2), 256);
    MPVVLC_SET(DCSIZ(1, 2), 256);
    MPVVLC_SET(DCSIZ(2, 2), 256);
    MPVVLC_SET(DCSIZ(3, 3), 128);
    MPVVLC_SET(DCSIZ(4, 4), 64);
    MPVVLC_SET(DCSIZ(5, 5), 32);
    MPVVLC_SET(DCSIZ(6, 6), 16);
    MPVVLC_SET(DCSIZ(7, 7), 8);
    MPVVLC_SET(DCSIZ(8, 8), 4);
    MPVVLC_SET(DCSIZ(9, 9), 2);
    MPVVLC_SET(DCSIZ(10, 10), 1);
    MPVVLC_SET(DCSIZ(11, 10), 1);
}

/* dct_coefficient run/level codes up to 8 bits (8-bit look-ahead; 0x4040 = escape) */
static void mpvvlc_InitIntRunLevel(void) {
    Uint32 *p;

    p = mpvvlt_run_level_8;
    MPVVLC_SET(RL(0, 0, 0), 4);
    MPVVLC_SET(RL(6, 0x40, MPV_RUN_ESCAPE), 4);
    MPVVLC_SET(RL(8, 2, 2), 2);
    MPVVLC_SET(RL(8, 1, 9), 2);
    MPVVLC_SET(RL(8, 4, 0), 2);
    MPVVLC_SET(RL(8, 1, 8), 2);
    MPVVLC_SET(RL(7, 1, 7), 4);
    MPVVLC_SET(RL(7, 1, 6), 4);
    MPVVLC_SET(RL(7, 2, 1), 4);
    MPVVLC_SET(RL(7, 1, 5), 4);
    MPVVLC_SET(RL(9, 1, 13), 1);
    MPVVLC_SET(RL(9, 6, 0), 1);
    MPVVLC_SET(RL(9, 1, 12), 1);
    MPVVLC_SET(RL(9, 1, 11), 1);
    MPVVLC_SET(RL(9, 2, 3), 1);
    MPVVLC_SET(RL(9, 3, 1), 1);
    MPVVLC_SET(RL(9, 5, 0), 1);
    MPVVLC_SET(RL(9, 1, 10), 1);
    MPVVLC_SET(RL(6, 3, 0), 8);
    MPVVLC_SET(RL(6, 1, 4), 8);
    MPVVLC_SET(RL(6, 1, 3), 8);
    MPVVLC_SET(RL(5, 2, 0), 16);
    MPVVLC_SET(RL(5, 1, 2), 16);
    MPVVLC_SET(RL(4, 1, 1), 32);
}

/* Lets the decoders use the tables of this file. */
static void mpvvlc_SetDflPtr(void) {
    mpvvlc_mbai_i_0 = mpvvlt_mbai_i_0;
    mpvvlc_mbai_i_1 = mpvvlt_mbai_i_1;
    mpvvlc_mbai_p_0 = mpvvlt_mbai_p_0;
    mpvvlc_mbai_p_1 = mpvvlt_mbai_p_1;
    mpvvlc_mbai_b_0 = mpvvlt_mbai_b_0;
    mpvvlc_mbai_b_1 = mpvvlt_mbai_b_1;
    mpvvlc_p_mbtype = mpvvlt_p_mbtype;
    mpvvlc_b_mbtype = mpvvlt_b_mbtype;
    mpvvlc_motion_0 = mpvvlt_motion_0;
    mpvvlc_motion_1 = mpvvlt_motion_1;
    mpvvlc_cbp = mpvvlt_cbp;
    mpvvlc_y_dcsiz = mpvvlt_y_dcsiz;
    mpvvlc_c_dcsiz = mpvvlt_c_dcsiz;
    mpvvlc2_y_dcsiz = mpvvlt2_y_dcsiz;
    mpvvlc2_c_dcsiz = mpvvlt2_c_dcsiz;
    mpvvlc_run_level_0c = (Sint16 *)mpvvlt_run_level_0c;
    mpvvlc_run_level_0b = (Sint16 *)mpvvlt_run_level_0b;
    mpvvlc_run_level_0a = (Sint16 *)mpvvlt_run_level_0a;
    mpvvlc_run_level_1 = (Sint16 *)mpvvlt_run_level_1;
    mpvvlc_run_level_2 = (Sint16 *)mpvvlt_run_level_2;
    mpvvlc_run_level_4 = (Sint16 *)mpvvlt_run_level_4;
    mpvvlc_run_level_8 = mpvvlt_run_level_8;
}

/* Copies the smaller tables into the area vlc, from its end downwards, and lets the decoders use
 * the copies. (Xbox 0x35A890) */
static void mpvvlc_SetupVlc(Uint8 *vlc) {
    Uint8 *p;

    p = mpvvlc_SetVlcRunLevel(vlc + MPVVLC_VLC_AREA_SIZE);
    p = mpvvlc_SetVlcDcSiz(p);
    p = mpvvlc_SetVlcMotion(p);
    mpvvlc_SetVlcMbType(p);
}

/* This function and the next three put their tables below p and return the lowest address.
 * (Xbox 0x35A7E0) */
static Uint8 *mpvvlc_SetVlcRunLevel(Uint8 *p) {
    p -= sizeof(mpvvlt_run_level_8);
    mpvvlc_run_level_8 = (Uint32 *)p;
    UTY_MemcpyDword((Uint32 *)p, mpvvlt_run_level_8, sizeof(mpvvlt_run_level_8) / 4);
    p -= sizeof(mpvvlt_run_level_4);
    mpvvlc_run_level_4 = (Sint16 *)p;
    UTY_MemcpyDword((Uint32 *)p, (Uint32 *)mpvvlt_run_level_4, sizeof(mpvvlt_run_level_4) / 4);
    p -= sizeof(mpvvlt_run_level_2);
    mpvvlc_run_level_2 = (Sint16 *)p;
    UTY_MemcpyDword((Uint32 *)p, (Uint32 *)mpvvlt_run_level_2, sizeof(mpvvlt_run_level_2) / 4);
    p -= sizeof(mpvvlt_run_level_1);
    mpvvlc_run_level_1 = (Sint16 *)p;
    UTY_MemcpyDword((Uint32 *)p, (Uint32 *)mpvvlt_run_level_1, sizeof(mpvvlt_run_level_1) / 4);
    p -= sizeof(mpvvlt_run_level_0a);
    mpvvlc_run_level_0a = (Sint16 *)p;
    UTY_MemcpyDword((Uint32 *)p, (Uint32 *)mpvvlt_run_level_0a, sizeof(mpvvlt_run_level_0a) / 4);
    p -= sizeof(mpvvlt_run_level_0b);
    mpvvlc_run_level_0b = (Sint16 *)p;
    UTY_MemcpyDword((Uint32 *)p, (Uint32 *)mpvvlt_run_level_0b, sizeof(mpvvlt_run_level_0b) / 4);
    p -= sizeof(mpvvlt_run_level_0c);
    mpvvlc_run_level_0c = (Sint16 *)p;
    UTY_MemcpyDword((Uint32 *)p, (Uint32 *)mpvvlt_run_level_0c, sizeof(mpvvlt_run_level_0c) / 4);
    return p;
}

static Uint8 *mpvvlc_SetVlcDcSiz(Uint8 *p) {
    p -= sizeof(mpvvlt_y_dcsiz);
    mpvvlc_y_dcsiz = (Sint8 *)p;
    UTY_MemcpyDword((Uint32 *)p, (Uint32 *)mpvvlt_y_dcsiz, sizeof(mpvvlt_y_dcsiz) / 4);
    p -= sizeof(mpvvlt_c_dcsiz);
    mpvvlc_c_dcsiz = (Sint8 *)p;
    UTY_MemcpyDword((Uint32 *)p, (Uint32 *)mpvvlt_c_dcsiz, sizeof(mpvvlt_c_dcsiz) / 4);
    return p;
}

static Uint8 *mpvvlc_SetVlcMotion(Uint8 *p) {
    p -= sizeof(mpvvlt_motion_0);
    mpvvlc_motion_0 = (Sint16 *)p;
    UTY_MemcpyDword((Uint32 *)p, (Uint32 *)mpvvlt_motion_0, sizeof(mpvvlt_motion_0) / 4);
    p -= sizeof(mpvvlt_motion_1);
    mpvvlc_motion_1 = (Sint16 *)p;
    UTY_MemcpyDword((Uint32 *)p, (Uint32 *)mpvvlt_motion_1, sizeof(mpvvlt_motion_1) / 4);
    return p;
}

static Uint8 *mpvvlc_SetVlcMbType(Uint8 *p) {
    p -= sizeof(mpvvlt_p_mbtype);
    mpvvlc_p_mbtype = (Sint16 *)p;
    UTY_MemcpyDword((Uint32 *)p, (Uint32 *)mpvvlt_p_mbtype, sizeof(mpvvlt_p_mbtype) / 4);
    p -= sizeof(mpvvlt_b_mbtype);
    mpvvlc_b_mbtype = (Sint16 *)p;
    UTY_MemcpyDword((Uint32 *)p, (Uint32 *)mpvvlt_b_mbtype, sizeof(mpvvlt_b_mbtype) / 4);
    return p;
}
