#ifndef CRI_CRIMWSFD_H
#define CRI_CRIMWSFD_H

/* CRI Sofdec MW player, the interface for a game. The names and the constants are those of CRI's
 * header; only what this version of the library has is here. What the player shares between its own
 * files is in CRI/mwsfd.h. */
#include "CRI/cri_xpt.h"
#include "CRI/sj.h"
#include "layout_check.h"

#ifdef __cplusplus
extern "C" {
#endif

/* file types */
#define MWSFD_FTYPE_NON 0
#define MWSFD_FTYPE_SFD 1      /* Sofdec stream */
#define MWSFD_FTYPE_MPV 2      /* MPEG video alone */
#define MWSFD_FTYPE_VONLYSFD 3 /* Sofdec stream without sound */

/* composition modes: where the converted picture gets its alpha from. The converter takes the same
 * values (SFX_COMPO_*). */
#define MWSFD_COMPO_AUTO 0        /* the one that the stream's header gives */
#define MWSFD_COMPO_OPAQ 0x11     /* opaque */
#define MWSFD_COMPO_ALPHFULL 0x21 /* a full alpha channel, in the lower half of the picture */
#define MWSFD_COMPO_ALPHLUMI 0x31 /* alpha from the luminance */
#define MWSFD_COMPO_ALPH3 0x41    /* three alpha values */
#define MWSFD_COMPO_Z 0x101       /* a picture with depths */

/* states of a player */
typedef enum {
    MWSFD_STAT_STOP = 0,
    MWSFD_STAT_PREP = 1,
    MWSFD_STAT_PLAYING = 2,
    MWSFD_STAT_PLAYEND = 3,
    MWSFD_STAT_ERROR = 4,
    MWSFD_STAT_END
} MwsfdStat;

/* the server that decodes */
typedef enum {
    MWSFD_DEC_SVR_IDLE = 0, /* the idle server, in the time that the main thread leaves */
    MWSFD_DEC_SVR_MAIN = 1, /* the main server */
    MWSFD_DEC_SVR_END
} MwsfdDecSvr;

/* format of a frame buffer: macroblocks (MB) or planes (PLN) */
typedef enum {
    MWSFD_BUFFMT_DEFAULT = 0,
    MWSFD_BUFFMT_MB_YCC420 = 1,
    MWSFD_BUFFMT_MB_ARGB8888 = 2,
    MWSFD_BUFFMT_PLN_YCC420 = 3,
    MWSFD_BUFFMT_END
} MwsfdBufFmt;

/* picture types */
typedef enum {
    MWSFD_PTYPE_I = 1,
    MWSFD_PTYPE_P = 2,
    MWSFD_PTYPE_B = 3,
    MWSFD_PTYPE_D = 4,
    MWSFD_PTYPE_END
} MwsfdPtype;

/* what mwPlyGetCurFrm does with late frames */
typedef enum {
    MWSFD_FRMSYNC_TIME = 0, /* skips them to keep up with the time */
    MWSFD_FRMSYNC_NONE = 1, /* hands out every frame */
    MWSFD_FRMSYNC_END
} MwsfdFrmSync;

/* how a frame has to be shown */
typedef enum {
    MWSFD_FRMTYPE_UNKNOWN = 0,
    MWSFD_FRMTYPE_PROGRESSIVE = 1,
    MWSFD_FRMTYPE_INTERLACE = 2, /* as two fields */
    MWSFD_FRMTYPE_END
} MwsfdFrmType;

/* the video codec that a frame comes from */
typedef enum {
    MWSFD_VIDEOCODEC_UNKNOWN = 0,
    MWSFD_VIDEOCODEC_M1V = 1, /* MPEG-1 */
    MWSFD_VIDEOCODEC_M2V = 2, /* MPEG-2 */
    MWSFD_VIDEOCODEC_END
} MwsfdVideoCodec;

/* The player's handle. The functions that take it convert it to a MWPLY_OBJ * in a local when they,
 * or an internal function that they call, need the members. */
typedef void *MWPLY;

/* Parameters of mwPlyInitSfdFx. */
typedef struct {
    /* 0x00 */ Float32 vhz;         /* refresh rate in Hz */
    /* 0x04 */ Sint32 disp_cycle;   /* vsyncs from one picture to the next */
    /* 0x08 */ Sint32 disp_latency; /* delay of a picture, in units of disp_cycle */
    /* 0x0C */ MwsfdDecSvr dec_svr;
    /* 0x10 */ Sint32 rsv[4]; /* reserved, 0 */
} MwsfdInitPrm;
CHECK_SIZEOF(MwsfdInitPrm, 0x20);

/* What mwPlyCreateSofdec gets; the handle keeps a copy. The input buffer holds a second of data at
 * max_bps for each of the max_stm streams. */
typedef struct {
    /* 0x00 */ Sint32 ftype;     /* MWSFD_FTYPE_* */
    /* 0x04 */ Sint32 max_bps;   /* maximum bit rate */
    /* 0x08 */ Sint32 max_width; /* maximum picture size */
    /* 0x0C */ Sint32 max_height;
    /* 0x10 */ Sint32 nfrm_pool_wk; /* frame pool: decoded frame buffers, at most 14 */
    /* 0x14 */ Sint32 max_stm;      /* streams that are read at the same time; 0 counts as 1 */
    /* 0x18 */ Sint8 *work;         /* work area for the component buffers */
    /* 0x1C */ Sint32 wksize;
    /* 0x20 */ Sint32 compo_mode;  /* MWSFD_COMPO_* */
    /* 0x24 */ MwsfdBufFmt buffmt; /* format of the decoded frames */
    /* 0x28 */ Sint32 rsv[2];      /* reserved, 0 */
} MwsfdCrePrm;
CHECK_SIZEOF(MwsfdCrePrm, 0x30);

/* attributes of an MPEG-1 or MPEG-2 picture, under the names of the syntax elements */
typedef struct {
    /* 0x00 */ Sint64 pts;               /* time stamp of the picture */
    /* 0x08 */ Sint32 picture_structure; /* MPV_PSTRUCT_* */
    /* 0x0C */ Sint32 chroma_format;     /* 1: 4:2:0, 2: 4:2:2, 3: 4:4:4 */
    /* 0x10 */ Sint32 bit_rate;          /* in units of 400 bits per second */
    /* 0x14 */ Sint32 vbv_buffer_size;   /* in units of 2048 bytes */
    /* 0x18 */ Sint16 display_horizontal_size;
    /* 0x1A */ Sint16 display_vertical_size;
    /* 0x1C */ Sint8 progressive_frame;
    /* 0x1D */ Sint8 top_field_first;
    /* 0x1E */ Sint8 repeat_first_field;
    /* 0x1F */ Sint8 aspect_ratio_information;
    /* 0x20 */ Sint8 constrained_parameters_flag;
    /* 0x21 */ Sint8 frame_rate_extension_n;
    /* 0x22 */ Sint8 frame_rate_extension_d;
    /* 0x23 */ Uint8 profile_and_level_indication;
    /* 0x24 */ Sint8 progressive_sequence;
    /* 0x25 */ Sint8 low_delay;
    /* 0x26 */ Sint8 video_format;
    /* 0x27 */ Sint8 colour_description;
    /* 0x28 */ Uint8 colour_primaries;
    /* 0x29 */ Uint8 transfer_characteristics;
    /* 0x2A */ Uint8 matrix_coefficients;
} MwsfdFrmM2v;
CHECK_SIZEOF(MwsfdFrmM2v, 0x30);

typedef struct {
    /* 0x00 */ MwsfdVideoCodec videocodec;
    /* 0x08 */ union {
        MwsfdFrmM2v frmm2v;
    } u;
} MwsfdFrmCodec;
CHECK_SIZEOF(MwsfdFrmCodec, 0x38);

/* The decoded frame that mwPlyGetCurFrm hands to the application, converted from the decoder's
 * SFD_VFRM_INF by mwl_convFrmInfFromSFD. */
typedef struct {
    /* 0x00 */ Uint8 *bufadr;
    /* 0x04 */ Sint32 frmid; /* fno; from mwPlyGetFrm the id for mwPlyRelFrm */
    /* 0x08 */ MwsfdBufFmt buffmt;
    /* 0x0C */ Sint32 width;
    /* 0x10 */ Sint32 height;
    /* 0x14 */ Sint32 x_mb; /* size in macroblocks */
    /* 0x18 */ Sint32 y_mb;
    /* 0x1C */ MwsfdPtype ptype;
    /* 0x20 */ Sint32 fps;  /* the stream's frame rate x1000 */
    /* 0x24 */ Sint32 fno;  /* time in frame periods */
    /* 0x28 */ Sint32 time; /* time to show it, in units of 1 / tunit seconds */
    /* 0x2C */ Sint32 tunit;
    /* 0x30 */ Sint32 concat_cnt;    /* files finished before its own in concatenated play; selects
                                      * the Sofdec header (MWPLY_OBJ.sfh_cur) */
    /* 0x34 */ Sint32 fno_per_file;  /* time_per_file in frame periods */
    /* 0x38 */ Sint32 time_per_file; /* time since the start of its file */
    /* 0x3C */ Sint32 errcnt;        /* errors in it and in the pictures that it refers to */
    /* 0x40 */ Sint32 rcvcnt;        /* how often the decoder went on after an error */
    /* 0x44 */ void *usrdatptr; /* the picture's user data behind the start code, NULL for none */
    /* 0x48 */ Sint32 usrdatsize;
    /* 0x4C */ MwsfdFrmType frmtype;
    /* 0x50 */ MwsfdFrmCodec frmcodec;
    /* 0x88 */ void *sud_ptr; /* the SUD data in the user data (CRI/sud.h) */
    /* 0x8C */ Sint32 sud_size;
} MwsfdFrmObj;
CHECK_SIZEOF(MwsfdFrmObj, 0x90);

/* What mwPlyGetHdrInf tells about a movie from the first blocks of its file. */
typedef struct {
    /* 0x00 */ Sint32 playable; /* the player can play it */
    /* 0x04 */ Sint32 ftype;    /* MWSFD_FTYPE_* */
    /* 0x08 */ Sint32 width;
    /* 0x0C */ Sint32 height;
    /* 0x10 */ Sint32 fps;          /* frame rate x1000 */
    /* 0x14 */ Sint32 frmnum;       /* number of frames, -1 when unknown */
    /* 0x18 */ Sint32 fxtype;       /* SFX_COMPO_*, -1 when unknown */
    /* 0x1C */ Sint32 num_video_ch; /* number of video streams, -1 when unknown */
    /* 0x20 */ Sint32 num_audio_ch; /* number of audio streams, -1 when unknown */
    /* 0x24 */ Sint32 a_sfreq;      /* sampling rate of the audio, 0 for a movie without sound */
    /* 0x28 */ Sint32 a_nch;        /* number of audio channels */
} MwsfdHdrInf;
CHECK_SIZEOF(MwsfdHdrInf, 0x2C);

/* Addresses and widths in bytes of the planes in a planar YCC 4:2:0 frame buffer. */
typedef struct {
    /* 0x00 */ Uint8 *y_ptr;
    /* 0x04 */ Uint8 *cb_ptr;
    /* 0x08 */ Uint8 *cr_ptr;
    /* 0x0C */ Sint32 y_width;
    /* 0x10 */ Sint32 cb_width;
    /* 0x14 */ Sint32 cr_width;
} MwsfdYccPlane;
CHECK_SIZEOF(MwsfdYccPlane, 0x18);

/* the library; mwPlySwitchToIdle runs the decoder in the time that is left */
void mwPlyInitSfdFx(MwsfdInitPrm *iprm);
void mwPlyFinishSfdFx(void);
void mwPlySwitchToIdle(void);

/* a player */
Sint32 mwPlyCalcWorkCprmSfd(MwsfdCrePrm *cprm);
MWPLY mwPlyCreateSofdec(MwsfdCrePrm *cprm);
void mwPlyDestroy(MWPLY mwply);
MwsfdStat mwPlyGetStat(MWPLY mwply);
Bool mwPlyExecSvrHndl(MWPLY mwply);
void *mwPlyGetSfdHn(MWPLY mwply);

/* settings for the players that are created from now on: the size of a pack in their files, and
 * buffers of the caller for their frames, the two reference frames first */
void mwPlySetPackSize(Sint32 packsize);
void mwPlySetDecodeOutBuf(Sint32 bufnum, Sint32 bufsize, Uint8 **bufptr);

/* playing a file, a part of one, a file of an AFS archive, a stream joint or memory */
void mwPlyStartFname(MWPLY mwply, const Char8 *fname);
void mwPlyStartFnameRange(MWPLY mwply, const Char8 *fname, Sint32 offset_sct, Sint32 range_sct);
void mwPlyStartAfs(MWPLY mwply, Sint32 patid, Sint32 fid);
void mwPlyStartSj(MWPLY mwply, SJ sji);
void mwPlyStartMem(MWPLY mwply, void *addr, Sint32 len);
void mwPlyStop(MWPLY mwply);
void mwPlyPause(MWPLY mwply, Sint32 sw);
Bool mwPlyIsPause(MWPLY mwply);
SJ mwPlyGetInputSj(MWPLY mwply);

/* the frames: the current one, or any number at a time with an id for each */
void mwPlyGetCurFrm(MWPLY mwply, MwsfdFrmObj *frm);
void mwPlyRelCurFrm(MWPLY mwply);
Bool mwPlyGetFrm(MWPLY mwply, Sint32 *frmid, MwsfdFrmObj *frm);
void mwPlyRelFrm(MWPLY mwply, Sint32 frmid);
Bool mwPlyIsNextFrmReady(MWPLY mwply);
Sint32 mwPlyGetNumRemainFrm(MWPLY mwply);
Sint32 mwPlyGetNumSkipDisp(MWPLY mwply);
void mwPlySetFrmSync(MWPLY mwply, MwsfdFrmSync frmsync);
MwsfdFrmSync mwPlyGetFrmSync(MWPLY mwply);
void mwPlySetEmptyBpicSkip(MWPLY mwply, Bool sw);
void mwPlyCalcYccPlane(Uint8 *bufptr, Sint32 width, Sint32 height, MwsfdYccPlane *ycc);

/* the user data of the pictures */
void mwPlyAttachPicUsrBuf(MWPLY mwply, void *bufptr, Sint32 bufsize, Sint32 size1pic);
void mwPlyGetNextPicUsr(MWPLY mwply, void **usrdatptr, Sint32 *usrdatsize);

/* the volume in units of 0.1 dB, 0 or less */
void mwPlySetOutVol(MWPLY mwply, Sint32 vol);
Sint32 mwPlyGetOutVol(MWPLY mwply);

/* the header of a file */
void mwPlyGetHdrInf(Sint8 *buf, Sint32 bsize, MwsfdHdrInf *hdrinf);
Sint32 mwPlyGetFxType(MWPLY mwply);

/* the conversion of a frame; the pitch of the output is in bytes */
void mwPlyFxCnvFrmARGB8888(MWPLY mwply, MwsfdFrmObj *frm, Uint8 *out);
void mwPlyFxCnvFrmZ16(MWPLY mwply, MwsfdFrmObj *frm, Uint8 *zout);
void mwPlyFxCnvFrmZ32(MWPLY mwply, MwsfdFrmObj *frm, Uint8 *zout);
void mwPlyFxSetCompoMode(MWPLY mwply, Sint32 mode);
Sint32 mwPlyFxGetCompoMode(MWPLY mwply);
void mwPlyFxSetOutBufSize(MWPLY mwply, Sint32 width, Sint32 height);
void mwPlyFxGetOutBufSize(MWPLY mwply, Sint32 *width, Sint32 *height);
void mwPlyFxSetOutBufPitchHeight(MWPLY mwply, Sint32 pitch, Sint32 height);
void mwPlyFxGetOutBufPitchHeight(MWPLY mwply, Sint32 *pitch, Sint32 *height);
void mwPlySetCnvBottomUp(MWPLY mwply, Bool sw);
Bool mwPlyGetCnvBottomUp(MWPLY mwply);
void mwPlySetCnvFrmWorkBuffer(MWPLY mwply, Uint8 *workbuf, Sint32 worksize);

#ifdef __cplusplus
}
#endif

#endif
