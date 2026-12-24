#ifndef CRI_SFD_H
#define CRI_SFD_H

/* CRI Sofdec, the decoder for movies (sfd_*.c): the handle and the interfaces of its parts. */

#include "CRI/adx_rna.h"
#include "CRI/adx_t.h"
#include "CRI/cri_xpt.h"
#include "CRI/mpv.h"
#include "CRI/sfd_tst.h"
#include "CRI/sj.h"
#include "CRI/uty.h"
#include "layout_check.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct SFD_OBJ *SFD;

typedef Bool (*SFTIM_ISSKIPFN)(SFD sfd, Sint32 pic_type, Sint32 ftime, Sint32 tunit);

/* handles that can exist at once (SFLIB_WORK.hn) */
#define SFD_HN_MAX 8

/* handle states (SFD_OBJ.stat, SFD_GetHnStat) and state requests (SFD_OBJ.req) */
#define SFD_STAT_NONE 0
#define SFD_STAT_STOP 1
#define SFD_STAT_PREP 2
#define SFD_STAT_STBY 3
#define SFD_STAT_PLAYING 4
#define SFD_STAT_PLAYEND 6

#define SFD_REQ_NONE 0
#define SFD_REQ_STOP 1
#define SFD_REQ_PREP 2
#define SFD_REQ_STBY 3
#define SFD_REQ_START 4
/* left by the end of playback (sfply_Fin); the STOP, PREP and STBY steps handle it like a
 * start request */
#define SFD_REQ_END 6

/* A channel of the user output: the joint that gets the packets, and the functions to call after
 * each of them. SFD_SetUsrSj sets the first one, the PlayStation 2 release's SFD_SetSystemUsrSj the
 * second one and its object. */
typedef struct {
    SJ sj;                                 /* 0x00 */
    void (*usrfn)(SFD sfd, Sint32 chno);   /* 0x04 */
    void (*sysfn)(void *obj, Sint32 chno); /* 0x08 */
    void *sysobj;                          /* 0x0C */
} SFUO_CH;
CHECK_SIZEOF(SFUO_CH, 0x10);

typedef struct {
    Sint32 nch;    /* 0x00 */
    SFUO_CH ch[3]; /* 0x04 */
} SFUO;
CHECK_SIZEOF(SFUO, 0x34);

/* audio output (auto-play) driver work (sfd_aoap.c), at SFD_OBJ + 0x34FC: user callbacks */
typedef struct {
    ADXRNA rna;                                        /* 0x00 sound output (sfd_adxt.c) */
    void (*SetOutPan)(SFD sfd, Sint32 ch, Sint32 pan); /* 0x04 */
    Sint32 (*GetOutPan)(SFD sfd, Sint32 ch);           /* 0x08 */
    void (*SetOutVol)(SFD sfd, Sint32 vol);            /* 0x0C */
    Sint32 (*GetOutVol)(SFD sfd);                      /* 0x10 */
    void (*SetSpeed)(SFD sfd, Sint32 speed);           /* 0x14 */
    Sint32 x18;                                        /* 0x18 */
} SFAOAP;
CHECK_SIZEOF(SFAOAP, 0x1C);

/* clock source (sfd_tim.c) */
typedef Sint32 (*SFTIM_FN)(SFD sfd, Sint32 *ncount, Sint32 *tscale);

/* timecode as the user passes it to SFD_Tc2Time (0x20 bytes) */
typedef struct {
    Sint32 type;   /* 0x00 frame rate (index into SFTIM_prate) */
    Sint32 drop;   /* 0x04 drop frame */
    Sint32 hour;   /* 0x08 */
    Sint32 min;    /* 0x0C */
    Sint32 sec;    /* 0x10 */
    Sint32 frm;    /* 0x14 */
    Sint32 frm2;   /* 0x18 added to frm */
    Sint16 rptfld; /* 0x1C MPV_PICATR.rptfld */
    Sint16 field;  /* 0x1E half frame */
} SFTIM_TC;
CHECK_SIZEOF(SFTIM_TC, 0x20);

/* time with its timecode (0x2C bytes) */
typedef struct {
    Sint32 valid; /* 0x00 */
    SFTIM_TC tc;  /* 0x04 */
    Sint32 val;   /* 0x24 */
    Sint32 unit;  /* 0x28 */
} SFTIM_TTU;
CHECK_SIZEOF(SFTIM_TTU, 0x2C);

/* PTS manager entry kept across a player reset (SFTIM_WORK.ptsm, sfd_ply.c) */
typedef struct {
    void *x00;  /* 0x00 */
    Sint32 x04; /* 0x04 */
    Sint32 x08; /* 0x08 */
} SFPLY_PTSM;
CHECK_SIZEOF(SFPLY_PTSM, 0xC);

/* repeated fields of a picture (SFTIM_WORK.rfld) */
typedef struct {
    Sint16 rpt; /* 0x00 repeat_first_field count of the picture */
    Sint16 acc; /* 0x02 accumulated repeated fields */
} SFTIM_RFLD;
CHECK_SIZEOF(SFTIM_RFLD, 0x4);

/* entries in each concatenated-play ring queue of SFTIM_WORK (indexed modulo this, sfd_con.c) */
#define SFCON_QUE_NUM 32

/* Values of SFD_COND_SYNCMODE, the clock of a handle (SFTIM_SetTimeFn). CRI's header for the player
 * has the same numbers as MWSFD_SYNCMODE_*, except UFRM, whose name is inferred from
 * sftim_GetTimeUfrm. */
#define SFD_SYNCMODE_NONE 0
#define SFD_SYNCMODE_VSYNC 1
#define SFD_SYNCMODE_AUDIO 2
#define SFD_SYNCMODE_UFRM 3
#define SFD_SYNCMODE_USRTIME 4
#define SFD_SYNCMODE_EXTCLOCK 5

/* timing work at SFD_OBJ + 0xD30 (SFD_TIM(sfd)): clock sources and times (sfd_tim.c), the
 * concatenated-play queues (sfd_con.c), the time stabiliser work and the PTS manager entry.
 * pts_base is the first picture PTS less its temporal-reference offset, clamped at 0 (video
 * driver); it is saved in and restored from the seek work (sfd_mps.c). */
typedef struct {
    SFTIM_FN timefn[6];      /* 0x000 clock functions by SFD_SYNCMODE_* */
    SFTIM_ISSKIPFN isskipfn; /* 0x018 SFD_SetUsrIsSkipFn */
    SFTIM_TC tc;             /* 0x01C */
    SFTIM_TTU ttu0;          /* 0x03C (INT_MAX) */
    SFTIM_TTU ttu1;          /* 0x068 (-1) */
    SFTIM_TTU tot;           /* 0x094 (-1) total time of the concatenated files (sfd_see.c) */
    SFTIM_TTU ttu3;          /* 0x0C0 (0) */
    SFTIM_TTU vstart;        /* 0x0EC (-1) video start time */
    SFTIM_TTU vofst;         /* 0x118 (INT_MAX) video start offset (SFTIM_GetVideoStartSample) */
    Sint32 astart_smpl;      /* 0x144 SFTIM_SetStartTime */
    Sint32 astart_sfreq;     /* 0x148 */
    Sint32 x14c;             /* 0x14C */
    Sint64 pts_base;         /* 0x150 (-1) video PTS base (inferred, see above) */
    Sint64 as_pts;           /* 0x158 (-1) audio start: audio PTS min - seek work min (sfd_mps.c) */
    Sint32 x160;             /* 0x160 */
    Sint32 ctime;            /* 0x164 accumulated concat time */
    Sint32 ctime_idx;        /* 0x168 */
    Sint32 ctime_que[SFCON_QUE_NUM]; /* 0x16C */
    Sint32 tot_sfreq;                /* 0x1EC (1) sampling frequency (ADXT_GetSfreq) */
    Sint32 concat_smpl;              /* 0x1F0 samples of the finished files (sfmpv_Concat) */
    Sint32 que_wr;                   /* 0x1F4 */
    Sint32 que_rd;                   /* 0x1F8 */
    Sint32 tot_que[SFCON_QUE_NUM];   /* 0x1FC */
    Sint32 vterm;                    /* 0x27C (-5) video end time */
    Sint32 vterm_unit;               /* 0x280 (1) */
    Sint32 dec_ftime;                /* 0x284 (-5) latest display time of a decoded frame */
    Sint32 dec_ftunit;               /* 0x288 (1) its unit */
    Sint32 cur;                      /* 0x28C (-1) current time (SFTIM_GetTime) */
    Sint32 cur_unit;                 /* 0x290 (1) */
    Sint32 itime;                    /* 0x294 (-5) */
    Sint32 itime_min;                /* 0x298 (INT_MAX) */
    Sint32 itime_max;                /* 0x29C (0) */
    Sint32 itime_low;                /* 0x2A0 (INT_MAX) shortest interval; nothing reads it */
    Sint32 x2a4;                     /* 0x2A4 */
    Sint32 vsync;                    /* 0x2A8 vsync clock count */
    Sint32 speed;                    /* 0x2AC (1000) */
    Sint32 x2b0;                     /* 0x2B0 */
    Sint32 x2b4;                     /* 0x2B4 */
    Sint32 x2b8;                     /* 0x2B8 (1) */
    Sint32 gr_cnt;                   /* 0x2BC (100) frames that came clearly due since then */
    Float32 gr_cntft;                /* 0x2C0 (-1.0) time of the frame counted last */
    Sint32 gr_exec;                  /* 0x2C4 last decision within the tolerance */
    Float32 gr_ft;                   /* 0x2C8 (-1.0) time of the frame that it was about */
    /* vcnt, ext_last, ext_cnt and ext_unit are volatile: SFD_VbIn runs as an SVM vsync server (the
     * MW player registers MWSFSVR_VsyncThrdProc with MWSFSVM_EntryIdVfunc), i.e. on the ADXM vsync
     * thread. There sftim_HnVbIn counts vcnt, and clock source 5 (sftim_GetTimeExtClock) updates
     * the other three, while the server step reads them. sftim_IsTakeOffExecTime and
     * sftim_GetVtimeTmr read them twice or in the order in which they are written, here and in the
     * PS2 release. */
    volatile Sint32 vcnt;     /* 0x2CC (-1) vsync count while requested */
    Sint32 chg_base;          /* 0x2D0 clock at the last time change */
    SFTIM_FN extfn;           /* 0x2D4 external clock (SFD_SetExtClockFn) */
    volatile Sint32 ext_last; /* 0x2D8 (-5) last external clock count */
    volatile Sint32 ext_cnt;  /* 0x2DC */
    volatile Sint32 ext_unit; /* 0x2E0 (1) */
    Sint32 ext_wrap;          /* 0x2E4 (-1) */
    void *ext_obj;            /* 0x2E8 */
    Sint32 x2ec;              /* 0x2EC */
    SFTST_WORK tst;           /* 0x2F0 time stabiliser work */
    SFTIM_RFLD rfld[64];      /* 0x4B0 per temporal reference (sfd_mpv.c) */
    SFPLY_PTSM ptsm;          /* 0x5B0 */
} SFTIM_WORK;
CHECK_SIZEOF(SFTIM_WORK, 0x5C0);

