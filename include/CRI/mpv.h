#ifndef CRI_MPV_H
#define CRI_MPV_H

/* CRI MPV (mpv_*.c, mpvabdec.c): the decoder for MPEG-1 video. */

#include "CRI/cri_xpt.h"
#include "CRI/dct.h"
#include "CRI/sj.h"
#include "layout_check.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    void *p;  /* 0x00 */
    Sint32 n; /* 0x04 */
} MPVCMC_REF;
CHECK_SIZEOF(MPVCMC_REF, 0x8);

/* An output block table: a count that is set (MPVCMC_SetCcnt) but not read in this game, and the
 * six block descriptors. */
typedef struct {
    Sint32 ccnt;      /* 0x00 */
    MPVCMC_REF oi[6]; /* 0x04 */
} MPVCMC_OUTBLK;
CHECK_SIZEOF(MPVCMC_OUTBLK, 0x34);

/* Error record (MPVERR_InitErrInf clears all five words). In a handle's record the last two words
 * are counters of the header decoder, which MPV_DecodeFrmSj reports per call: errcnt counts the
 * errors that MPV_OBJ.errflg shows, the pictures that end before their last macroblock, and the
 * handle's pic_errcnt after each picture; rcvcnt counts how often the decoder went on after an
 * error. The two have the names that this game's movie test prints next to the values they give
 * the frame (MwsfdFrmObj). */
typedef struct {
    void (*func)(void *obj, Sint32 code); /* 0x00 */
    void *obj;                            /* 0x04 */
    Sint32 code;                          /* 0x08 */
    Sint32 errcnt;                        /* 0x0C */
    Sint32 rcvcnt;                        /* 0x10 */
} MPVERR_INF;
CHECK_SIZEOF(MPVERR_INF, 0x14);

/* Picture attributes (0x80 bytes; MPV_OBJ + 0x1D0, copied out by MPV_GetPicAtr). The members that
 * go into SFD_FRMM2V (sfd.h) have the same names as there, those of the syntax elements; where
 * another member holds a syntax element, its comment gives the element's name. This library decodes
 * MPEG-1 and leaves the elements that only MPEG-2 has at the values of mpvlib_InitPicAtr. The
 * PlayStation 2 release has the MPEG-2 decoder as well, which stores them there (PS2 0x18DA28).
 *
 * disp_order is set by each picture header from the handle's counters: refcnt << 16 for I and P
 * pictures, (refcnt - 1) << 16 | bcnt for other pictures; 0 after a GOP or sequence header. */