typedef SFTIM_WORK *SFTIM;

/* library-wide timing work (SFLIB_WORK.tim) */
typedef struct {
    Sint32 vcnt;  /* 0x00 vsync count (SFTIM_VbIn) */
    Sint32 x04;   /* 0x04 */
    Sint32 vrate; /* 0x08 refresh rate x1000 (59940 = 59.94 Hz) */
} SFTIM_LIB;
CHECK_SIZEOF(SFTIM_LIB, 0xC);

extern const Sint32 SFTIM_prate[9];

/* PTS queue entry (16 bytes, 8-byte aligned) */
typedef struct {
    Sint64 pts; /* 0x00 */
    Uint32 pos; /* 0x08 */
    Uint32 len; /* 0x0C */
} SFPTS_ENT;
CHECK_SIZEOF(SFPTS_ENT, 0x10);

typedef struct {
    SFPTS_ENT *ent; /* 0x00 */
    Sint32 num;     /* 0x04 */
    Sint32 cnt;     /* 0x08 */
    Sint32 wr;      /* 0x0C */
    Sint32 rd;      /* 0x10 */
} SFPTS_QUE;
CHECK_SIZEOF(SFPTS_QUE, 0x14);

/* picture user data slot of a decoded frame */
typedef struct {
    void *buf;  /* 0x00 */
    Sint32 len; /* 0x04 */
} SFMPV_PICUSR;
CHECK_SIZEOF(SFMPV_PICUSR, 0x8);

/* SFD_FRMCODEC.videocodec, numbered like CRI's MWSFD_VIDEOCODEC_* of the player */
#define SFD_VIDEOCODEC_M1V 1 /* MPEG-1 */
#define SFD_VIDEOCODEC_M2V 2 /* MPEG-2 */

/* What the MPEG stream tells about a frame. The members have the names, the order and the types
 * that CRI's header of the player gives them in the application's frame record; the names are those
 * of the syntax elements. All but pts come from MPV_PICATR. */
typedef struct {
    Sint64 pts;                         /* 0x00 SFMPV_FRM.pts */
    Sint32 picture_structure;           /* 0x08 MPV_PSTRUCT_* */
    Sint32 chroma_format;               /* 0x0C 1: 4:2:0, 2: 4:2:2, 3: 4:4:4 */
    Sint32 bit_rate;                    /* 0x10 in units of 400 bits per second */
    Sint32 vbv_buffer_size;             /* 0x14 in units of 2048 bytes */
    Sint16 display_horizontal_size;     /* 0x18 */
    Sint16 display_vertical_size;       /* 0x1A */
    Sint8 progressive_frame;            /* 0x1C */
    Sint8 top_field_first;              /* 0x1D */
    Sint8 repeat_first_field;           /* 0x1E */
    Sint8 aspect_ratio_information;     /* 0x1F */
    Sint8 constrained_parameters_flag;  /* 0x20 */
    Sint8 frame_rate_extension_n;       /* 0x21 */
    Sint8 frame_rate_extension_d;       /* 0x22 */
    Uint8 profile_and_level_indication; /* 0x23 */
    Sint8 progressive_sequence;         /* 0x24 */
    Sint8 low_delay;                    /* 0x25 */
    Sint8 video_format;                 /* 0x26 */
    Sint8 colour_description;           /* 0x27 */
    Uint8 colour_primaries;             /* 0x28 */
    Uint8 transfer_characteristics;     /* 0x29 */
    Uint8 matrix_coefficients;          /* 0x2A */
} SFD_FRMM2V;
CHECK_SIZEOF(SFD_FRMM2V, 0x30);

/* The codec of a frame and what its stream tells. The names of this record and of SFD_FRMM2V are
 * inferred, the members' names are CRI's. */
typedef struct {
    Sint32 videocodec; /* 0x00 SFD_VIDEOCODEC_* */
    SFD_FRMM2V frmm2v; /* 0x08 */
} SFD_FRMCODEC;
CHECK_SIZEOF(SFD_FRMCODEC, 0x38);

/* per-frame picture information handed to the user (0x80 bytes), filled in from the decoded frame
 * (SFMPV_FRM) and its picture attributes (MPV_PICATR) by sfmpv_SetFrmInf; the notes name the
 * source field */
typedef struct {
    Sint32 width;          /* 0x00 picatr.width */
    Sint32 height;         /* 0x04 picatr.height */
    Sint32 mb_width;       /* 0x08 picatr.mb_width */
    Sint32 mb_height;      /* 0x0C picatr.mb_height */
    Sint32 pic_type;       /* 0x10 picatr.pic_type */
    Sint32 ftime;          /* 0x14 SFMPV_FRM.ftime */
    Sint32 tunit;          /* 0x18 SFMPV_FRM.tunit */
    Sint32 buffmt;         /* 0x1C SFD_CREPRM.buffmt */
    void *buf;             /* 0x20 SFMPV_FRM.buf */
    Sint32 errcnt;         /* 0x24 SFMPV_FRM.errcnt */
    Sint32 rcvcnt;         /* 0x28 SFMPV_FRM.rcvcnt */
    Sint32 concat_cnt;     /* 0x2C SFMPV_FRM.concat_cnt */
    Sint32 time_per_file;  /* 0x30 SFMPV_FRM.time_per_file */
    Sint32 time;           /* 0x34 SFMPV_FRM.time */
    SFMPV_PICUSR *picusr;  /* 0x38 SFMPV_FRM.picusr */
    Sint32 chromapos_h;    /* 0x3C picatr.chromapos_h */
    Sint32 chromapos_v;    /* 0x40 picatr.chromapos_v */
    SFD_FRMCODEC frmcodec; /* 0x48 */
} SFD_VFRM_INF;
CHECK_SIZEOF(SFD_VFRM_INF, 0x80);

/* video frame slot (0x88 bytes), SFD_OBJ + 0x16B0 + n * 0x88; slot n pairs with SFMPV frame n */
typedef struct {
    Sint32 used;      /* 0x00 set by sfmpv_SetFrmInf (SFMPV_GetRead), cleared by SFMPV_AddRead */
    SFD_VFRM_INF inf; /* 0x08 */
} SFD_VFRM;
CHECK_SIZEOF(SFD_VFRM, 0x88);

/* ring-buffer supply of an SFBUF (sfd_buf.c): kind 0 = a memory range (ofst/size), else a stream
 * joint */
typedef struct {
    Sint32 kind;  /* 0x00 */
    SJ sj;        /* 0x04 */
    Uint32 ofst;  /* 0x08 ring buffer start */
    Sint32 size;  /* 0x0C ring buffer size */
    Sint32 xsize; /* 0x10 extra (wrap) size */
    Sint32 x14;   /* 0x14 */
} SFBUF_SUP;
CHECK_SIZEOF(SFBUF_SUP, 0x18);

/* the start code last found in a ring buffer, so that the search can go on from there. The library
 * passes the pair by address (sfbuf_InitConti); the names of the record's members are inferred. */
typedef struct {
    Sint8 *dlm_pos; /* 0x00 delimiter position */
    Sint8 *dlm_end; /* 0x04 end of the data searched for it */
} SFBUF_CONTI;
CHECK_SIZEOF(SFBUF_CONTI, 0x8);

/* ring buffer state (SFBUF_WORK.u.ring) */
typedef struct {
    SFBUF_SUP sup;     /* 0x00 */
    SFBUF_CONTI conti; /* 0x18 */
    Sint32 wtot;       /* 0x20 total written (-1: unknown) */
    Sint32 rtot;       /* 0x24 total read */
    SFPTS_QUE ptsque;  /* 0x28 */
} SFBUF_RING;
CHECK_SIZEOF(SFBUF_RING, 0x3C);

/* SFBUF_WORK.mode */
#define SFBUF_MODE_VFRM 1
#define SFBUF_MODE_AOUT 2
#define SFBUF_MODE_UO 3
#define SFBUF_MODE_NONE 4
#define SFBUF_MODE_RING 5

/* SFBUF work (0x74 bytes): buffer n links transfer driver in_tr -> out_tr; SFD_OBJ + 0x1310 + n *
 * 0x74 */
typedef struct {
    Sint32 mode;    /* 0x00 SFBUF_MODE_* */
    Sint32 used;    /* 0x04 supplied */
    Sint32 prepflg; /* 0x08 */
    Sint32 termflg; /* 0x0C */
    union {
        SFBUF_RING ring; /* 0x10 */
        struct {
            Uint32 adr;     /* 0x10 */
            Sint32 size;    /* 0x14 */
            Sint32 x18;     /* 0x18 */
            Sint32 x1c;     /* 0x1C */
            SFD_VFRM *vfrm; /* 0x20 */
        } vfrm;
        struct {
            Uint32 adr;     /* 0x10 */
            Sint32 size;    /* 0x14 */
            Sint32 rsv[7];  /* 0x18 */
            Sint32 rsv2[3]; /* 0x34 (cleared by SFBUF_InitHn together with rsv) */
        } aout;
        SFUO_CH uoch[3]; /* 0x10 user-output channels */
    } u;
    Sint32 in_tr;  /* 0x4C transfer driver writing this buffer (9: none) */
    Sint32 out_tr; /* 0x50 transfer driver reading this buffer */
    Sint32 rsv[8]; /* 0x54 */
} SFBUF_WORK;
CHECK_SIZEOF(SFBUF_WORK, 0x74);

/* The buffers between the drivers (names inferred): the whole stream, its video and its sound, the
 * decoded pictures and sound, both again when a filter has changed them, and the user's data. */
#define SFBUF_SYSTEM 0
#define SFBUF_VIDEO 1
#define SFBUF_AUDIO 2
#define SFBUF_VFRM 3
#define SFBUF_AOUT 4
#define SFBUF_VFLT 5
#define SFBUF_AFLT 6
#define SFBUF_UO 7
#define SFD_BUF_NUM 8

/* SFD_CREPRM.buffmt and SFD_VFRM_INF.buffmt: how the decoder writes a frame. The names are
 * inferred: the values are those of the player's MWSFD_BUFFMT_* (mwsfcre_ConvBufFmtFromMwsfd). */
#define SFD_BUFFMT_MB_YCC420 1   /* YCC 4:2:0, one macroblock after the other */
#define SFD_BUFFMT_MB_ARGB8888 2 /* RGB, one macroblock after the other */
#define SFD_BUFFMT_PLN_YCC420 3  /* YCC 4:2:0 in three planes */

/* Function indices of a transfer driver interface (SFD_TR_IF.functions), in table order. */
typedef Sint32 (*SFD_TR_FUNC)();
enum {
    SFD_TR_INIT,
    SFD_TR_FINISH,
    SFD_TR_EXEC_SERVER,
    SFD_TR_CREATE,
    SFD_TR_DESTROY,
    SFD_TR_STANDBY,
    SFD_TR_START,
    SFD_TR_STOP,
    SFD_TR_PAUSE,
    SFD_TR_GET_WRITE,
    SFD_TR_ADD_WRITE,
    SFD_TR_GET_READ,
    SFD_TR_ADD_READ,
    SFD_TR_SEEK,
};
typedef struct {
    SFD_TR_FUNC functions[14]; /* 0x00 */
} SFD_TR_IF;
CHECK_SIZEOF(SFD_TR_IF, 0x38);

/* the driver interfaces the MW player registers, in the driver table's order */
extern const SFD_TR_IF SFD_tr_in_mem;
extern const SFD_TR_IF SFD_tr_sd_mps;
extern const SFD_TR_IF SFD_tr_vd_mpv;
extern const SFD_TR_IF SFD_tr_vo_manu;
extern const SFD_TR_IF SFD_tr_ad_adxt;
extern const SFD_TR_IF SFD_tr_ao_auto_p;
extern const SFD_TR_IF SFD_tr_uo;

/* per-transfer-driver slot (0x44 bytes), SFD_OBJ + 0x1F30 + n * 0x44 */
typedef struct {
    Sint32 prepflg;           /* 0x00 */
    Sint32 termflg;           /* 0x04 */
    void *hn;                 /* 0x08 driver handle (tr[SFUO_TR]: SFUO *) */
    const SFD_TR_IF *trif;    /* 0x0C driver function table */
    Sint32 bufin;             /* 0x10 the buffer it reads */
    Sint32 bufout[3];         /* 0x14 those it writes; SFMPS_TR: video, sound, user data */
    Sint32 endpos;            /* 0x20 (-1) bytes of the input up to and with its end code */
    Uint8 pad24[0x44 - 0x24]; /* 0x24 */
} SFD_TR;
CHECK_SIZEOF(SFD_TR, 0x44);

/* The drivers of a handle in the order of their table, named after their files where this game has
 * them; the two filters, for pictures and for sound, it does not have (names inferred). */
#define SFMEM_TR 0  /* input */
#define SFMPS_TR 1  /* MPEG system stream */
#define SFMPV_TR 2  /* video decoder */
#define SFADXT_TR 3 /* ADX decoder */
#define SFVFLT_TR 4
#define SFAFLT_TR 5
#define SFVOM_TR 6  /* video output */
#define SFAOAP_TR 7 /* sound output */
#define SFUO_TR 8   /* user output */
#define SFD_TR_NUM 9
#define SFD_COND_NUM 100

/* The numbers of a handle's conditions (SFD_SetCond, SFSET_GetCond). All names are inferred. Some
 * follow the functions of CRI's player that set the condition: mwPlySetBpicSkip,
 * mwPlySetEmptyBpicSkip, mwPlySetAudioSw, mwPlySetSyncMode, mwPlyEntryDecExecCb,
 * mwPlyEntryDecSkipCb, mwPlySetNeverSkip, MWSFD_AdjustGetFrmTiming and mwPlySetLimitTime. The
 * PlayStation 2 release has these functions (the GameCube version only the second), and an
 * unstripped PS2 binary of Sonic Heroes has their names. The other names follow what the code does
 * with the condition. A number that is missing here has no use in this game. */
/* the video decoder goes on after an error (MPV_COND_ERR_RECOVER) */
#define SFD_COND_ERR_RECOVER 0x00
/* passed on to condition 2 of the video decoder, which nothing reads */
#define SFD_COND_MPV_COND2 0x01
/* the types of pictures that are decoded; the others are skipped */
#define SFD_COND_DEC_IPIC 0x02
#define SFD_COND_DEC_PPIC 0x03
#define SFD_COND_DEC_BPIC 0x04
#define SFD_COND_VIDEO_ON 0x05
#define SFD_COND_AUDIO_ON 0x06
/* empty B pictures are decoded, too */
#define SFD_COND_DEC_EMPTY_BPIC 0x07
/* a reset of the handle keeps the data that was supplied already */
#define SFD_COND_KEEP_SUP 0x08
/* pictures are handed out without a look at the time, and the play starts after
 * SFD_COND_START_WAIT */
#define SFD_COND_IGNORE_TIME 0x0E
#define SFD_COND_SYNCMODE 0x0F /* the source of the time, SFD_SYNCMODE_* */
/* the time at which the play ends, and its units per second */
#define SFD_COND_ETIME 0x14 /* SFD_ETIME_NONE for no such time */
#define SFD_COND_ETIME_UNIT 0x15
#define SFD_COND_PREPSIZE 0x16
#define SFD_COND_NUM_PREP_FRM 0x17 /* pictures to decode before the play starts */
#define SFD_COND_ETRG 0x19     /* which streams have to end for the end of the play, SFD_ETRG_* */
#define SFD_COND_ADXT_ERR 0x1A /* errors of the ADXT handle are errors of this handle, too */
#define SFD_COND_SVRFREQ 0x1B  /* calls of the ADXT library's server per second */
/* MPV_COND_ADJUST_Y16 follows the colour type in the file header (sfmpv_SetCondY16) */
#define SFD_COND_Y16 0x1C
#define SFD_COND_VID_STMID 0x1D
#define SFD_COND_AUD_STMID 0x1E
/* functions to call after a picture is decoded or skipped */
#define SFD_COND_DEC_EXEC_CB 0x24
#define SFD_COND_DEC_SKIP_CB 0x25
#define SFD_COND_MAX_SKIP 0x26 /* late pictures that may be skipped in a row */
#define SFD_COND_NEVER_SKIP 0x27
/* the time it takes to get a picture ready for display, and its units per second: a picture that
 * cannot make it is late */
#define SFD_COND_DTIME 0x2A
#define SFD_COND_DTIME_UNIT 0x2B
/* in thousandths of a vsync: how much earlier than its time a picture is handed out, and how long
 * the play waits with SFD_COND_IGNORE_TIME */
#define SFD_COND_GETFRM_TIMING 0x2C
#define SFD_COND_START_WAIT 0x2D
/* in 1/10000 s: how far the times of a picture and of the play may lie apart to count as equal */
#define SFD_COND_TIME_TOLERANCE 0x2E
/* only the headers are wanted (SFD_StartHeadAnaly sets it, PS2 0x1B6350): the start goes to the
 * standby state, and every picture is skipped */
#define SFD_COND_HEAD_ANALY 0x2F
/* with it set, SFMPV_Seek also lets the decoder accept GOP start codes (MPV_DLM_GOP) after the
 * header data of the seek analysis is decoded */
#define SFD_COND_SEEK_GOP_DLM 0x30
#define SFD_COND_CONCAT 0x31 /* concatenated play (SFD_SetConcatPlay) */
/* seconds after which a time that stands still ends the play; 0 for never */
#define SFD_COND_STAGNANT_SEC 0x33
/* time codes are worked out from the time stamps (sfmpv_ReformTc) */
#define SFD_COND_REFORM_TC 0x34
/* seconds between the time codes of two GOPs that count as an error */
#define SFD_COND_TCERR_SEC 0x35
#define SFD_COND_LIMIT_TIME 0x36 /* time of play in milliseconds after which it stops */
#define SFD_COND_STMID_STRICT 0x37
/* the end code of the program stream or of the video does not end it */
#define SFD_COND_SYSTEM_ENDCODE_SKIP 0x38
#define SFD_COND_VIDEO_ENDCODE_SKIP 0x39
#define SFD_COND_VID_SELECT 0x3B
/* the preparation waits for the amount of data that the video stream asks for */
#define SFD_COND_USE_VBVSIZ 0x3C
#define SFD_COND_TMR_TYPE 0x3D /* the timer to use (UTY_InitTmr) */
/* settings of the smoothed time of the sound (SFTST_Set*), the times in microseconds */
#define SFD_COND_TST_MOVAVE_RANGE 0x3E
#define SFD_COND_TST_TOLERANCE 0x3F
#define SFD_COND_TST_EXCESS_ERR 0x40
#define SFD_COND_TST_ADJ_START 0x41
#define SFD_COND_TST_ADJ_POFF 0x42
/* pause while the input data runs out: switch, and the limits in microseconds */
#define SFD_COND_BPA 0x43
#define SFD_COND_BPA_ON_LIMIT 0x44
#define SFD_COND_BPA_OFF_LIMIT 0x45
#define SFD_COND_ENOUGH_VIDATA 0x46 /* bytes of video data that are enough to go on */
/* 1: every vsync updates the time of the handle. Later versions of CRI's player have
 * mwPlySetUpdateTimeAuto for this. */
#define SFD_COND_UPDATE_TIME_AUTO 0x47
#define SFD_COND_TST_FLG 0x48 /* use the smoothed time of the sound (SFTST_SetTstFlg) */
/* the first GOP is taken for one with broken_link set */
#define SFD_COND_BROKEN_LINK 0x49
/* functions for the headers of the program stream and of the video, and their arguments */
#define SFD_COND_HDRCB_FN 0x4B
#define SFD_COND_HDRCB_OBJ 0x4C
#define SFD_COND_SEQHDRCB_FN 0x4D
#define SFD_COND_SEQHDRCB_OBJ 0x4E
/* switch video / audio off when the stream has no elementary stream and no input data once the
 * other stream's output is prepared (sfmps_ProcPrep) */
#define SFD_COND_VIDEO_AUTO_OFF 0x4F
#define SFD_COND_AUDIO_AUTO_OFF 0x50
#define SFD_COND_SYSFN 0x55
#define SFD_COND_SYSOBJ 0x56
#define SFD_COND_PSMAPFN 0x57
#define SFD_COND_PSMAPOBJ 0x58
#define SFD_COND_PESFN 0x5B
#define SFD_COND_PESOBJ 0x5C
/* address and size of a sequence header the application supplies before the stream; with the
 * decoder still waiting for the first sequence header, sfmpv_ExecServerSub decodes it as the
 * picture attributes (MPV_DecodePicAtr) */