typedef struct {
    Sint32 width;             /* 0x00 horizontal_size */
    Sint32 height;            /* 0x04 vertical_size */
    Sint32 mb_width;          /* 0x08 */
    Sint32 mb_height;         /* 0x0C */
    Sint32 frame_rate;        /* 0x10 picture_rate code */
    Sint32 temp_ref;          /* 0x14 temporal_reference */
    Sint32 pic_type;          /* 0x18 picture_coding_type */
    Sint32 tc_drop;           /* 0x1C GOP time code: drop_frame_flag */
    Sint32 tc_hour;           /* 0x20 */
    Sint32 tc_min;            /* 0x24 */
    Sint32 tc_sec;            /* 0x28 */
    Sint32 tc_pic;            /* 0x2C */
    Sint32 ngop;              /* 0x30 GOP headers seen */
    Sint32 nseq;              /* 0x34 sequence headers seen */
    Sint32 picture_structure; /* 0x38 MPV_PSTRUCT_* */
    Sint32 chroma_format;     /* 0x3C 1: 4:2:0, 2: 4:2:2, 3: 4:4:4 */
    Sint32 chromapos_h;       /* 0x40 1: between two luma samples (MPEG-1), 0: on one (MPEG-2) */
    Sint32 chromapos_v;       /* 0x44 the same for the rows; 1 in both */
    Sint32 bit_rate;          /* 0x48 in units of 400 bits per second */
    Sint32 vbv_buffer_size;   /* 0x4C in units of 2048 bytes */
    Sint16 display_horizontal_size;    /* 0x50 */
    Sint16 display_vertical_size;      /* 0x52 */
    Sint8 rptfld;                      /* 0x54 fields shown again (repeat_first_field and others) */
    Sint8 progressive_frame;           /* 0x55 */
    Sint8 top_field_first;             /* 0x56 */
    Sint8 repeat_first_field;          /* 0x57 */
    Sint8 second_field;                /* 0x58 1 for the second field picture of a frame */
    Sint8 aspect_ratio_information;    /* 0x59 */
    Sint8 constrained_parameters_flag; /* 0x5A */
    Sint8 frame_rate_extension_n;      /* 0x5B */
    Sint8 frame_rate_extension_d;      /* 0x5C */
    Uint8 profile_and_level_indication; /* 0x5D */
    Sint8 progressive_sequence;         /* 0x5E */
    Sint8 low_delay;                    /* 0x5F */
    Sint8 video_format;                 /* 0x60 */
    Sint8 colour_description;           /* 0x61 */
    Uint8 colour_primaries;             /* 0x62 */
    Uint8 transfer_characteristics;     /* 0x63 */
    Uint8 matrix_coefficients;          /* 0x64 */
    Sint32 disp_order;                  /* 0x68 place in the order of display (see above) */
    Uint8 pad6C[0x80 - 0x6C];           /* 0x6C */
} MPV_PICATR;
CHECK_SIZEOF(MPV_PICATR, 0x80);

/* a frame's planes as mpv_umc.c addresses them: the two chroma planes, then luma, and the chroma
 * and luma pitches in bytes (name inferred) */
typedef struct {
    Uint8 *pln[3]; /* 0x00 */
    Sint16 cpitch; /* 0x0C */
    Sint16 ypitch; /* 0x0E */
} MPV_RFB;
CHECK_SIZEOF(MPV_RFB, 0x10);

/* frame parameter block passed to MPV_DecodeFrmSj (0x30 bytes). The forward-predicted macroblocks
 * read rfb[0], the backward-predicted ones rfb[1]; skipped P picture macroblocks are copied from
 * rfb[0] to rfb[1]. */
typedef struct {
    MPV_RFB rfb[2];     /* 0x00 */
    Uint8 *buf;         /* 0x20 output frame (MPVUMC_InitOutRfb lays out MPV_OBJ.out in it) */
    MPV_PICATR *picatr; /* 0x24 */
    Sint32 errcnt;      /* 0x28 MPVERR_INF.errcnt counted during the call */
    Sint32 rcvcnt;      /* 0x2C MPVERR_INF.rcvcnt counted during the call */
} MPV_FRM;
CHECK_SIZEOF(MPV_FRM, 0x30);

/* run/level VLC table selector (mpv_bdec.c) */
typedef struct {
    Sint16 *tbl; /* 0x00 */
    Sint32 bits; /* 0x04 */
} MPV_RUNLEVEL;
CHECK_SIZEOF(MPV_RUNLEVEL, 0x8);

typedef struct MPV_OBJ MPV_OBJ;

/* The handle that the callers of the library get: an MPV_OBJ. MPV_DecodeFrmSj, MPV_SkipFrmSj and
 * MPV_DecodePicAtrSj show that it is untyped: they convert it in a local. */
typedef void *MPV;

/* buffers of the motion compensation work (mpvlib_InitHn; name inferred) */
typedef struct {
    Uint8 *clip;  /* 0x00 clip table zero point */
    Sint16 *buf0; /* 0x04 the handle's mcbuf (IDCT output) */
    Uint8 *work;  /* 0x08 the handle's work area (prediction) */
    Uint8 *work2; /* 0x0C work + 0x180 (second prediction) */
} MPVMC_WORK;
CHECK_SIZEOF(MPVMC_WORK, 0x10);