#define SFD_COND_HDRDAT_ADR 0x5D
#define SFD_COND_HDRDAT_SIZE 0x5E
#define SFD_COND_SIZECB_FN 0x5F /* function that checks the size of the pictures */

#define SFD_ETIME_NONE -4 /* SFD_COND_ETIME (inferred name) */

/* Values of SFD_COND_ETRG; the names are inferred. */
#define SFD_ETRG_BOTH 0
#define SFD_ETRG_AUDIO 1
#define SFD_ETRG_VIDEO 2
#define SFD_ETRG_EITHER 3

#define SFD_VFRM_NUM 16

/* SFMPV_FRM.stat */
#define SFMPV_FRM_FREE 0
#define SFMPV_FRM_ALLOC 1
#define SFMPV_FRM_STBY 2
#define SFMPV_FRM_DRAWN 3
#define SFMPV_FRM_REF 4

/* decoded frame object of the video driver (0xE8 bytes) */
typedef struct {
    Sint32 stat;          /* 0x00 */
    Sint32 lock;          /* 0x04 */
    void *buf;            /* 0x08 frame buffer (sfmpv_ta_adr_tbl entry) */
    SFTIM_TTU ttu;        /* 0x0C display time (ttu.tc: GOP time code + temporal reference) */
    Sint32 ftime;         /* 0x38 */
    Sint32 tunit;         /* 0x3C */
    Sint32 errcnt;        /* 0x40 MPV_FRM.errcnt + tmpref_adj + those of the reference frames */
    Sint32 rcvcnt;        /* 0x44 MPV_FRM.rcvcnt + those of the reference frames */
    Sint32 concat_cnt;    /* 0x48 files finished before its own in concatenated play */
    Sint32 time_per_file; /* 0x4C ttu.val */
    Sint32 time;          /* 0x50 ttu.val + concatenation time */
    SFMPV_PICUSR *picusr; /* 0x54 */
    Sint32 frmid;         /* 0x58 id with which the frame was handed out, otherwise -1 */
    MPV_PICATR picatr;    /* 0x5C picture attributes (disp_order: key of sfmpvf_IsChkFirst) */
    Sint64 pts;           /* 0xE0 */
} SFMPV_FRM;
CHECK_SIZEOF(SFMPV_FRM, 0xE8);
CHECK_OFFSETOF(SFMPV_FRM, picatr, 0x5C);
CHECK_OFFSETOF(SFMPV_FRM, pts, 0xE0);

/* MPEG video decoder parameters (mwsfd_mpvpara, SFD_SetMpvParaTbl; 0x24 bytes) */
typedef struct {
    Sint32 cwidth;     /* 0x00 chroma plane width (32-byte rounded half width) */
    Sint32 cheight;    /* 0x04 */
    Sint32 width;      /* 0x08 */
    Sint32 height;     /* 0x0C */
    Uint8 *rfb_base;   /* 0x10 reference-frame base; null when using the address table */
    Sint32 max_width;  /* 0x14 */
    Sint32 max_height; /* 0x18 */
    Sint32 nfrm;       /* 0x1C decoded frame buffers */
    Uint8 *ta_base;    /* 0x20 decoded-frame base; null when using the address table */
} SFMPV_PARA;
CHECK_SIZEOF(SFMPV_PARA, 0x24);

/* A picture dimension rounded up to whole macroblocks, and the pitches of the luma and chroma (half
 * width) planes for a picture width, rounded up to 32 bytes. The names of these three and of
 * SFMPV_FRMSIZE are inferred. */
#define SFMPV_ALIGN_MB(x) (((x) + 15) / 16 * 16)
#define SFMPV_YPITCH(width) ((SFMPV_ALIGN_MB(width) + 31) / 32 * 32)
#define SFMPV_CPITCH(width) ((SFMPV_ALIGN_MB(width) / 2 + 31) / 32 * 32)

/* Size of a frame buffer for a picture size: the three planes and 32 bytes more. */
#define SFMPV_FRMSIZE(width, height)                                                               \
    (SFMPV_ALIGN_MB(height) * SFMPV_YPITCH(width) +                                                \
     SFMPV_ALIGN_MB(height) / 2 * SFMPV_CPITCH(width) * 2 + 32)

#define SFMPV_FRM_NUM 16

/* picture user data area handed over by SFD_SetPicUsrBuf (SFMPV_WORK + 0x1000) */
typedef struct {
    void *buf;                        /* 0x00 */
    Sint32 num;                       /* 0x04 */
    Sint32 siz;                       /* 0x08 */
    SFMPV_PICUSR cur;                 /* 0x0C of the picture being decoded (name inferred) */
    SFMPV_PICUSR slot[SFMPV_FRM_NUM]; /* 0x14 */
} SFMPV_PICUSRINF;
CHECK_SIZEOF(SFMPV_PICUSRINF, 0x94);

/* Which picture types the video driver skips until it has the reference pictures they need. The
 * names are inferred from the skip decision (sfmpv_IsDefect) and the transitions
 * (sfmpv_UpdateDefect). */
typedef enum {
    SFMPV_PICSTAT_SKIP_PB = 2,  /* P and B pictures: no reference picture decoded */
    SFMPV_PICSTAT_SKIP_B = 3,   /* B pictures: one reference picture decoded */
    SFMPV_PICSTAT_SKIP_NONE = 5 /* none */
} SFMPV_PICSTAT;

/* The PTS entry the pictures of the video stream are counted from, and the pictures since the one
 * that carried it (0x20 bytes). The PlayStation 2 release passes it by address to the functions
 * that reset it (0x1AE230) and that work out the time of a picture (0x1AE258). The names of the
 * record and its members are inferred. */
typedef struct {
    Sint32 tmpref; /* 0x00 temporal reference of the picture carrying the PTS */
    Sint32 ofst;   /* 0x04 pictures since the PTS */
    Sint32 max;    /* 0x08 */
    SFPTS_ENT ent; /* 0x10 replaced when the first 4 bytes of a new entry differ */
} SFMPV_PTSWK;
CHECK_SIZEOF(SFMPV_PTSWK, 0x20);

/* video driver work (tr[SFMPV_TR].hn, SFD_OBJ + 0x23A8, 0x10A0 bytes) */
typedef struct {
    struct MPV_OBJ *mpv;          /* 0x000 */
    SFMPV_PARA para;              /* 0x004 */
    void *rfb_adr[2];             /* 0x028 reference frame buffers */
    void *ta_adr[SFMPV_FRM_NUM];  /* 0x030 decoded frame buffers */
    SFMPV_FRM *curfrm;            /* 0x070 frame handed out by SFMPV_GetRead */
    SFMPV_PICSTAT picstat;        /* 0x074 */
    Sint32 dlmmask;               /* 0x078 MPV_DLM_* start code classes accepted by the decoder */
    Sint32 termflg;               /* 0x07C decoder terminated */
    Sint32 gopstat;               /* 0x080 */
    Sint32 nskip;                 /* 0x084 frames skipped in a row */
    Sint32 concat_cnt;            /* 0x088 files finished in concatenated play */
    MPV_PICATR picatr;            /* 0x08C attributes of the picture being decoded */
    Sint32 last_ngop;             /* 0x10C */
    Sint32 newgop;                /* 0x110 the picture starts a new GOP */
    Sint32 vbvsiz;                /* 0x114 */
    SFMPV_PTSWK ptswk;            /* 0x118 */
    Sint32 refidx[2];             /* 0x138 reference frame buffer indices (forward, backward) */
    MPV_RFB rfbuf[2];             /* 0x140 reference frame planes handed to the decoder */
    SFMPV_FRM *ref[2];            /* 0x160 reference frames (forward, backward) */
    SFMPV_FRM *pendfrm;           /* 0x168 frame left pending by sfmpv_DecodeFrm */
    Sint32 skipret;               /* 0x16C */
    Sint32 dlmwait;               /* 0x170 */
    Sint32 tmpref_adj;            /* 0x174 */
    Sint32 nfrm;                  /* 0x178 */
    Sint32 x17c;                  /* 0x17C */
    SFMPV_FRM frm[SFMPV_FRM_NUM]; /* 0x180 */
    SFMPV_PICUSRINF picusr;       /* 0x1000 */
    Sint32 x1094;                 /* 0x1094 */
    Sint64 pts;                   /* 0x1098 PTS of the picture being decoded */
} SFMPV_WORK;
CHECK_SIZEOF(SFMPV_WORK, 0x10A0);
CHECK_OFFSETOF(SFMPV_WORK, picatr, 0x8C);
CHECK_OFFSETOF(SFMPV_WORK, rfbuf, 0x140);

/* The bytes that went through a stream. The members are named as in the record that CRI's player
 * hands out (mwPlyGetFlowInf). */
typedef struct {
    Sint64 supplied;  /* 0x00 written to the stream's buffer */
    Sint64 consumed;  /* 0x08 taken out of it, the discarded ones included */
    Sint64 discarded; /* 0x10 thrown away */
} SFD_FLOWCNT;
CHECK_SIZEOF(SFD_FLOWCNT, 0x18);

/* player information (SFD_OBJ + 0x950, 0xA8 bytes), also passed to the functions of the conditions
 * 0x24 and 0x25 */
typedef struct {
    Sint32 ndecpic;     /* 0x00 decoded pictures (SFPLY_AddDecPic) */
    Sint32 nskippic;    /* 0x04 skipped pictures (SFPLY_AddSkipPic) */
    Sint32 dctcnt0;     /* 0x08 the two counters of MPV_GetDctCnt */
    Sint32 dctcnt1;     /* 0x0C */
    Sint32 nskipemptyb; /* 0x10 skipped empty B pictures (sfmpv_IsEmptyBpic) */
    Sint32 nskipemptyp; /* 0x14 skipped empty P pictures (sfmpv_IsEmptyBpic) */
    Sint32 getcnt;      /* 0x18 frames taken by SFD_GetFrm */
    Sint32 relcnt;      /* 0x1C frames returned by SFD_RelFrm */
    Sint32 bpa;         /* 0x20 the playback is paused for lack of data */
    Sint32 nbpa;        /* 0x24 how often that happened */
    Sint32 vin_empty;   /* 0x28 the video input holds a start code at most (sfmpv_DecodeOneUnit) */
    Sint32 nofrm;       /* 0x2C no frame is free for the next picture (sfmpv_SetFrmPara) */
    Sint32 x30;         /* 0x30 */
    SFD_FLOWCNT system; /* 0x38 system stream (sfd_mps.c) */
    SFD_FLOWCNT video;  /* 0x50 video stream (sfd_mpv.c) */
    SFD_FLOWCNT audio;  /* 0x68 audio stream (sfd_adxt.c) */
    SFD_FLOWCNT adxtin; /* 0x80 input joint of the ADXT handle (sfd_adxt.c) */
    Sint32 rsv[4];      /* 0x98 */
} SFD_PLYINF;
CHECK_SIZEOF(SFD_PLYINF, 0xA8);

typedef void (*SFPLY_PICFN)(SFD sfd, Sint32 pic_type, SFD_PLYINF *inf);

/* readable / writable regions of a ring buffer (two chunks each, sfd_buf.c) */
typedef struct {
    SJCK ck1;      /* 0x00 */
    SJCK ck2;      /* 0x08 */
    Sint32 rsv[3]; /* 0x10 */
} SFBUF_RINF;
CHECK_SIZEOF(SFBUF_RINF, 0x1C);

/* the 15 driver interfaces known to the library (SFTRN_Init) */
typedef struct {
    const SFD_TR_IF *tbl[15]; /* 0x00 */
} SFTRN_TRIF_TBL;
CHECK_SIZEOF(SFTRN_TRIF_TBL, 0x3C);

/* error callback state (sfd_lib.c), per handle at SFD_OBJ + 0x9F8 and library-wide */
typedef struct {
    void (*fn)(void *obj, Sint32 code); /* 0x00 */
    void *obj;                          /* 0x04 */
    Sint32 code;                        /* 0x08 first error code */
    Sint32 errcnt;                      /* 0x0C sum of MPV_FRM.errcnt */
    Sint32 rcvcnt;                      /* 0x10 sum of MPV_FRM.rcvcnt */
} SFLIB_ERRINF;
CHECK_SIZEOF(SFLIB_ERRINF, 0x14);

/* Sofdec file header analysis results (sfd_hds.c, 0x894 bytes): SFD_OBJ + 0x78, SFSEE_WORK + 0xC */
#define SFHDS_RAW_SIZE 0x800

typedef struct {
    Sint32 numelem_tot;   /* 0x00 numbers of streams */
    Sint32 numelem_aud;   /* 0x04 */
    Sint32 numelem_vid;   /* 0x08 */
    Sint32 numelem_prv;   /* 0x0C */
    Sint32 maxplylen_aud; /* 0x10 */
    Sint32 maxplylen_vid; /* 0x14 */
    Sint32 maxfrmnum;     /* 0x18 */
} SFHDS_SYS;
CHECK_SIZEOF(SFHDS_SYS, 0x1C);

typedef struct {
    Sint32 codec; /* 0x00 */
    Sint32 layer; /* 0x04 */
    Sint32 chnum; /* 0x08 */
    Sint32 smphz; /* 0x0C */
} SFHDS_AUD;
CHECK_SIZEOF(SFHDS_AUD, 0x10);

typedef struct {
    Sint32 codec;         /* 0x00 */
    Sint32 bitrate;       /* 0x04 */
    Sint32 picw;          /* 0x08 */
    Sint32 pich;          /* 0x0C */
    Sint32 picrate;       /* 0x10 */
    Sint32 ftr_eff;       /* 0x14 feature information present */
    Sint32 ftr_coltype;   /* 0x18 */
    Sint32 ftr_pictype;   /* 0x1C */
    Sint32 ftr_fixflg;    /* 0x20 */
    Sint32 ftr_shcfixflg; /* 0x24 */
    Sint32 ftr_expand;    /* 0x28 */
    Sint32 ftr_gopn;      /* 0x2C */
    Sint32 ftr_gopm;      /* 0x30 */
} SFHDS_VID;
CHECK_SIZEOF(SFHDS_VID, 0x34);

typedef struct {
    Sint32 valid;              /* 0x00 header analysed */
    Sint32 ver_major;          /* 0x04 muxer tool version */
    Sint32 ver_minor;          /* 0x08 */
    Sint32 byterate;           /* 0x0C (negative for tool versions before 1.10) */
    Sint32 hdrsiz;             /* 0x10 */
    Sint32 packtype;           /* 0x14 */
    Sint32 pketsizlen;         /* 0x18 */
    Sint32 packsiz;            /* 0x1C */
    SFHDS_SYS sys;             /* 0x20 */
    Sint32 stmid_prv1;         /* 0x3C 0xBD when present */
    Sint32 stmid_prv2;         /* 0x40 0xBF when present */
    Sint32 stmid_aud;          /* 0x44 first audio stream id (0xC0..0xDF) */
    Sint32 stmid_vid;          /* 0x48 first video stream id (0xE0..0xEF) */
    SFHDS_AUD aud;             /* 0x4C */
    SFHDS_VID vid;             /* 0x5C */
    Sint32 rawsiz;             /* 0x90 */
    Uint8 raw[SFHDS_RAW_SIZE]; /* 0x94 */
} SFHDS_FHD;
CHECK_SIZEOF(SFHDS_FHD, 0x894);

/* raw copies of the pack + system header (video one, audio one) kept for seeking (sfd_mps.c) */
typedef struct {
    Uint8 data[2][0xB0]; /* 0x00 */
    Sint32 len[2];       /* 0x160 */
} SFSEE_SYSHD;
CHECK_SIZEOF(SFSEE_SYSHD, 0x168);

/* system stream analysis kept in the seek work (sfd_mps.c), SFSEE_WORK + 0x8A0 */
typedef struct {
    Sint32 analyzed;   /* 0x00 */
    Sint32 byterate;   /* 0x04 mux_rate of the pack header * 50 */
    Sint32 fixflg;     /* 0x08 fixed_flag of the system header */
    Sint32 nvid;       /* 0x0C video streams of the system header */
    Sint32 naud;       /* 0x10 audio streams */
    Sint32 x14;        /* 0x14 */
    Sint64 pts_base;   /* 0x18 video PTS base saved from SFTIM_WORK.pts_base (inferred) */
    Sint64 pts_min;    /* 0x20 */
    Sint32 stmid_vid;  /* 0x28 first video stream id */
    Sint32 stmid_aud;  /* 0x2C first audio stream id */
    SFSEE_SYSHD syshd; /* 0x30 */
} SFSEE_SHDR;          /* 0x198 */
CHECK_SIZEOF(SFSEE_SHDR, 0x198);

/* audio stream header analysis kept in the seek work (SFSEE_WORK.aud) */
typedef struct {
    Sint32 analyzed; /* 0x00 header analysed (driver 3) */
    Sint32 byterate; /* 0x04 sfreq * nch * 9 / 16: 18 bytes hold 32 samples */
    Sint32 fixflg;   /* 0x08 1: the rate is constant */
    Sint32 nch;      /* 0x0C channels */
    Sint32 sfreq;    /* 0x10 sampling rate */
    Sint32 nsmpl;    /* 0x14 samples */
} SFSEE_AHDR;
CHECK_SIZEOF(SFSEE_AHDR, 0x18);

/* header data the seek analysis keeps (SFSEE_VHDR.hdr, decoded by SFMPV_Seek through a pointer to
 * it; sfmpv_ChkFatal checks that SFSEE_VHDR past its first 0x38 bytes is at most 0x204 bytes) */
typedef struct {
    Sint8 data[0x200]; /* 0x000 */
    Sint32 len;        /* 0x200 */
} SFSEE_HDRDAT;
CHECK_SIZEOF(SFSEE_HDRDAT, 0x204);

/* video stream header analysis kept in the seek work (SFSEE_WORK.vid) */
typedef struct {
    Sint32 analyzed;  /* 0x00 video header analysed (driver 2) */
    Sint32 byterate;  /* 0x04 bit_rate * 50; 0 when the rate is variable */
    Sint32 fixflg;    /* 0x08 1: the rate is constant */
    SFTIM_TTU ttu;    /* 0x0C seek analysis time, copied into SFTIM_WORK.ttu0 by SFMPV_Seek */
    SFSEE_HDRDAT hdr; /* 0x38 */
} SFSEE_VHDR;
CHECK_SIZEOF(SFSEE_VHDR, 0x23C);

/* seek support work supplied by the user through SFD_EntrySeek (sfd_see.c); the header analysis
 * results of the video / audio streams are kept here, followed by the user-set totals */
typedef struct {
    Sint32 analyzed;             /* 0x000 header analysis done (sfsee_ExecHeadAnaly) */
    Sint32 hdr_byterate;         /* 0x004 the byte rate that the headers tell */
    Sint32 hdr_fixflg;           /* 0x008 whether it is constant */
    SFHDS_FHD fhd;               /* 0x00C system header analysis */
    SFSEE_SHDR shdr;             /* 0x8A0 system stream analysis (sfd_mps.c), 0x198 bytes */
    Uint8 pada38[0xAD0 - 0xA38]; /* 0xA38 */
    SFSEE_VHDR vid;              /* 0xAD0 video header analysis (driver 2) */
    SFSEE_AHDR aud;              /* 0xD0C audio header analysis (driver 3) */
    Uint8 padd24[0xDA8 - 0xD24]; /* 0xD24 */
    Sint32 rate;                 /* 0xDA8 estimated byte rate */
    Sint32 fsize_est;            /* 0xDAC file size seen by the input driver */
    Sint32 tot_est;              /* 0xDB0 total time from the concatenation work */
    Sint32 tunit_est;            /* 0xDB4 */
    Sint32 vplay;                /* 0xDB8 the video plays (SFSEE_FixAvPlay) */
    Sint32 aplay;                /* 0xDBC the audio plays */
    Sint32 xdc0;                 /* 0xDC0 */
    Sint32 fsize;                /* 0xDC4 SFD_SetFileSize */
    Sint32 tottime;              /* 0xDC8 SFD_SetTotTime */
    Sint32 tunit;                /* 0xDCC */
    Sint32 byterate;             /* 0xDD0 SFD_SetByteRate */
    Sint32 seekpos;              /* 0xDD4 SFD_SetSeekPos */
} SFSEE_WORK;
CHECK_SIZEOF(SFSEE_WORK, 0xDD8);

typedef struct {
    Sint32 x00;  /* 0x00 */
    Sint32 pos;  /* 0x04 requested seek position (-3: none) */
    Sint32 unit; /* 0x08 its unit */
} SFSEE_REQ;
CHECK_SIZEOF(SFSEE_REQ, 0xC);