/* motion compensation work (MPV_OBJ + 0xCC, 0x54 bytes; mpv_mc.c / mpv_mcy.c / mpv_umc.c) */
typedef struct MPVMC {
    void (*oneref08[4])(struct MPVMC *mc); /* 0x00 8x8 block: 1p, H2, V2, 4p */
    Uint8 pad10[8];                        /* 0x10 */
    Uint32 *dst;                           /* 0x18 */
    Uint8 pad1C[4];                        /* 0x1C */
    Sint32 stride;                         /* 0x20 */
    Uint8 *src;                            /* 0x24 */
    Uint8 *src2;                           /* 0x28 second reference row / block */
    Uint8 pad2C[8];                        /* 0x2C */
    void (*oneref16[4])(struct MPVMC *mc); /* 0x34 16x16 block */
    MPVMC_WORK wk;                         /* 0x44 */
} MPVMC;
CHECK_SIZEOF(MPVMC, 0x54);

/* block decoder parameters (mpv_cdec.c -> intra/nintra block decode function; the first six are
 * the run/level decode state of mpvabdec.c) */
typedef struct {
    Sint32 run;     /* 0x00 */
    Sint32 level;   /* 0x04 */
    Sint32 sign;    /* 0x08 */
    Sint32 len;     /* 0x0C code length in bits */
    Sint32 idx0;    /* 0x10 zigzag position of the first coefficient */
    Sint32 idx;     /* 0x14 zigzag position of the last coefficient */
    Sint32 x18;     /* 0x18 */
    Float32 *dst;   /* 0x1C block coefficient buffer (64 coefficients) */
    Uint8 *iqm;     /* 0x20 quantiser matrix */
    Sint32 qscale;  /* 0x24 */
    Sint32 *dcpred; /* 0x28 intra DC predictor of the component */
    Sint8 *dctbl;   /* 0x2C intra DC size table (entries read unsigned) */
    Sint32 nintra;  /* 0x30 */
} MPV_BLKPRM;
CHECK_SIZEOF(MPV_BLKPRM, 0x34);

typedef Sint32 (*MPV_BLKDEC_FUNC)(MPV_OBJ *mpv, MPV_BLKPRM *prm);

/* motion vector parameters of one direction (mpv_hdec.c picture header, MPVDEC_ResetMv) */
typedef struct {
    Sint32 full_pel; /* 0x00 full_pel_*_vector */
    Sint32 r_size;   /* 0x04 f_code - 1 */
    Sint32 shift;    /* 0x08 27 - r_size */
    Sint32 f;        /* 0x0C 1 << r_size */
    Sint32 pred[2];  /* 0x10 predictors (h, v) */
    Sint32 vec[2];   /* 0x18 decoded vector (h, v) */
    Sint32 x20;      /* 0x20 */
} MPV_MV;
CHECK_SIZEOF(MPV_MV, 0x24);

/* user data stream joints (MPV_SetUsrSj) */
typedef struct {
    SJ sj;                              /* 0x00 */
    void (*func)(void *obj, Sint32 id); /* 0x04 */
    void *obj;                          /* 0x08 */
} MPV_USRSJ;
CHECK_SIZEOF(MPV_USRSJ, 0xC);

/* buffer for the user data of a picture (MPV_SetPicUsrBuf; name inferred) */
typedef struct {
    Uint8 *buf;    /* 0x0 */
    Sint32 bufsiz; /* 0x4 */
    Sint32 len;    /* 0x8 */
} MPV_PICUSR;
CHECK_SIZEOF(MPV_PICUSR, 0xC);