/* ADX audio driver creation parameters (SFD_SetAdxtPara, 0x1C bytes) */
typedef struct {
    Sint32 bsize;    /* 0x00 ring buffer size */
    Sint32 xsize;    /* 0x04 ring buffer extra size */
    void *buf;       /* 0x08 ring buffer (32-byte aligned) */
    Sint32 maxnch;   /* 0x0C */
    Sint32 maxsfreq; /* 0x10 48000 in this game; nothing reads it (name inferred) */
    Sint32 worksize; /* 0x14 */
    void *work;      /* 0x18 ADXT work (32-byte aligned) */
} SFADXT_PARA;
CHECK_SIZEOF(SFADXT_PARA, 0x1C);

/* ADX audio driver work (sfd_adxt.c, tr[SFADXT_TR].hn), SFD_OBJ + 0x3448 */
typedef struct {
    ADXT adxt;        /* 0x00 */
    SJ sj;            /* 0x04 ring buffer stream joint fed by the transfer */
    SFADXT_PARA para; /* 0x08 */
    Sint32 tcount;    /* 0x24 last time (-1) */
    Sint32 tunit;     /* 0x28 (1) */
    Sint32 waitflg;   /* 0x2C the sound waits for SFADXT_Start */
    Sint32 discard;   /* 0x30 samples still to discard */
    Sint32 seekflg;   /* 0x34 */
    Sint32 smplofst;  /* 0x38 samples skipped before the audio start */
    void (*func)(SFD sfd, Sint8 *data, Sint32 len,
                 Sint32 *nbyte); /* 0x3C transfer state function */
    Sint32 x40;                  /* 0x40 */
    Sint32 svrfreq;              /* 0x44 (-1) */
    Sint32 totbyte;              /* 0x48 bytes copied into the stream joint */
    Sint32 x4c;                  /* 0x4C */
} SFADXT_WORK;
CHECK_SIZEOF(SFADXT_WORK, 0x50);

/* seek request state, SFD_OBJ + 0x3550 */
typedef struct {
    SFSEE_WORK *wk; /* 0x00 */
    SFSEE_REQ req;  /* 0x04 */
} SFSEE_HN;
CHECK_SIZEOF(SFSEE_HN, 0x10);

/* creation parameters (SFD_Create, 0x44 bytes); the handle starts with a copy of them
 * (sfd_ply.c) */
typedef struct {
    const SFD_TR_IF **trif_tbl; /* 0x00 the transfer drivers, NULL for one that is not needed */
    Uint32 adr;                 /* 0x04 buffer work base (aligned to 32 in place by sfply_InitHn) */
    Sint32 size[SFD_BUF_NUM];   /* 0x08 sizes of the buffers; that of SFBUF_UO is not used */
    Sint32 unit;                /* 0x28 ring buffer 0 alignment */
    Sint32 nfrm;                /* 0x2C frame buffers */
    Sint32 width;               /* 0x30 largest picture */
    Sint32 height;              /* 0x34 */
    Sint32 buffmt;              /* 0x38 SFD_BUFFMT_* */
    void *hnwork;               /* 0x3C handle work (SFD_OBJ, aligned to 32) */
    Sint32 hnwksiz;             /* 0x40 its size (>= 0x3660, SFD_HNWORK_MIN) */
} SFD_CREPRM;
CHECK_SIZEOF(SFD_CREPRM, 0x44);

/* What SFD_AnalyCreInf finds in the first blocks of a file: the drivers and some parameters of a
 * handle that plays it. The names are inferred, the values are from the PlayStation 2 release. */
typedef struct {
    Sint8 creatable;          /* 0x00 a decoder was found, or the packs have no fixed size */
    Sint8 avail;              /* 0x01 a decoder was found */
    const SFD_TR_IF *sd;      /* 0x04 demultiplexer, 0 for a plain stream */
    const SFD_TR_IF *vd;      /* 0x08 video decoder, 0 for none */
    const SFD_TR_IF *ad;      /* 0x0C audio decoder, 0 for none */
    Sint32 packsiz;           /* 0x10 size of the packs, -1 when they have no fixed size */
    Sint32 width;             /* 0x14 */
    Sint32 height;            /* 0x18 */
    Sint32 byterate;          /* 0x1C */
    Sint32 picrate;           /* 0x20 pictures per second x1000 */
    Sint32 x24;               /* 0x24 */
    Sint8 nch;                /* 0x28 audio channels */
    Sint32 sfreq;             /* 0x2C audio sampling rate */
    Uint8 pad30[0x40 - 0x30]; /* 0x30 */
} SFD_CREINF;
CHECK_SIZEOF(SFD_CREINF, 0x40);

/* Optional PTS manager hooks (sfd_ply.c; nothing in the game sets them). The system stream driver
 * passes the PTS of each packet for buffer 2 (the audio driver's input) to the info hook; when it
 * returns -1 the packet is not written and stays unconsumed. */
typedef Sint32 (*SFPLY_PTSINFO_FN)(SFPLY_PTSM *ptsm, SFPTS_ENT *ent);
typedef void (*SFPLY_PTSRESET_FN)(SFPLY_PTSM *ptsm);
extern SFPLY_PTSINFO_FN SFPLY_SetPtsInfo;
extern SFPLY_PTSRESET_FN SFPLY_ResetPtsm;

/* server time statistics (sfd_tmr.c, 0x20 bytes) */
typedef struct {
    Sint64 sum; /* 0x00 */
    Sint64 min; /* 0x08 */
    Sint64 max; /* 0x10 */
    Sint32 cnt; /* 0x18 */
} SFTMR_TSUM;
CHECK_SIZEOF(SFTMR_TSUM, 0x20);

/* timer information (SFD_OBJ + 0x3560, 0xE0 bytes) */
typedef struct {
    SFTMR_TSUM dec[5];   /* 0x00 decoding of a picture, by picture type */
    SFTMR_TSUM svr;      /* 0xA0 step of the handle's server (sfply_ExecOne) */
    Sint64 start;        /* 0xC0 clock when the first frame was taken */
    Sint64 end;          /* 0xC8 clock at the end of the playback */
    Sint64 tunit;        /* 0xD0 clock units per second */
    Sint32 nfrm;         /* 0xD8 frames taken */
    Float32 average_fps; /* 0xDC */
} SFD_TMRINF;
CHECK_SIZEOF(SFD_TMRINF, 0xE0);

/* system stream (MPS) driver work (sfd_mps.c), SFD_OBJ + 0x2198, tr[SFMPS_TR].hn */
#define SFMPS_STMID_MIN 0xBC
#define SFMPS_STMID_MAX 0xFF
#define SFMPS_OUTSJ_NUM (SFMPS_STMID_MAX - SFMPS_STMID_MIN + 1)

typedef struct {
    struct MPS_OBJ *mps;       /* 0x000 */
    Sint32 nvid;               /* 0x004 video_bound of the system headers */
    Sint32 naud;               /* 0x008 audio_bound */
    Sint32 x0c;                /* 0x00C */
    Sint64 pts_min;            /* 0x010 minimum audio PTS */
    Sint64 pts_min2;           /* 0x018 */
    Sint32 concat_cnt;         /* 0x020 end codes passed in concatenated play */
    Sint32 last_vid;           /* 0x024 stream id of the last video packet */
    Sint32 last_aud;           /* 0x028 stream id of the last audio packet */
    Sint32 first_vid;          /* 0x02C first video stream id seen (-1) */
    Sint32 first_aud;          /* 0x030 */
    Sint32 cur_vid;            /* 0x034 video stream id being decoded (-1) */
    Sint32 cur_aud;            /* 0x038 */
    Sint32 endcode;            /* 0x03C an end code was seen at the pack start */
    SJ outsj[SFMPS_OUTSJ_NUM]; /* 0x040 element output stream joints by stream id - 0xBC */
    void (*outfn)(void *obj, Sint32 stmid); /* 0x150 */
    void *outobj;                           /* 0x154 */
    Sint32 skip;                            /* 0x158 bytes of the pack still to skip (-1: none) */
    Sint32 x15c;                            /* 0x15C */
    Sint32 x160;                            /* 0x160 */
    Sint32 x164;                            /* 0x164 */
} SFMPS_WORK;                               /* 0x168 */
CHECK_SIZEOF(SFMPS_WORK, 0x168);

/* movie information (SFD_OBJ + 0x90C): the video driver takes the picture size, bit rate, frame
 * rate and VBV buffer size from the first sequence header (sfmpv_SetMvInf), the system stream
 * driver the rates of the pack and system headers (sfmps_SetMvInf), and the numbers of streams are
 * those of the Sofdec header (sfhds_SetMvInf) or, without one, those that the system stream driver
 * counts.
 * SFD_GetMvInf copies the record to the caller; the game has no code of that function. */
typedef struct {
    Sint32 width;       /* 0x00 picture size in pixels */
    Sint32 height;      /* 0x04 */
    Sint32 mb_width;    /* 0x08 size in macroblocks */
    Sint32 mb_height;   /* 0x0C */
    Sint32 bitrate;     /* 0x10 as MPV_GetBitRate returns it (0: no sequence header yet) */
    Sint32 picrate;     /* 0x14 frame rate type (index into SFTIM_prate, 0: unknown) */
    Sint32 mux_rate;    /* 0x18 last positive mux_rate of a pack header */
    Sint32 fixflg;      /* 0x1C (1) fixed_flag of the system header */
    Sint32 vbvbufsiz;   /* 0x20 VBV buffer size (MPV_GetVbvBufSiz) */
    Sint32 numelem_aud; /* 0x24 -1: unknown */
    Sint32 numelem_vid; /* 0x28 */
    Sint32 numelem_prv; /* 0x2C */
    Sint32 rsv[4];      /* 0x30 only cleared */
} SFD_MVINF;
CHECK_SIZEOF(SFD_MVINF, 0x40);

/* The two pairs of functions with which the application takes frames (SFD_OBJ.frmaccess); the first
 * access selects one of them. The names are inferred. */
#define SFD_FRMACCESS_NONE 0
#define SFD_FRMACCESS_SINGLE 1 /* SFD_GetFrm and SFD_RelFrm: one frame at a time */
#define SFD_FRMACCESS_ID 2     /* SFD_GetFrmWithId and SFD_RelFrmById: every frame has an id */