struct MPV_OBJ {
    Uint32 bbuf;         /* 0x000 bit reader state saved around the block decoders */
    Uint32 nbuf;         /* 0x004 */
    Sint32 bitpos;       /* 0x008 */
    Uint32 *bitptr;      /* 0x00C */
    Uint32 *rl_8;        /* 0x010 run/level VLC tables (mpv_lib.c) */
    Sint16 *rl_4;        /* 0x014 */
    Sint16 *rl_2;        /* 0x018 */
    Sint16 *rl_1;        /* 0x01C */
    Sint16 *rl_0a;       /* 0x020 */
    Sint16 *rl_0b;       /* 0x024 */
    Sint16 *rl_0c;       /* 0x028 */
    Sint8 *zigzag_tbl;   /* 0x02C */
    Sint16 *bitmsk_tbl;  /* 0x030 */
    Float32 *scale_tbl;  /* 0x034 */
    Uint8 *group_tbl_p;  /* 0x038 */
    void *rl_p;          /* 0x03C */
    Uint8 *clip_base;    /* 0x040 */
    MPV_BLKPRM blkprm;   /* 0x044 */
    DCT_PA dctpa;        /* 0x078 */
    MPVMC mc;            /* 0x0CC */
    MPVCMC_OUTBLK ob_rt; /* 0x120 */
    MPVCMC_OUTBLK ob;    /* 0x154 */
    Sint32 stat;         /* 0x188 */
    Sint32 x18c;         /* 0x18C */
    Sint32 cond[16];     /* 0x190 MPV_COND_* */
    MPV_PICATR picatr;   /* 0x1D0 */
    MPVERR_INF errinf;   /* 0x250 */
    MPV_FRM frm;         /* 0x264 */
    MPV_RFB out;         /* 0x294 output frame planes (MPVUMC_InitOutRfb) */
    Sint32 aspect;       /* 0x2A4 pel_aspect_ratio */
    Sint32 bitrate;      /* 0x2A8 */
    Sint32 vbv_size;     /* 0x2AC */
    Sint32 constrained;  /* 0x2B0 constrained_parameters_flag */
    Sint32 linkflg1;     /* 0x2B4 closed_gop */
    Sint32 linkflg2;     /* 0x2B8 broken_link */
    Sint32 vbv_delay;    /* 0x2BC */
    Sint32 (*dec_mbs_func)(MPV_OBJ *mpv, SJ sj); /* 0x2C0 decodes the macroblocks of a slice */
    void (*skip_func)(MPV_OBJ *mpv, Sint32 n);   /* 0x2C4 n: macroblock address increment */
    Sint32 (*intra_blocks)(MPV_OBJ *mpv);        /* 0x2C8 */
    Sint32 (*nintra_blocks)(MPV_OBJ *mpv);       /* 0x2CC */
    void (*mc_intra_func)(MPV_OBJ *mpv);         /* 0x2D0 */
    void (*mc_func[4])(MPV_OBJ *mpv); /* 0x2D4 [0] current, [1] backward, [2] forward, [3] both */
    void (*x2e4)(DCT_PA *pa);         /* 0x2E4 IDCT of an intra macroblock (DCT_FsriTrans6Blk) */
    void (*x2e8)(DCT_PA *pa);         /* 0x2E8 IDCT of the coded blocks (DCT_FsriTransCbp) */
    Sint32 qscale;                    /* 0x2EC */
    MPV_MV fwd;                       /* 0x2F0 */
    MPV_MV bwd;                       /* 0x314 */
    Sint32 mb_addr;                   /* 0x338 macroblock address */
    Sint32 mb_y;                      /* 0x33C */
    Sint32 mb_x;                      /* 0x340 */
    Sint32 mb_last;                   /* 0x344 mb_width * mb_height - 1 */
    Sint32 mbtype; /* 0x348 macroblock_type flags (1 intra, 2 pattern, 4 bwd, 8 fwd, 0x10 quant) */
    Sint32 cbp_code;             /* 0x34C coded block pattern */
    Sint32 dcpred[3];            /* 0x350 */
    Sint32 m2v_mode;             /* 0x35C 0 unknown, 1 MPEG-1, 2 MPEG-2 */
    Sint32 stc[3];               /* 0x360 "STCCODE" user data values */
    Sint16 *tbl36c[6];           /* 0x36C IDCT output blocks in mcbuf */
    Uint8 pad384[0x3A0 - 0x384]; /* 0x384 */
    Sint16 mcbuf[6][64];         /* 0x3A0 six 8x8 IDCT output blocks */
    Float32 blk[6][64];          /* 0x6A0 coefficient blocks */
    Uint8 intra_iqm[64];         /* 0xCA0 */
    Uint8 nintra_iqm[64];        /* 0xCE0 */
    Uint8 work[0x1320 - 0xD20];  /* 0xD20 (MPVCMC_InitObj) */
    Sint32 errflg; /* 0x1320 the data has an error; no function of this library sets it */
    Sint32 nerr;   /* 0x1324 how often errflg was set */
    SJCK ck;       /* 0x1328 chunk being parsed */
    Sint32 bitofs; /* 0x1330 bit offset of the slice data in its first byte */
    Sint32 dcprec; /* 0x1334 "IDCPREC" (0: 8 bit, 3: 11 bit DC) */
    MPV_BLKDEC_FUNC intra_func;  /* 0x1338 */
    MPV_BLKDEC_FUNC nintra_func; /* 0x133C */
    Sint32 x1340;                /* 0x1340 */
    Sint32 mbcb_cnt;             /* 0x1344 macroblocks until the call of MPV_COND_MBCB_FN */
    Sint8 *dctbl_y;              /* 0x1348 intra DC size tables */
    Sint8 *dctbl_c;              /* 0x134C */
    void *m2v;                   /* 0x1350 */
    Sint32 hdrtype;              /* 0x1354 header being decoded: 1 sequence, 2 GOP, 3 picture */
    MPV_USRSJ usr[4];            /* 0x1358 */
    MPV_PICUSR picusr;           /* 0x1388 */
    Sint32 x1394;                /* 0x1394 */
    Sint32 refcnt;               /* 0x1398 I and P pictures since the last GOP or sequence header */
    Sint32 bcnt;                 /* 0x139C other pictures since then or the last I or P picture */
    Sint32 pic_errcnt; /* 0x13A0 errors in the picture; no function of this library counts them */
};
/* The library exports this size as mpvlib_siz_mpvobj, and MPV_Init passes it as an immediate to
 * MPVDEC_CheckVersion; handles are 0x13C0 apart. */
CHECK_SIZEOF(MPV_OBJ, 0x13A4);

/* shared table area behind the handle array (MPV_Init; mpvlib_siz_mpvixa, 0x1C60 bytes) */
typedef struct {
    Uint8 pad0[0x1100];         /* 0x0000 */
    Sint16 bitmsk[16];          /* 0x1100 */
    Sint8 zigzag[64];           /* 0x1120 */
    Float32 scale[64];          /* 0x1160 dequantisation scale per coefficient */
    Uint8 group_tbl[32];        /* 0x1260 */
    MPV_RUNLEVEL rl[6];         /* 0x1280 */
    Uint8 vlc[0x1860 - 0x12B0]; /* 0x12B0 VLC table area (MPVVLC_Init) */
    Uint8 clip[0x400];          /* 0x1860 copy of the clip table (MPV_Init) */
} MPV_IXA;
CHECK_SIZEOF(MPV_IXA, 0x1C60);

/* MPV_CheckDelim start code classes */
#define MPV_DLM_SLICE 0x01  /* any slice */
#define MPV_DLM_SLICE1 0x02 /* the first slice (0x101) */
#define MPV_DLM_PIC 0x04
#define MPV_DLM_GOP 0x08
#define MPV_DLM_EXT 0x10
#define MPV_DLM_UD 0x20
#define MPV_DLM_SEQ 0x40
#define MPV_DLM_END 0x80
/* classes that bound a picture: picture, GOP, sequence header and sequence end */
#define MPV_DLM_PIC_BOUND (MPV_DLM_PIC | MPV_DLM_GOP | MPV_DLM_SEQ | MPV_DLM_END)