typedef struct SFD_OBJ {
    SFD_CREPRM prm;                /* 0x00 */
    Sint32 chg_flg;                /* 0x44 set after a control change */
    Sint32 stat;                   /* 0x48 */
    Sint32 req;                    /* 0x4C requested state (3 = standby, 4 = start) */
    Sint32 pause_sw;               /* 0x50 */
    Sint32 pause_cnt;              /* 0x54 */
    Sint32 frmaccess;              /* 0x58 SFD_FRMACCESS_* */
    Sint32 next_frmid;             /* 0x5C id for the next frame (SFMPVF_GetNewFrmId) */
    Uint8 pad60[0x74 - 0x60];      /* 0x60 */
    Sint32 x74;                    /* 0x74 */
    SFHDS_FHD fhd;                 /* 0x78 file header analysis */
    SFD_MVINF mvinf;               /* 0x90C */
    Sint32 x94c;                   /* 0x94C */
    SFD_PLYINF plyinf;             /* 0x950 */
    SFLIB_ERRINF err;              /* 0x9F8 */
    Sint32 cond[SFD_COND_NUM];     /* 0xA0C (SFSET_GetCond) */
    Sint32 cond_def[SFD_COND_NUM]; /* 0xB9C */
    SFTIM_WORK tim;                /* 0xD30 timing work (SFD_TIM) */
    /* The word at 0x12EC lies in the tail padding of tim (SFTIM_WORK is 8-aligned and ends at
     * 0x12F0); nothing in the executable accesses it. */
    Uint8 pad12F0[0x1310 - 0x12F0]; /* 0x12F0 */
    /* A function that takes the address of a buffer has that of the array in a variable first
     * (bufs). With &sfd->buf[n] MWCC adds the array's offset to the index and not, as in the
     * original, to the displacements of the loads. */
    SFBUF_WORK buf[SFD_BUF_NUM]; /* 0x1310 */
    SFD_VFRM vfrm[SFD_VFRM_NUM]; /* 0x16B0 */
    /* tr[SFMPV_TR].hn = SFMPV_WORK *, tr[SFADXT_TR].hn = SFADXT_WORK *,
     * tr[SFAOAP_TR].hn = SFAOAP *, tr[SFUO_TR].hn = SFUO *,
     * tr[SFUO_TR].bufin = user-output SFBUF id */
    SFD_TR tr[SFD_TR_NUM];          /* 0x1F30 */
    Sint32 x2194;                   /* 0x2194 */
    SFMPS_WORK mps;                 /* 0x2198 system stream driver work (tr[SFMPS_TR].hn) */
    Uint8 pad2300[0x23A8 - 0x2300]; /* 0x2300 */
    SFMPV_WORK mpv;                 /* 0x23A8 video driver work (tr[SFMPV_TR].hn) */
    SFADXT_WORK adxt;               /* 0x3448 */
    Uint8 pad3498[0x34FC - 0x3498]; /* 0x3498 */
    SFAOAP aoap;                    /* 0x34FC (tr[SFAOAP_TR].hn) */
    SFUO uo_tbl;                    /* 0x3518 */
    Sint32 x354c;                   /* 0x354C */
    SFSEE_HN see;                   /* 0x3550 (SFD_EntrySeek) */
    SFD_TMRINF tmrinf;              /* 0x3560 */
} SFD_OBJ;
CHECK_SIZEOF(SFD_OBJ, 0x3640);
CHECK_OFFSETOF(SFD_OBJ, tim, 0xD30);
CHECK_OFFSETOF(SFD_OBJ, tim.tst, 0x1020);
CHECK_OFFSETOF(SFD_OBJ, tim.ptsm, 0x12E0);
#define SFD_TIM(sfd) (&(sfd)->tim)
#define SFTIM_LIBWK (&SFLIB_libwork.tim)

/* SFD_Init parameters */
typedef struct {
    SFTRN_TRIF_TBL *trif_tbl; /* 0x00 */
    Sint32 prm1;              /* 0x04 refresh rate of the screen in 1/1000 Hz */
} SFD_INIT_PRM;
CHECK_SIZEOF(SFD_INIT_PRM, 0x8);

/* What lives on while a handle is reset. The type's name follows sflib_InitResetPara. */
typedef struct {
    Sint32 flg; /* 0x0 a handle is being reset (SFPLY_GetResetFlg) */
    ADXT adxt;  /* 0x4 the ADXT handle, kept meanwhile (sfd_adxt.c) */
} SFLIB_RESETPARA;
CHECK_SIZEOF(SFLIB_RESETPARA, 0x8);

/* library-wide work (sfd_lib.c), 0x228 bytes */
typedef struct {
    Sint32 cond[SFD_COND_NUM]; /* 0x000 default conditions */
    SFD_INIT_PRM prm;          /* 0x190 */
    Sint32 x198;               /* 0x198 */
    SFLIB_ERRINF err;          /* 0x19C */
    SFTIM_LIB tim;             /* 0x1B0 */
    Sint32 buf;                /* 0x1BC SFBUF work */
    SFTRN_TRIF_TBL trif;       /* 0x1C0 */
    SFLIB_RESETPARA resetpara; /* 0x1FC */
    SFD hn[SFD_HN_MAX];        /* 0x204 created handles */
    Sint32 x224;               /* 0x224 */
} SFLIB_WORK;
CHECK_SIZEOF(SFLIB_WORK, 0x228);

extern SFLIB_WORK SFLIB_libwork;
/* the handle last validated by SFLIB_CheckHn (sfd_lib.c) */
extern SFD sfd_hn_last;

/* sfd_lib.c */
Bool SFD_IsVersionCompatible(const Char8 *version, Sint32 hnsize);
Sint32 SFD_Init(SFD_INIT_PRM *prm);
Sint32 SFD_Finish(void);
void SFLIB_InitErrInf(SFLIB_ERRINF *err);
Sint32 SFLIB_SetErr(SFD sfd, Sint32 code);
Sint32 SFD_SetErrFn(SFD sfd, void (*fn)(void *obj, Sint32 code), void *obj);
Sint32 SFLIB_CheckHn(SFD sfd);
void SFLIB_LockCs(Sint32 *cs);
void SFLIB_UnlockCs(Sint32 *cs);

/* sfd_set.c */
Sint32 SFD_GetHnStat(SFD sfd);
Sint32 SFD_SetCond(SFD sfd, Sint32 id, Sint32 val);
void SFSET_SetCond(SFD sfd, Sint32 id, Sint32 val);
Sint32 SFD_GetCond(SFD sfd, Sint32 id, Sint32 *val);
Sint32 SFSET_GetCond(SFD sfd, Sint32 id);
Sint32 SFD_GetTrHn(SFD sfd, Sint32 strm, void **hn);

/* sfd_ply.c */
/* default conditions; one entry longer than the SFD_COND_NUM copied into each handle */
extern const Sint32 SFPLY_cond_dfl[101];
Sint32 SFD_GetPaStat(SFD sfd);
Sint32 SFD_SetSupplySj(SFD sfd, SFBUF_SUP *sup);
Sint32 SFD_RelFrm(SFD sfd, SFD_VFRM_INF *frm);
Sint32 SFD_GetFrm(SFD sfd, SFD_VFRM_INF **frm);
Bool SFD_GetFrmWithId(SFD sfd, Sint32 *frmid, SFD_VFRM_INF **frm);
void SFD_RelFrmById(SFD sfd, Sint32 frmid);
Sint32 SFD_GetWritePtr(SFD sfd, SFBUF_RINF *inf);
Sint32 SFD_AddWritePtr(SFD sfd, Sint32 adr, Sint32 nbyte);
Sint32 SFD_TermSupply(SFD sfd);
void SFPLY_SetResetFlg(Sint32 flg);
Sint32 SFPLY_GetResetFlg(void);
Sint32 SFPLY_Stop(SFD sfd);
void SFPLY_CalcAverageFps(SFD sfd);
Sint32 SFD_Stop(SFD sfd);
Sint32 SFD_Start(SFD sfd);
Sint32 SFD_Destroy(SFD sfd);
SFD SFD_Create(SFD_CREPRM *prm, Sint32 x);
Sint32 SFD_ExecOne(SFD sfd);
Bool SFD_IsSvrWait(void);
Bool SFD_IsHnSvrWait(SFD sfd);
void SFD_VbIn(void);
void SFPLY_Init(void);
void SFPLY_AddSkipPic(SFD sfd, Sint32 n, Sint32 pic_type);
void SFPLY_AddDecPic(SFD sfd, Sint32 n, Sint32 pic_type);

/* sfd_uo.c */
Sint32 SFD_SetUsrSj(SFD sfd, Sint32 chno, SJ sj, void (*fn)(SFD sfd, Sint32 chno));

/* sfd_pl2.c */
Sint32 SFD_Pause(SFD sfd, Sint32 sw);
Sint32 SFPL2_Pause(SFD sfd, Sint32 sw);
Sint32 SFD_Standby(SFD sfd);
Sint32 SFPL2_Standby(SFD sfd);
Sint32 SFD_SetSpeed(SFD sfd, Sint32 speed);

/* sfd_trn.c */
Sint32 SFTRN_Init(SFTRN_TRIF_TBL *dst, SFTRN_TRIF_TBL *src);
Sint32 SFTRN_Finish(SFTRN_TRIF_TBL *tbl);
Sint32 SFTRN_InitHn(SFD sfd, SFD_TR *tr, SFD_CREPRM *prm, Sint32 x);
Sint32 SFTRN_CallTrSetup(SFD sfd, Sint32 fn);
Sint32 SFTRN_CallTrtTrif(SFD sfd, Sint32 strm, Sint32 fn, Sint32 a, Sint32 b);
void SFTRN_SetPrepFlg(SFD sfd, Sint32 strm, Sint32 flg);
Sint32 SFTRN_GetPrepFlg(SFD sfd, Sint32 strm);
void SFTRN_SetTermFlg(SFD sfd, Sint32 strm, Sint32 flg);
Sint32 SFTRN_GetTermFlg(SFD sfd, Sint32 strm);
Sint32 SFTRN_IsSetup(SFD sfd, Sint32 strm);

/* sfd_buf.c */
void SFBUF_Init(void *work);
void SFBUF_Finish(void *work);
Sint32 SFBUF_InitHn(SFD sfd, SFBUF_WORK *wk, SFD_CREPRM *prm);
void SFBUF_DestroySj(SFD sfd);
Sint32 SFBUF_SetSupplySj(SFD sfd, SFBUF_SUP *sup);
void SFBUF_SetUoch(SFD sfd, Sint32 n, Sint32 chno, SFUO_CH *ch);
void SFBUF_GetUoch(SFD sfd, Sint32 n, Sint32 chno, SFUO_CH *ch);
Sint32 SFBUF_RingGetWrite(SFD sfd, Sint32 n, SFBUF_RINF *inf);
Sint32 SFBUF_RingGetRead(SFD sfd, Sint32 n, SFBUF_RINF *inf);
Sint32 SFBUF_RingAddWrite(SFD sfd, Sint32 n, Sint32 nbyte,
                          Sint32 rsv); /* rsv: SFBUF_RINF.rsv[1] of the caller, unused */