/* The numbers of a decoder handle's conditions (MPV_SetCond). The names are inferred. 3 to 5 follow
 * the functions of CRI's player that set them: mwPlySetFastHalfpel, mwPlySetIpicOnly and
 * mwPlySetAdjustY16. Only the PlayStation 2 release has these functions, and an unstripped PS2
 * binary of Sonic Heroes has their names. The other names follow what the code does with the
 * condition. A number that is missing here has no use in this game. */
#define MPV_COND_ERR_RECOVER 1 /* after an error, go on at the next start code */
/* 1: diagonal half-pel vectors take the function for vertical ones (mpvumc_InitOneRef) */
#define MPV_COND_FAST_HALFPEL 3
/* selects the function for intra macroblocks; both functions are the same here */
#define MPV_COND_IPIC_ONLY 4
#define MPV_COND_ADJUST_Y16 5 /* has no effect here, see MPVCMC_SetCcnt */
#define MPV_COND_BUFFMT 6     /* kind of picture buffer, the same numbers as SFD_BUFFMT_* (sfd.h) */
/* function to call after every so many macroblocks, and its argument */
#define MPV_COND_MBCB_INTERVAL 7
#define MPV_COND_MBCB_FN 8
#define MPV_COND_MBCB_OBJ 9

#define MPV_BUFFMT_PLN_YCC420 3 /* MPV_COND_BUFFMT */

/* picture_coding_type */
#define MPV_PTYPE_I 1
#define MPV_PTYPE_P 2
#define MPV_PTYPE_B 3
#define MPV_PTYPE_D 4

/* MPV_PICATR.picture_structure, coded as in MPEG-2 */
#define MPV_PSTRUCT_TOP 1
#define MPV_PSTRUCT_BOTTOM 2
#define MPV_PSTRUCT_FRAME 3

/* macroblock_type flags as the VLC tables (mpv_vlc.c) store them */
#define MPV_MBT_INTRA 0x01
#define MPV_MBT_PATTERN 0x02
#define MPV_MBT_BACKWARD 0x04
#define MPV_MBT_FORWARD 0x08
#define MPV_MBT_QUANT 0x10
#define MPV_MBT_FIXED 0x20 /* macroblock_type already given by the address increment table */
/* macroblock_address_increment codes that are not an increment */
#define MPV_MBAI_STUFFING 34
#define MPV_MBAI_ESCAPE 35
#define MPV_MBAI_ERROR 36
/* the run of the escape code in the run/level table */
#define MPV_RUN_ESCAPE 0x40

/* clears a block of 8x8 coefficients, two at a time, and moves p behind it */
#define MPV_CLR_BLK(p)                                                                             \
    do {                                                                                           \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
        *(p)++ = 0.0;                                                                              \
    } while (0)

#define MPV_ERR_INVALID_HN 0xFF030200

/* mpv_deli.c */
Sint32 MPV_CheckDelim(void *ptr);
Sint8 *MPV_BsearchDelim(Sint8 *p, Sint32 n, Sint32 mask);
Sint8 *MPV_SearchDelim(Sint8 *p, Sint32 n, Sint32 mask);

/* mpv_vlc.c: VLC decode tables used by the slice decoder (mpv_dec.c) */
extern Sint16 *mpvvlc_mbai_i_0;
extern Sint16 *mpvvlc_mbai_i_1;
extern Sint16 *mpvvlc_mbai_p_0;
extern Sint16 *mpvvlc_mbai_p_1;
extern Sint16 *mpvvlc_mbai_b_0;
extern Sint16 *mpvvlc_mbai_b_1;
extern Sint16 *mpvvlc_p_mbtype;
extern Sint16 *mpvvlc_b_mbtype;
extern Sint16 *mpvvlc_cbp;
extern Sint16 *mpvvlc_motion_0;
extern Sint16 *mpvvlc_motion_1;
/* mpv_vlc.c: run/level decode tables used by the block decoder (mpv_bdec.c) */
extern Uint32 *mpvvlc_run_level_8;
extern Sint16 *mpvvlc_run_level_0a;
extern Sint16 *mpvvlc_run_level_0b;
extern Sint16 *mpvvlc_run_level_0c;
extern Sint16 *mpvvlc_run_level_1;
extern Sint16 *mpvvlc_run_level_2;
extern Sint16 *mpvvlc_run_level_4;
/* mpv_vlc.c: intra DC size tables (8 bit and 11 bit DC precision) */
extern Sint8 *mpvvlc_y_dcsiz;
extern Sint8 *mpvvlc_c_dcsiz;
extern Sint8 *mpvvlc2_y_dcsiz;
extern Sint8 *mpvvlc2_c_dcsiz;

/* mpv_emp.c */
Sint32 MPV_IsEmptyBpic(Sint8 *buf, Sint32 nbyte, Sint32 nmb);
Sint32 MPV_IsEmptyPpic(Sint8 *buf, Sint32 nbyte, Sint32 nmb);

/* mpv_frm.c */
void MPVFRM_Init(void);
Sint32 MPV_DecodeFrmSj(MPV hn, SJ sj, MPV_FRM *frm);
Sint32 MPV_SkipFrmSj(MPV hn, SJ sj);

/* mpv_hdec.c */
void MPVHDEC_Init(void);
void MPV_SetUsrSj(MPV hn, Sint32 id, SJ sj, void (*func)(void *obj, Sint32 id), void *obj);
void MPV_SetPicUsrBuf(MPV hn, Uint8 *buf, Sint32 bufsiz);
void MPV_GetPicUsr(MPV hn, Uint8 **buf, Sint32 *len);
Sint32 MPV_DecodePicAtrSj(MPV hn, SJ sj);
Sint32 MPV_DecodePicAtr(MPV hn, SJCK *ck, Sint32 *used);
Sint32 MPV_GoNextDelimSj(SJ sj);
Sint32 MPVHDEC_DecPicture(MPV_OBJ *mpv, SJ sj);
Sint32 MPV_MoveChunk(SJ sj, Sint32 id, Sint32 nbyte);

/* mpv_umc.c */
void MPVUMC_Init(void);
void MPVUMC_Finish(void);
void MPVUMC_InitOutRfb(MPV_OBJ *mpv);
void MPVUMC_EndOfFrame(MPV_OBJ *mpv);
void MPVUMC_SetGqr(void);
void MPVUMC_Intra(MPV_OBJ *mpv);
void MPVUMC_Forward(MPV_OBJ *mpv);
void MPVUMC_Backward(MPV_OBJ *mpv);
void MPVUMC_BiDirect(MPV_OBJ *mpv);
void MPVUMC_PpicSkipped(MPV_OBJ *mpv, Sint32 n);
void MPVUMC_BpicSkipped(MPV_OBJ *mpv, Sint32 n);

/* mpv_dec.c */
Sint32 MPVDEC_CheckVersion(const Char8 *ver, Sint32 objsiz, Sint32 picatrsiz);
Sint32 MPVDEC_DecIpicMb(MPV_OBJ *mpv, SJ sj);
Sint32 MPVDEC_DecPpicMb(MPV_OBJ *mpv, SJ sj);
void MPVDEC_ResetMv(MPV_MV *mv);
void MPVDEC_ResetDc(MPV_OBJ *mpv);
Sint32 MPVDEC_DecBpicMb(MPV_OBJ *mpv, SJ sj);
Sint32 MPVDEC_DecDpicMb(MPV_OBJ *mpv, SJ sj);

/* mpv_cdec.c */
void MPVCDEC_InitFrm(MPV_OBJ *mpv);
Sint32 MPVCDEC_IntraBlocks(MPV_OBJ *mpv);
Sint32 MPVCDEC_NintraBlocks(MPV_OBJ *mpv);

/* mpv_vlc.c */
Sint32 MPVVLC_IsVlcSizErr(void);
void MPVVLC_Init(Uint8 *vlc, MPV_IXA *ixa);