Sint32 SFBUF_RingAddRead(SFD sfd, Sint32 n, Sint32 nbyte);
void SFBUF_RingGetDlm(SFD sfd, Sint32 n, Sint8 **pos, Sint8 **end);
void SFBUF_RingSetDlm(SFD sfd, Sint32 n, Sint8 *pos, Sint8 *end);
Sint32 SFBUF_GetRingBufSiz(SFD sfd, Sint32 n);
Sint32 SFBUF_GetRTot(SFD sfd, Sint32 n);
Sint32 SFBUF_GetWTot(SFD sfd, Sint32 n);
Sint32 SFBUF_RingGetSj(SFD sfd, Sint32 n, SJ *sj);
void SFBUF_AddRtotSj(SFD sfd, Sint32 n, Sint32 nbyte);
Sint32 SFBUF_VfrmGetRead(SFD sfd, Sint32 n, void **frm, Sint32 arg);
Sint32 SFBUF_VfrmAddRead(SFD sfd, Sint32 n, void *frm, Sint32 arg);
void SFBUF_SetPrepFlg(SFD sfd, Sint32 n, Sint32 flg);
Sint32 SFBUF_GetPrepFlg(SFD sfd, Sint32 n);
void SFBUF_SetTermFlg(SFD sfd, Sint32 n, Sint32 flg);
Sint32 SFBUF_GetTermFlg(SFD sfd, Sint32 n);
Sint32 SFBUF_RingGetDataSiz(SFD sfd, Sint32 n);
void SFBUF_GetFlowCnt(SJ sj, Sint32 *wcnt, Sint32 *rcnt);
Sint64 SFBUF_UpdateFlowCnt(Sint64 cnt, Uint32 pos);

/* sfd_hds.c */
void SFHDS_Init(void);
void SFHDS_Finish(void);
void SFHDS_InitFhd(SFHDS_FHD *fhd);
void SFHDS_FinishFhd(SFHDS_FHD *fhd);
Bool SFHDS_SetHdr(SFD sfd, Sint32 type, Uint8 *data, Sint32 size, Sint32 *result);
Bool SFHDS_IsSfdHeader(void *data, Sint32 size);
void SFHDS_ReprocessHdr(SFD sfd);
void SFHDS_ProcessHdr(SFHDS_FHD *fhd);
Sint32 SFHDS_GetMuxVerNum(SFD sfd);
Sint32 SFHDS_GetColType(SFD sfd);

/* sfd_mps.c */
Sint32 SFD_SetElementOutSj(SFD sfd, Sint32 stmid, SJ sj, void (*fn)(void *obj, Sint32 stmid),
                           void *obj);
Sint32 SFMPS_GetConcatCnt(SFD sfd);

/* sfd_mpv.c */
void SFD_SetMpvParaTbl(SFMPV_PARA *para, void **rfb, void **ta);
void SFD_CalcYccPlane(void *buf, Sint32 width, Sint32 height, MPV_RFB *rfb);
Sint32 SFD_SetMpvCond(SFD sfd, Sint32 id, Sint32 val);
Sint32 SFMPV_SaveCond(SFD sfd, void *buf, Uint32 size);
void SFMPV_RestoreCond(SFD sfd, void *buf, Sint32 n);
Sint32 SFD_SetPicUsrBuf(SFD sfd, Uint8 *buf, Sint32 num, Sint32 siz);

/* sfd_mpvf.c */
SFMPV_FRM *SFMPVF_SearchFrmObj(SFD sfd, SFD_VFRM_INF *inf);
SFMPV_FRM *SFMPVF_SearchFrmObjFromId(SFD sfd, Sint32 frmid);
SFD_VFRM *SFMPVF_SearchVfrmData(SFD sfd, SFMPV_FRM *frm);
void SFMPVF_TermDec(SFD sfd);
Sint32 SFMPVF_IsTermDec(SFD sfd);
void SFMPVF_SetGopStat(SFD sfd, Sint32 stat);
Sint32 SFMPVF_GetNumFrm(SFD sfd);
SFMPV_FRM *SFMPVF_AllocFrm(SFD sfd);
void SFMPVF_FreeFrm(SFMPV_FRM *frm);
void SFMPVF_StbyFrm(SFMPV_FRM *frm);
void SFMPVF_RefStbyFrm(SFMPV_FRM *frm);
void SFMPVF_EndDrawFrm(SFMPV_FRM *frm);
void SFMPVF_EndRefFrm(SFMPV_FRM *frm);
SFMPV_FRM *SFMPVF_HoldFrm(SFD sfd);
void SFD_GetNextPicUsr(SFD sfd, void **buf, Sint32 *len);
Sint32 SFD_GetNumRemainFrm(SFD sfd);
Bool SFD_IsNextFrmReady(SFD sfd);
Sint32 SFMPVF_GetNewFrmId(SFD sfd);

/* sfd_aoap.c */
void SFD_SetOutVol(SFD sfd, Sint32 vol);
Sint32 SFD_GetOutVol(SFD sfd);
void SFAOAP_SetSpeed(SFD sfd, Sint32 speed);

/* sfd_adxt.c */
extern Sint32 sfadxt_stat;
void SFD_SetAdxtPara(SFADXT_PARA *para);

/* sfd_pts.c */
void SFPTS_InitPtsQue(SFPTS_QUE *que);
Sint32 SFD_SetVideoPts(SFD sfd, void *buf, Sint32 size);
Sint32 SFPTS_WritePtsQue(SFD sfd, Sint32 strm, SFPTS_ENT *in, Sint32 *full);
Sint32 SFPTS_ReadPtsQue(SFD sfd, Sint32 strm, Uint32 pos, SFPTS_ENT *out);
Sint32 SFPTS_IsPtsQueFull(SFD sfd, Sint32 strm);

/* The analysis of a file for the creation of a handle. The game has no code of the file it is
 * in. */
void SFD_AnalyCreInf(Sint8 *buf, Sint32 bsize, SFD_CREINF *creinf);

/* sfd_con.c */
Sint32 SFD_SetConcatPlay(SFD sfd);
Sint32 SFCON_IsEndcodeSkip(SFD sfd);
Sint32 SFCON_IsSystemEndcodeSkip(SFD sfd);
Sint32 SFCON_IsVideoEndcodeSkip(SFD sfd);
void SFCON_UpdateConcatTime(SFD sfd, Sint32 t);
Sint32 SFCON_WriteTotSmplQue(SFD sfd, Sint32 val, Sint32 sfreq);
Sint32 SFCON_ReadTotSmplQue(SFD sfd, Sint32 *val, Sint32 *sfreq);

/* sfd_see.c */
void SFSEE_InitHn(SFSEE_HN *see);
Sint32 SFD_EntrySeek(SFD sfd, SFSEE_WORK *wk);
void SFSEE_FixAvPlay(SFD sfd, Sint32 vplay, Sint32 aplay);
void SFSEE_ExecServer(SFD sfd);
Sint32 SFD_SetFileSize(SFD sfd, Sint32 fsize);
Sint32 SFD_SetTotTime(SFD sfd, Sint32 tottime, Sint32 tunit);
Sint32 SFD_SetByteRate(SFD sfd, Sint32 rate);
Sint32 SFD_SetSeekPos(SFD sfd, Sint32 pos);

/* sfd_tim.c */
void SFTIM_Init(SFTIM_LIB *lib, Sint32 vrate);
void SFTIM_Finish(SFTIM_LIB *lib); /* empty; the library finish SFD_Finish calls it */
void SFTIM_InitHn(SFD sfd, SFTIM tim);
void SFTIM_InitTtu(SFTIM_TTU *ttu, Sint32 val);
void SFTIM_InitTcode(SFTIM_TC *tc);
void SFTIM_UpdateItime(SFTIM tim, Sint32 t);
Sint32 SFTIM_GetNextItime(SFTIM tim, Sint32 t);
void SFTIM_VbIn(void);
Bool SFTIM_IsStagnant(SFD sfd);
Sint32 SFTIM_GetAudioStartSample(SFTIM tim, Sint32 sfreq);
Sint32 SFTIM_GetVideoStartSample(SFTIM tim, Sint32 sfreq, Sint32 *ofstflg);
void SFTIM_SetStartTime(SFTIM tim, Sint32 smpl, Sint32 sfreq);
Sint32 SFTIM_GetTimeSub(SFD sfd, Sint32 *ncount, Sint32 *tscale);
Sint32 SFTIM_GetTime(SFD sfd, Sint32 *ncount, Sint32 *tscale);
Sint32 SFTIM_GetNowTime(SFD sfd, Sint32 *ncount, Sint32 *tscale);
Bool SFTIM_ChkRegularTime(SFD sfd, Sint32 *ncount, Sint32 *tscale);
Sint32 SFD_SetUsrIsSkipFn(SFD sfd, SFTIM_ISSKIPFN fn);
Sint32 SFD_CmpTime(Sint32 a, Sint32 aunit, Sint32 b, Sint32 bunit);
Sint32 SFD_SetUsrTimeFn(SFD sfd, SFTIM_FN fn);
Sint32 SFD_SetExtClockFn(SFD sfd, SFTIM_FN fn, Sint32 wrap, void *obj);
void SFTIM_SetTimeFn(SFD sfd, SFTIM_FN fn, Sint32 type);
void SFTIM_Tc2Time(SFTIM_TC *tc, Sint32 *ncount, Sint32 *tscale);
void SFTIM_Pause(SFD sfd, Sint32 sw);
void SFTIM_GetTimeOneFrmVideo(SFD sfd, Sint32 *ncount, Sint32 *tscale);
Sint32 SFD_GetFps(SFD sfd, Sint32 *fps);
Bool SFTIM_IsGetFrmTime(SFD sfd, SFD_VFRM_INF *inf);
Bool SFTIM_IsGetFrmTimeTunit(SFD sfd, Sint32 ftime, Sint32 tunit);
void SFTIM_IsExecTime(SFD sfd, Sint32 ftime, Sint32 tunit, Bool *isexec, Sint32 adj);
Bool SFTIM_IsVideoTerm(SFD sfd);
void SFTIM_SetSpeed(SFD sfd, Sint32 speed);
Sint32 SFTIM_GetSpeed(SFD sfd);

/* sfd_tmr.c */
/* The clock for measurements (the time base, the last handle's external clock, or the vsync count)
 * and its units per second. */
Sint64 SFTMR_GetTmr(void);
Sint64 SFTMR_GetTmrUnit(void);
void SFTMR_InitTsum(SFTMR_TSUM *ts);
void SFTMR_AddTsum(SFTMR_TSUM *ts, Sint64 t);

#ifdef __cplusplus
}
#endif

#endif