/* mpv_m2v.c: MPEG-2 decoder stub */
void MPVM2V_Init(void);
void MPVM2V_Finish(void);
void *MPVM2V_Create(MPV_OBJ *mpv);
void MPVM2V_Destroy(MPV_OBJ *mpv);
void MPVM2V_SetCond(MPV_OBJ *mpv, Sint32 id, Sint32 val);
Sint32 MPVM2V_DecodePicAtr(MPV_OBJ *mpv, SJ sj);
Sint32 MPVM2V_DecodeFrm(MPV_OBJ *mpv, SJ sj, MPV_FRM *frm);

/* mpv_lib.c */
const Char8 *MPV_GetVersionStr(void);
Sint32 MPV_Init(Sint32 nhn, void *work);
Uint32 MPVLIB_ConvIix(Uint32 adr);
Uint32 MPVLIB_ConvOix(Uint32 adr);
void MPV_Finish(void);
MPV MPV_Create(void);
void MPV_GetDctCnt(MPV hn, Sint32 *cnt0, Sint32 *cnt1);
Sint32 MPV_Destroy(MPV hn);
void MPV_MbCbFn(void);
Sint32 MPV_SetCond(MPV hn, Sint32 id, Sint32 val);
Sint32 MPV_GetCond(MPV hn, Sint32 id, Sint32 *val);
Sint32 MPVLIB_CheckHn(MPV_OBJ *mpv);

/* mpv_get.c */
Sint32 MPV_GetPicAtr(MPV hn, MPV_PICATR *picatr);
Sint32 MPV_GetBitRate(MPV hn, Sint32 *bitrate);
Sint32 MPV_GetVbvBufSiz(MPV hn, Sint32 *bufsiz, Sint32 *delay, Sint32 *delay_byte);
Sint32 MPV_GetLinkFlg(MPV hn, Sint32 *flg1, Sint32 *flg2);

/* mpv_err.c */
void MPVERR_Init(void);
void MPVERR_InitErrInf(MPVERR_INF *inf);
Sint32 MPV_SetErrFunc(MPV hn, void (*func)(void *obj, Sint32 code), void *obj);
Sint32 MPVERR_SetCode(MPV_OBJ *mpv, Sint32 code);

/* mpv_bdec.c */
void MPVBDEC_Init(MPV_IXA *ixa);

/* mpvabdec.c: block coefficient decoders */
Sint32 MPVABDEC_IntraBlockDc11(MPV_OBJ *mpv, MPV_BLKPRM *prm);
Sint32 MPVABDEC_IntraBlock(MPV_OBJ *mpv, MPV_BLKPRM *prm);
Sint32 MPVABDEC_NintraBlock(MPV_OBJ *mpv, MPV_BLKPRM *prm);

/* mpv_bdec.c: default intra quantiser matrix and zigzag scan */
extern Uint8 mpvbdec_dfl_iqm[64];
extern Sint8 mpvbdec_zigzag[64];

/* mpv_cmc.c */
void MPVCMC_Init(void);
void MPVCMC_InitObj(MPV_OBJ *mpv);
void MPVCMC_InitMcOiRt(MPV_OBJ *mpv);
void MPVCMC_SetCcnt(MPV_OBJ *mpv);

/* mpv_mc.c, mpv_mcy.c: motion compensation kernels */
void MPVMC08_Init(MPVMC *mc);
void MPVMC16_Init(MPVMC *mc);
void MPVMC08_OneRef1p_TuneC(MPVMC *mc);
void MPVMC08_OneRefH2_TuneC(MPVMC *mc);
void MPVMC08_OneRefV2_TuneC(MPVMC *mc);
void MPVMC08_OneRef4p_TuneC(MPVMC *mc);
void MPVMC16_OneRef1p_TuneC(MPVMC *mc);
void MPVMC16_OneRefH2_TuneC(MPVMC *mc);
void MPVMC16_OneRefV2_TuneC(MPVMC *mc);
void MPVMC16_OneRef4p_TuneC(MPVMC *mc);

#ifdef __cplusplus
}
#endif

#endif
