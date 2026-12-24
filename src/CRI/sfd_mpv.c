/* CRI Sofdec (sfd_mpv.c): the driver for the video (SFD_tr_vd_mpv). It gives the stream from buffer
 * 1 to MPV and puts the pictures into the pool of frames (sfd_mpvf.c), from which the video output
 * takes them.
 *
 * Inferred are the names of sfmpv_UpdateFlowCnt (the one that the decompilation of Mortal Kombat:
 * Deception uses), sfmpv_SetPicUsrBuf, sfmpv_DecodeHdrDat, sfmpv_IsOutputDone, sfmpv_UpdateFrmTtu,
 * sfmpv_SetFrmTtu, sfmpv_GetRefCnt and sfmpv_StopMpv. Some functions of the PlayStation 2 release
 * have steps that are not in this version (PS2 0x1ADA58, 0x1B0208, 0x1B02B0). */
/* <math.h> is not used, but the original must have included it: its sqrtf has two weak constants,
 * and with these at the start of .rodata the compiler addresses each table of sfmpv_Pts2Tc on its
 * own instead of all three from one base. */
#include <math.h>
#include <stddef.h>
#include <string.h>

#include "CRI/mpv.h"
#include "CRI/sfd.h"
#include "CRI/uty.h"

#define SFMPV_WK(sfd) ((SFMPV_WORK *)(sfd)->tr[SFMPV_TR].hn)

#define SFMPV_MAX(a, b) ((a) > (b) ? (a) : (b))
#define SFMPV_MIN(a, b) ((a) < (b) ? (a) : (b))

/* Places the three planes of a frame buffer: luma (pln[2]) first, then the two chroma planes
 * (pln[0] and pln[1]). A macro, as the PlayStation 2 release has this code (with pitches rounded to
 * 64 bytes) written out without a call in SFD_CalcYccPlane (0x1AC2C8), sfmpv_SetFrmPara (0x1AFD60)
 * and a function this build lacks (0x1AC228). */
#define SFMPV_CALC_YCC_PLANE(buf, width, height, rfb)                                              \
    do {                                                                                           \
        (rfb)->ypitch = SFMPV_YPITCH(width);                                                       \
        (rfb)->cpitch = SFMPV_CPITCH(width);                                                       \
        (rfb)->pln[2] = (buf);                                                                     \
        (rfb)->pln[0] = (rfb)->pln[2] + SFMPV_ALIGN_MB(height) * SFMPV_YPITCH(width);              \
        (rfb)->pln[1] = (rfb)->pln[0] + SFMPV_ALIGN_MB(height) / 2 * SFMPV_CPITCH(width);          \
    } while (0)

/* application callbacks held in the conditions: the check of a sequence header (picture size;
 * nonzero rejects it) and the receiver of the header bytes */
typedef Sint32 (*SFMPV_SIZECB)(void *obj, Sint32 width, Sint32 height);
typedef void (*SFMPV_HDRCB)(void *obj, Sint8 *data, Sint32 size);

/* MPV conditions SFMPV_SaveCond saves at most */
#define SFMPV_COND_NUM 16

/* error codes */
#define SFMPV_ERR_INIT 0xFF000F01
#define SFMPV_ERR_DECODE 0xFF000F06 /* MPV_DecodeFrmSj failed */
#define SFMPV_ERR_CREATE 0xFF000F0A
#define SFMPV_ERR_SETERRFN 0xFF000F0B
#define SFMPV_ERR_DESTROY 0xFF000F0C
#define SFMPV_ERR_NOTSUPPORTED 0xFF000F0D
#define SFMPV_ERR_FRM_UNUSED 0xFF000F0E      /* the frame information was not handed out */
#define SFMPV_ERR_FRM_NOT_CURRENT 0xFF000F0F /* not the frame handed out last */
#define SFMPV_ERR_SETCOND 0xFF000F12
#define SFMPV_ERR_INIT_FF05 0xFF000F13 /* MPV_Init returned 0xFF03FF05 */
#define SFMPV_ERR_PARA 0xFF000F15
#define SFMPV_ERR_PICATR 0xFF000F1B
#define SFMPV_ERR_PICUSR 0xFF000F1D
#define SFMPV_ERR_FRM_ID 0xFF000F1F      /* no frame has this id (released twice) */
#define SFMPV_ERR_PICATR_DEC 0xFF000F04  /* MPV_DecodePicAtrSj failed */
#define SFMPV_ERR_PICATR_GET 0xFF000F05  /* MPV_GetPicAtr failed */
#define SFMPV_ERR_SKIP 0xFF000F07        /* MPV_SkipFrmSj failed */
#define SFMPV_ERR_BITRATE 0xFF000F16     /* MPV_GetBitRate failed */
#define SFMPV_ERR_FRMSIZE 0xFF000F17     /* the frame buffers do not hold the picture size */
#define SFMPV_ERR_PICATR_SIZE 0xFF000F19 /* MPV_PICATR is not 0x80 bytes */
#define SFMPV_ERR_VHDR_SIZE 0xFF000F1A   /* the video header analysis is too large */
#define SFMPV_ERR_RING_FULL 0xFF000F1C   /* the input ring is too full for another unit */
#define SFMPV_ERR_INT_SIZE 0xFF000F1E    /* Sint32 is not 4 bytes */
/* start code classes that begin a unit of the driver: the first slice and the picture bounds */
#define SFMPV_DLM_UNIT (MPV_DLM_PIC_BOUND | MPV_DLM_SLICE1)
/* PTS clock (90 kHz) ticks in a thousand seconds, for the frame rates of SFTIM_prate, which are in
 * frames per thousand seconds */
#define SFMPV_PTS_TICKS_PER_KSEC 90000000
/* bit_rate field of the sequence header for a variable bit rate stream */
#define SFMPV_BITRATE_VARIABLE 0x3FFFF
#define SFD_ERR_SETPICUSR 0xFF000185
#define SFD_ERR_SETMPVCOND 0xFF000181

static Uint8 sfmpv_work[0x12024]; /* MPV library work */
/* Decoder resources the application supplies before the handle exists (sfmpv_para to
 * sfmpv_picusr_buf1siz: the parameters, the frame buffers, the picture user data area);
 * SFMPV_Destroy saves them from the work and SFMPV_Create restores them, so a handle re-created
 * by the player reset keeps its memory. */
static SFMPV_PARA sfmpv_para;
static void *sfmpv_rfb_adr_tbl[2];
static void *sfmpv_ta_adr_tbl[SFMPV_FRM_NUM];
static void *sfmpv_picusr_pbuf;
static Sint32 sfmpv_picusr_bufnum;
static Sint32 sfmpv_picusr_buf1siz;

Sint32 sfmpv_discard_wsiz; /* use unknown: the written functions only clear it */

static Sint32 SFMPV_Init(void);
static Sint32 SFMPV_Finish(void);
static Sint32 SFMPV_ExecServer(SFD sfd);
static Sint32 SFMPV_Create(SFD sfd);
static Sint32 SFMPV_Destroy(SFD sfd);
static Sint32 SFMPV_Standby(SFD sfd);
static Sint32 SFMPV_Start(SFD sfd);
static Sint32 SFMPV_Stop(SFD sfd);
static Sint32 SFMPV_Pause(SFD sfd);
static Sint32 SFMPV_GetWrite(SFD sfd);
static Sint32 SFMPV_AddWrite(SFD sfd);
/* Slots 0xB and 0xC: SFBUF_VfrmGetRead and SFBUF_VfrmAddRead pass the frame information and their
 * argument. When frames are handed out with an id (SFD_FRMACCESS_ID), GetRead returns the id
 * through it and AddRead receives that id. */
static Sint32 SFMPV_GetRead(SFD sfd, SFD_VFRM_INF **inf, Sint32 *id);
static Sint32 SFMPV_AddRead(SFD sfd, SFD_VFRM_INF *inf, Sint32 id);
static Sint32 SFMPV_Seek(SFD sfd);

static Sint32 sfmpv_SetPicUsrBuf(SFD sfd, void *buf, Sint32 num, Sint32 siz);
static Sint32 sfmpv_ChkFatal(void);
static Sint32 sfmpv_ExecServerSub(SFD sfd);
static void sfmpv_SetCondY16(SFD sfd);
static void sfmpv_DecodeHdrDat(SFD sfd);
static Bool sfmpv_GetTermDst(SFD sfd);
static void sfmpv_ChkPrepFlg(SFD sfd);
static Bool sfmpv_IsPrepEnd(SFD sfd);
static Bool sfmpv_IsPrepFrmEnough(SFD sfd);
static Bool sfmpv_IsVbvEnough(SFD sfd);
static void sfmpv_FixedStartTtu(SFD sfd);
static void sfmpv_ChkTermFlg(SFD sfd);
static Bool sfmpv_IsOutputDone(SFD sfd, Sint32 nfrm);
static void sfmpv_SetTermDst(SFD sfd, Bool flag);
static Sint32 sfmpv_DecodeSomePic(SFD sfd);
static Sint32 sfmpv_GetActiveSize(SFD sfd, Sint32 *size, Sint32 *cls, Sint32 *partial);
static Bool sfmpv_NeedSafeDlmRefresh(SFBUF_RINF *inf, Sint32 head_cls, Sint8 *delim);
static Sint32 sfmpv_CalcDistance(SFBUF_RINF *inf, Sint8 *p);
static Sint32 sfmpv_CheckViBufSiz(SFD sfd);
static Sint8 *sfmpv_SearchDelim(SFBUF_RINF *inf, Sint32 mask, Sint32 *cls);
static Sint8 *sfmpv_BsearchDelim(SFBUF_RINF *inf, Sint32 mask, Sint32 *cls);
static Sint32 sfmpv_DecodeOneUnit(SFD sfd, Sint32 size, Sint32 mask, Sint32 partial, Sint32 *more);
static void sfmpv_PeekChnk(SFD sfd, SJCK *ck);
static void sfmpv_FixedForSeek(SFD sfd);
static Sint32 sfmpv_Concat(SFD sfd, SJ sj);
static Sint32 sfmpv_ConcatSub(SFD sfd);
static Sint32 sfmpv_CalcVideoTotTime(SFD sfd);
static Sint32 sfmpv_CalcAudioTotTime(SFD sfd);
static void sfmpv_DiscardSec(SFD sfd, SJ sj);
static void sfmpv_AddRtotSj(SFD sfd, Sint32 nbyte);
static Bool sfmpv_IsTerm(SFD sfd, Sint32 size, Sint32 mask);
static Bool sfmpv_GetTermSrc(SFD sfd);
static Sint32 sfmpv_DecodePicAtr(SFD sfd, SJCK *ck, SJ sj, Sint32 mask, Sint32 *result);
static void sfmpv_ReadPtsQue(SFD sfd, MPV_PICATR *picatr, Sint8 *p, Sint64 *pts, Sint64 *rawpts,
                             Sint32 newgop);
static Sint64 sfmpv_ComplementPts(SFTIM_WORK *tim, SFMPV_PTSWK *ptswk, MPV_PICATR *picatr,
                                  SFPTS_ENT *ent, Sint32 newgop, Sint64 *rawpts);
static Sint64 sfmpv_Nfrm2Pts(Sint32 n, Sint32 rate);
static void sfmpv_CalcRepeatField(SFD sfd, MPV_PICATR *picatr, Sint32 newgop);
static void sfmpv_UpdateFrmTtu(SFD sfd, SFMPV_FRM *frm);
static void sfmpv_ReformTc(SFD sfd, MPV_PICATR *picatr, Sint64 pts, Sint32 newgop);
static Bool sfmpv_DetectTcErr(SFD sfd, MPV_PICATR *picatr);
static void sfmpv_DoReformTc(SFD sfd, MPV_PICATR *picatr, Sint64 pts, Sint32 newgop);
static void sfmpv_Pts2Tc(Sint64 pts, Sint32 type, Sint32 drop, Sint32 tmpref, SFTIM_TC *tc);
static void sfmpv_NextTc(SFTIM_TC *src, SFTIM_TC *dst);
static void sfmpv_SetHeadTtu(SFD sfd, MPV_PICATR *picatr);
static void sfmpv_SetDecTtu(SFD sfd, MPV_PICATR *picatr);
static void sfmpv_ReadTcode(MPV_PICATR *picatr, SFTIM_TC *tc);
static Sint32 sfmpv_FirstPicAtr(SFD sfd, MPV mpv, MPV_PICATR *picatr, SJCK *ck);
static void sfmpv_SetMpvHd(SFD sfd, Sint32 bitrate, SJCK *ck);
static void sfmpv_SetMvInf(SFD_MVINF *vid, Sint32 bitrate, MPV_PICATR *picatr, Sint32 bufsiz);
static Sint32 sfmpv_ChkBufSiz(SFD sfd, SFD_MVINF *vid);
static Bool sfmpv_IsSkip(SFD sfd, SJCK *ck);
static Bool sfmpv_IsDefect(SFD sfd, Sint32 pic_type);
static void sfmpv_UpdateDefect(SFD sfd, MPV_PICATR *picatr, Bool skip);
static Bool sfmpv_IsSeekSkip(SFD sfd);
static Bool sfmpv_IsPtypeSkip(SFD sfd, Sint32 pic_type);
static Bool sfmpv_IsEmptyBpic(SFD sfd, Sint32 pic_type, SJCK *ck);
static Bool sfmpv_IsLate(SFD sfd, Sint32 pic_type);
static void sfmpv_GetDtime(SFD sfd, Sint32 pic_type, Sint32 *num, Sint32 *den);
static Sint32 sfmpv_SkipFrm(SFD sfd, SJ sj);
static void sfmpv_SetSkipTtu(SFD sfd);
static Sint32 sfmpv_DecodeFrm(SFD sfd, SJ sj);
static Sint32 sfmpv_SetFrmPara(SFD sfd, MPV_PICATR *picatr, MPV_FRM *para, SFMPV_FRM **frm);
static void sfmpv_GetRefCnt(SFD sfd, SFMPV_WORK *wk, Sint32 *errcnt, Sint32 *rcvcnt);
static void sfmpv_SetStartTtu(SFD sfd);
static void sfmpv_SetFrmTtu(SFD sfd, SFMPV_FRM *frm);
static void sfmpv_SetFrmTime(SFD sfd, SFMPV_FRM *frm);
static void sfmpv_CopyPicUsrInf(SFMPV_PICUSR *dst, SFMPV_PICUSR *src);
static Sint32 sfmpv_GoDdelim(SFD sfd, SJ sj, Sint32 mask);
static void sfmpv_RingAddRead(SFD sfd, Sint32 nbyte);
static void sfmpv_UpdateFlowCnt(SFD sfd);
static Sint32 sfmpv_InitInf(SFD sfd, SFMPV_WORK *wk);
static Sint32 sfmpv_CheckMpvPara(void);
static void sfmpv_InitFrmObj(SFMPV_FRM *frm, void **buf, Sint32 n);
static void sfmpv_InitPicAtr(MPV_PICATR *picatr);
static void sfmpv_InitPicUsr(SFMPV_PICUSRINF *pu);
static void sfmpv_ErrFn(void *obj, Sint32 code);
static Sint32 sfmpv_DestroySub(MPV hn);
static Sint32 sfmpv_StopMpv(SFD sfd);
static void sfmpv_SetFrmInf(SFD sfd, SFMPV_FRM *frm, SFD_VFRM_INF **out);
static Sint32 sfmpv_AddReadSub(SFD sfd, SFD_VFRM_INF *inf, Sint32 id);
static SFD_VFRM *sfmpv_GetVfrmDataFromFrmInf(SFD sfd, SFD_VFRM_INF *inf);
static Sint32 sfmpv_ReprocessShc(SFD sfd, SFMPV_WORK *wk, Bool *analysed);
static SFSEE_VHDR *sfmpv_GetHd(SFD sfd);

const SFD_TR_IF SFD_tr_vd_mpv = {{
    SFMPV_Init,
    SFMPV_Finish,
    SFMPV_ExecServer,
    SFMPV_Create,
    SFMPV_Destroy,
    SFMPV_Standby,
    SFMPV_Start,
    SFMPV_Stop,
    SFMPV_Pause,
    SFMPV_GetWrite,
    SFMPV_AddWrite,
    SFMPV_GetRead,
    SFMPV_AddRead,
    SFMPV_Seek,
}};

/* Rounded frame rate for each MPEG frame_rate_code (1 23.976 ... 8 60 Hz; inferred from the
 * values), the frames per second of sfmpv_Pts2Tc, sfmpv_DoReformTc and sfmpv_Concat. (sic) The code
 * is a 4-bit field of the stream and is not checked against the 9 entries, neither for this table
 * nor for SFTIM_prate in sfmpv_ComplementPts and sfmpv_Pts2Tc. */
static const Sint32 sfmpv_fps_round[9] = {0, 24, 24, 25, 30, 30, 50, 60, 60};
/* Drop-frame time code constants for 29.97 and 59.94 Hz, as sfmpv_Pts2Tc uses them: frames per
 * hour, per ten minutes, in the first minute of the ten and in each of the other nine, then the
 * frames of the first second of those nine minutes that are counted (the others are dropped), the
 * nominal frames per second, the minutes per ten and the frames dropped at the start of a
 * minute. */
static const Sint32 sfmpv_conv_29_97[8] = {107892, 17982, 1800, 1798, 28, 30, 10, 2};
static const Sint32 sfmpv_conv_59_94[8] = {215784, 35964, 3600, 3596, 56, 60, 10, 4};

/* Saves the decoder parameters and the buffers for the reference frames (rfb) and the decoded
 * frames (ta) the application supplies, each aligned up to 32 bytes; SFMPV_Create picks them up. */
void SFD_SetMpvParaTbl(SFMPV_PARA *para, void **rfb, void **ta) {
    Sint32 i;

    sfmpv_para = *para;
    sfmpv_para.rfb_base = NULL;
    sfmpv_para.ta_base = NULL;
    sfmpv_rfb_adr_tbl[0] = (void *)(((Uint32)rfb[0] + 31) & ~31);
    sfmpv_rfb_adr_tbl[1] = (void *)(((Uint32)rfb[1] + 31) & ~31);
    for (i = 0; i < SFMPV_FRM_NUM; i++) {
        if (i < para->nfrm) {
            sfmpv_ta_adr_tbl[i] = (void *)(((Uint32)ta[i] + 31) & ~31);
        } else {
            sfmpv_ta_adr_tbl[i] = NULL;
        }
    }
}

/* Lays out a frame buffer at buf as the decoder wants it: the luma plane of the picture size
 * rounded up to whole macroblocks, then the two chroma planes at half width and height. The rows
 * are padded to 32 bytes. */
void SFD_CalcYccPlane(void *buf, Sint32 width, Sint32 height, MPV_RFB *rfb) {
    SFMPV_CALC_YCC_PLANE(buf, width, height, rfb);
}

/* Sets a condition of the decoder; with sfd 0, MPV_SetCond sets it as the library default and in
 * every ready MPV handle. */
Sint32 SFD_SetMpvCond(SFD sfd, Sint32 id, Sint32 val) {
    MPV hn;

    if (sfd == NULL) {
        hn = NULL;
    } else {
        if (SFLIB_CheckHn(sfd) != 0) {
            return SFLIB_SetErr(NULL, SFD_ERR_SETMPVCOND);
        }
        hn = SFMPV_WK(sfd)->mpv;
    }
    if (id == MPV_COND_ADJUST_Y16) {
        val = 0;
    }
    if (MPV_SetCond(hn, id, val) != 0) {
        return SFLIB_SetErr(sfd, SFMPV_ERR_SETCOND);
    }
    return 0;
}

/* Saves the MPV conditions (at most 16, as many as fit in size bytes); returns how many. */
Sint32 SFMPV_SaveCond(SFD sfd, void *buf, Uint32 size) {
    MPV hn = SFMPV_WK(sfd)->mpv;
    Sint32 *cond = buf;
    Sint32 i;
    Sint32 n;

    if (hn == NULL) {
        return 0;
    }
    n = size / 4 > SFMPV_COND_NUM ? SFMPV_COND_NUM : size / 4;
    for (i = 0; i < n; i++) {
        MPV_GetCond(hn, i, &cond[i]);
    }
    return n;
}

/* Restores the MPV conditions saved by SFMPV_SaveCond. */
void SFMPV_RestoreCond(SFD sfd, void *buf, Sint32 n) {
    MPV hn = SFMPV_WK(sfd)->mpv;
    Sint32 *cond = buf;
    Sint32 i;

    if (hn == NULL) {
        return;
    }
    for (i = 0; i < n; i++) {
        MPV_SetCond(hn, i, cond[i]);
    }
}

/* Gives the application's picture user data area (num slots of siz bytes) to the decoder. */
Sint32 SFD_SetPicUsrBuf(SFD sfd, Uint8 *buf, Sint32 num, Sint32 siz) {
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETPICUSR);
    }
    return sfmpv_SetPicUsrBuf(sfd, buf, num, siz);
}

/* Hands the decoder the picture user data area: num parts of siz bytes at buf. The first collects
 * the data of the picture being decoded (cur), each decoded frame gets one of the others (slot).
 * (PS2 0x1AC6B0) */
static Sint32 sfmpv_SetPicUsrBuf(SFD sfd, void *buf, Sint32 num, Sint32 siz) {
    SFMPV_PICUSRINF *pu = &SFMPV_WK(sfd)->picusr;
    Sint32 n;
    Sint32 i;
    Uint8 *p;

    p = buf;
    if (p == NULL || num == 0 || siz == 0) {
        sfmpv_InitPicUsr(pu);
        return 0;
    }
    if (num < sfd->prm.nfrm + 3) {
        return SFLIB_SetErr(sfd, SFMPV_ERR_PICUSR);
    }
    pu->buf = p;
    pu->num = num;
    pu->siz = siz;
    pu->cur.buf = p;
    pu->cur.len = 0;
    p += siz;
    n = num - 1;
    for (i = 0; i < (n < SFMPV_FRM_NUM ? n : SFMPV_FRM_NUM); i++) {
        pu->slot[i].buf = p;
        pu->slot[i].len = 0;
        p += siz;
    }
    return 0;
}

/* Brings up the MPV library on its work area and clears the saved resources. A failed
 * check in sfmpv_ChkFatal hangs the system. */
static Sint32 SFMPV_Init(void) {
    Sint32 err;
    Sint32 code;

    if (sfmpv_ChkFatal() != 0) {
        for (;;) {
        }
    }
    err = MPV_Init(8, sfmpv_work);
    if (err != 0) {
        if (err == 0xFF03FF05) {
            code = SFMPV_ERR_INIT_FF05;
        } else {
            code = SFMPV_ERR_INIT;
        }
        return SFLIB_SetErr(NULL, code);
    }
    memset(&sfmpv_para, 0, sizeof(sfmpv_para));
    memset(sfmpv_rfb_adr_tbl, 0, sizeof(sfmpv_rfb_adr_tbl));
    memset(sfmpv_ta_adr_tbl, 0, sizeof(sfmpv_ta_adr_tbl));
    sfmpv_discard_wsiz = 0;
    return 0;
}

/* Checks that the picture attributes, the video header information after its first 0x38 bytes and
 * Sint32 have the sizes that the driver counts on. The number of the first error is not in the
 * code, because the compiler removed the call it is an argument of; it is that of the GameCube
 * version in Resident Evil 4.
 *
 * Matching workaround: dont_inline. SFMPV_Init, the only caller, calls this function in the
 * original, but it is short enough to be expanded there (SFMPV_Init would have 66 instructions
 * instead of 45). The original probably has more checks of this kind: a condition that is always
 * false leaves no code but counts for the length of the function, and eleven more of them are
 * enough. What they check is not known. Revisit when a version of the library shows them. */
#pragma dont_inline on
static Sint32 sfmpv_ChkFatal(void) {
    Sint32 picatr_size = sizeof(MPV_PICATR);
    Sint32 vhdr_size = sizeof(SFSEE_VHDR) - 0x38;
    Sint32 int_size = sizeof(Sint32);

    if (picatr_size != 0x80) {
        return SFLIB_SetErr(NULL, SFMPV_ERR_PICATR_SIZE);
    }
    if (vhdr_size > 0x204) {
        return SFLIB_SetErr(NULL, SFMPV_ERR_VHDR_SIZE);
    }
    if (int_size != 4) {
        return SFLIB_SetErr(NULL, SFMPV_ERR_INT_SIZE);
    }
    return 0;
}
#pragma dont_inline off

static Sint32 SFMPV_Finish(void) {
    MPV_Finish();
    return 0;
}

/* Runs the decoder step of the driver server. */
static Sint32 SFMPV_ExecServer(SFD sfd) {
    return sfmpv_ExecServerSub(sfd);
}

/* One step of the video driver server. Returns an error code, 0 when there is none. */
static Sint32 sfmpv_ExecServerSub(SFD sfd) {
    Sint32 err;

    if (SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) == 0) {
        return 0;
    }
    if (sfmpv_GetTermDst(sfd) == TRUE) {
        return 0;
    }
    sfmpv_SetCondY16(sfd);
    if (sfd->stat == SFD_STAT_PREP) {
        sfmpv_DecodeHdrDat(sfd);
    }
    err = sfmpv_DecodeSomePic(sfd);
    sfmpv_ChkPrepFlg(sfd);
    sfmpv_ChkTermFlg(sfd);
    return err;
}

/* When SFD_COND_Y16 is set and the file header has a colour type, sets MPV_COND_ADJUST_Y16 to 1 for
 * type 0 and to 0 for the others. SFD_SetMpvCond replaces the value by 0 for this condition, so it
 * is always 0. (PS2 0x1AC938) */
static void sfmpv_SetCondY16(SFD sfd) {
    Sint32 coltype;

    if (SFSET_GetCond(sfd, SFD_COND_Y16) == 0) {
        return;
    }
    coltype = SFHDS_GetColType(sfd);
    if (coltype == -1) {
        return;
    }
    SFD_SetMpvCond(sfd, MPV_COND_ADJUST_Y16, coltype == 0);
}

/* Decodes the picture attributes the application supplied before the stream (conditions
 * SFD_COND_HDRDAT_ADR and SFD_COND_HDRDAT_SIZE). (PS2 0x1AC9A8) */
static void sfmpv_DecodeHdrDat(SFD sfd) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    MPV mpv = wk->mpv;
    SJCK ck;
    Sint32 used;
    Uint32 size;

    ck.data = (Sint8 *)SFSET_GetCond(sfd, SFD_COND_HDRDAT_ADR);
    size = SFSET_GetCond(sfd, SFD_COND_HDRDAT_SIZE);
    ck.len = size;
    if (ck.data != NULL && size != 0 && wk->dlmmask == (MPV_DLM_END | MPV_DLM_SEQ)) {
        if (MPV_DecodePicAtr(mpv, &ck, &used) == 0) {
            wk->picstat = SFMPV_PICSTAT_SKIP_PB;
            wk->dlmmask = MPV_DLM_END | MPV_DLM_SEQ | MPV_DLM_GOP;
        }
    }
}

/* Whether the video output is terminated. (PS2 0x1ACA48) */
static Bool sfmpv_GetTermDst(SFD sfd) {
    return SFBUF_GetTermFlg(sfd, sfd->tr[SFMPV_TR].bufout[0]);
}

/* Marks the output prepared once the input is prepared and playing can start. (PS2 0x1ACA60) */
static void sfmpv_ChkPrepFlg(SFD sfd) {
    SFD_TR *tr = &sfd->tr[SFMPV_TR];
    Sint32 bufout = tr->bufout[0];
    Sint32 bufin = tr->bufin;

    if (SFBUF_GetPrepFlg(sfd, bufout) != 1 && SFBUF_GetPrepFlg(sfd, bufin) == 1) {
        if (sfmpv_IsPrepEnd(sfd)) {
            SFBUF_SetPrepFlg(sfd, bufout, 1);
            sfmpv_FixedStartTtu(sfd);
        }
    }
}

/* Whether playing can start: there are enough frames and the input side is ready, or the decoder is
 * finished. (PS2 0x1ACB10) */
static Bool sfmpv_IsPrepEnd(SFD sfd) {
    if (SFMPVF_IsTermDec(sfd) != 0) {
        return TRUE;
    }
    if (sfmpv_IsPrepFrmEnough(sfd) && sfmpv_IsVbvEnough(sfd)) {
        return TRUE;
    }
    return FALSE;
}

/* Whether there are enough frames to start playing: as many as the smaller of
 * SFD_COND_NUM_PREP_FRM and prm.nfrm (prm.nfrm alone when the condition is -1). With frame ids,
 * frames handed out count as well. (PS2 0x1ACB70) */
static Bool sfmpv_IsPrepFrmEnough(SFD sfd) {
    Sint32 limit = sfd->cond[SFD_COND_NUM_PREP_FRM];
    Sint32 nfrm = sfd->prm.nfrm;
    Sint32 nready;

    if (limit == -1) {
        limit = nfrm;
    }
    if (nfrm < limit) {
        limit = nfrm;
    }
    nready = SFMPVF_GetNumFrm(sfd);
    if (sfd->frmaccess == SFD_FRMACCESS_ID) {
        nready += sfd->plyinf.getcnt;
    }
    if (nready >= limit) {
        return TRUE;
    }
    return FALSE;
}

/* Whether the input side is ready: the input ring is finished, the file header is valid with
 * ftr_fixflg 0, the bit rate is variable, the decoder's VBV buffer worth of data has been supplied
 * or as many bytes have been written in total as the ring holds (ring 0 when the system stream
 * driver is set up, else ring 1). (PS2 0x1ACBD8) */
static Bool sfmpv_IsVbvEnough(SFD sfd) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    Sint32 bitrate;
    Sint32 ring;
    MPV mpv = wk->mpv;

    if (sfmpv_GetTermSrc(sfd) == TRUE) {
        return TRUE;
    }
    if (sfd->fhd.valid != 0 && sfd->fhd.vid.ftr_fixflg == 0) {
        return TRUE;
    }
    /* (sic) The result is not checked: when it is an error, bitrate is uninitialised. */
    MPV_GetBitRate(mpv, &bitrate);
    if (bitrate == SFMPV_BITRATE_VARIABLE) {
        return TRUE;
    }
    if (SFBUF_GetWTot(sfd, SFBUF_VIDEO) >= wk->vbvsiz) {
        return TRUE;
    }
    ring = SFTRN_IsSetup(sfd, SFMPS_TR) == 0;
    if (SFBUF_GetWTot(sfd, ring) >= SFBUF_GetRingBufSiz(sfd, ring)) {
        return TRUE;
    }
    return FALSE;
}

/* Marks the video start offset as valid once it has been set. (PS2 0x1ACCC0) */
static void sfmpv_FixedStartTtu(SFD sfd) {
    SFTIM_TTU *vofst = &SFD_TIM(sfd)->vofst;

    if (vofst->val != 0x7FFFFFFF) {
        vofst->valid = 1;
    }
}

/* Terminates the output when the decoder has finished and no frame is left to hand out; without any
 * decoded picture video is switched off. (PS2 0x1ACCE8) */
static void sfmpv_ChkTermFlg(SFD sfd) {
    SFD_PLYINF *plyinf = &sfd->plyinf;
    Sint32 nfrm;

    nfrm = SFMPVF_GetNumFrm(sfd);
    if (nfrm == -1 || sfmpv_IsOutputDone(sfd, nfrm)) {
        sfmpv_SetTermDst(sfd, TRUE);
        if (plyinf->ndecpic == 0) {
            SFSET_SetCond(sfd, SFD_COND_VIDEO_ON, 0);
        }
    }
}

/* Whether the video output has nothing more to hand out: the decoder is finished and no frame is
 * left, or (when frames are handed out one at a time and one is left) it is the one that has been
 * handed out. (PS2 0x1ACD70) */
static Bool sfmpv_IsOutputDone(SFD sfd, Sint32 nfrm) {
    if (SFMPVF_IsTermDec(sfd) != 0) {
        if (nfrm == 0) {
            return TRUE;
        }
        if (sfd->frmaccess == SFD_FRMACCESS_SINGLE && nfrm == 1 &&
            sfd->plyinf.getcnt > sfd->plyinf.relcnt) {
            return TRUE;
        }
    }
    return FALSE;
}

/* Sets the end flag of the video output. (PS2 0x1ACDE0) */
static void sfmpv_SetTermDst(SFD sfd, Bool flag) {
    SFBUF_SetTermFlg(sfd, sfd->tr[SFMPV_TR].bufout[0], flag);
}

/* Runs the decoder over the input ring until it needs more. Returns an error code, 0 when there is
 * none. (PS2 0x1ACE00) */
static Sint32 sfmpv_DecodeSomePic(SFD sfd) {
    Sint32 err;
    Sint32 size;
    Sint32 more;
    Sint32 cls;
    Sint32 partial;

    for (;;) {
        err = sfmpv_GetActiveSize(sfd, &size, &cls, &partial);
        if (err != 0) {
            break;
        }
        err = sfmpv_DecodeOneUnit(sfd, size, cls, partial, &more);
        if (err != 0) {
            break;
        }
        if (more == 0) {
            break;
        }
    }
    sfmpv_UpdateFlowCnt(sfd);
    return err;
}

/* Looks at the start of the video input ring. *cls gets the class of the start code the data
 * begins with, 0 when it does not begin with one. *size gets the length of the unit at the head:
 * 4 (the start code alone) while no later start code of the picture bounds is known, otherwise the
 * offset of that start code; with no start code at the head, the offset of the first start code in
 * the data, or all but the last three bytes when there is none (a start code may begin there).
 * *partial is set when those bytes are data without a start code. The later start code is kept in
 * the ring (SFBUF_RingSetDlm, with the end of the data searched) so that it is not searched for
 * again. Fails when that start code is not known and the free room of the ring is less than its
 * unit size (prm.unit). Returns an error code, 0 when there is none. */
static Sint32 sfmpv_GetActiveSize(SFD sfd, Sint32 *size, Sint32 *cls, Sint32 *partial) {
    SFBUF_RINF inf;
    Sint32 bufin = sfd->tr[SFMPV_TR].bufin;
    Sint8 *delim;
    Sint32 head_cls;
    Sint8 *dlm;
    Sint8 *dlm_end;
    Sint8 *end;
    Sint8 *found;
    Sint32 next_cls;
    Sint32 err;
    Sint32 n;

    *size = 0;
    *cls = 0;
    *partial = 0;
    err = SFBUF_RingGetRead(sfd, bufin, &inf);
    if (err != 0) {
        return err;
    }
    if (inf.ck1.len == 0) {
        return 0;
    }

    delim = sfmpv_SearchDelim(&inf, SFMPV_DLM_UNIT, &head_cls);
    if (delim != inf.ck1.data) {
        if (delim != NULL) {
            *size = sfmpv_CalcDistance(&inf, delim);
        } else {
            n = inf.ck1.len + inf.ck2.len - 3;
            *size = n < 0 ? 0 : n;
        }
        if (*size > 0) {
            *partial = 1;
        }
        return 0;
    }

    *cls = head_cls;
    *size = 4;
    if (head_cls & MPV_DLM_END) {
        return 0;
    }

    SFBUF_RingGetDlm(sfd, bufin, &dlm, &dlm_end);
    if (sfmpv_NeedSafeDlmRefresh(&inf, head_cls, dlm)) {
        dlm = NULL;
        if (inf.ck2.len == 0) {
            end = inf.ck1.data + inf.ck1.len;
        } else {
            end = inf.ck2.data + inf.ck2.len;
        }
        if (dlm_end != end) {
            dlm_end = end;
            dlm = sfmpv_BsearchDelim(&inf, MPV_DLM_PIC_BOUND, &next_cls);
            SFBUF_RingSetDlm(sfd, bufin, dlm, dlm_end);
        }
    }

    if (dlm == NULL) {
        return sfmpv_CheckViBufSiz(sfd);
    }
    switch (MPV_CheckDelim(dlm)) {
    case MPV_DLM_GOP:
        if (head_cls & MPV_DLM_SEQ) {
            found = sfmpv_SearchDelim(&inf, MPV_DLM_GOP, &next_cls);
            if (found == NULL || found == dlm) {
                return sfmpv_CheckViBufSiz(sfd);
            }
        }
        break;
    case MPV_DLM_PIC:
        if (head_cls & (MPV_DLM_GOP | MPV_DLM_SEQ)) {
            found = sfmpv_SearchDelim(&inf, MPV_DLM_PIC, &next_cls);
            if (found == NULL || found == dlm) {
                return sfmpv_CheckViBufSiz(sfd);
            }
        }
        break;
    case MPV_DLM_SEQ:
    case MPV_DLM_END:
    default:
        break;
    }
    *size = sfmpv_CalcDistance(&inf, dlm);
    return 0;
}

/* Whether the start code recorded for the ring buffer (SFBUF_RingGetDlm, delim) has to be searched
 * for again. That is so when it is missing, at the start of the data or within 3 bytes of it, not
 * wholly inside the data, not a start code of the picture bounds, or a GOP or picture start code
 * for which a search of the data finds none or only that one. head_cls, the class of the start
 * code at the head of the ring, decides whether that search is made. */
static Bool sfmpv_NeedSafeDlmRefresh(SFBUF_RINF *inf, Sint32 head_cls, Sint8 *delim) {
    Sint8 code[4];
    Sint32 over;
    Sint32 cls;
    Sint8 *next;

    if (delim == NULL) {
        return TRUE;
    }
    if (delim == inf->ck1.data) {
        return TRUE;
    }
    if (delim > inf->ck1.data && delim - inf->ck1.data <= 3) {
        return TRUE;
    }

    /* the four bytes of the start code, which may be split between the chunks */
    if (delim >= inf->ck1.data && delim < inf->ck1.data + inf->ck1.len) {
        over = delim + 4 - (inf->ck1.data + inf->ck1.len);
        if (over > 0) {
            if (over > inf->ck2.len) {
                return TRUE;
            }
            memcpy(code, delim, 4 - over);
            memcpy(code + 4 - over, inf->ck2.data, over);
        } else {
            memcpy(code, delim, 4);
        }
    } else if (delim >= inf->ck2.data && delim < inf->ck2.data + inf->ck2.len) {
        if (delim + 4 - (inf->ck2.data + inf->ck2.len) > 0) {
            return TRUE;
        }
        memcpy(code, delim, 4);
    } else {
        return TRUE;
    }

    switch (MPV_CheckDelim(code)) {
    case MPV_DLM_GOP:
        if (head_cls & MPV_DLM_SEQ) {
            next = sfmpv_SearchDelim(inf, MPV_DLM_GOP, &cls);
            if (next == NULL || next == delim) {
                return TRUE;
            }
        }
        break;
    case MPV_DLM_PIC:
        if (head_cls & (MPV_DLM_GOP | MPV_DLM_SEQ)) {
            next = sfmpv_SearchDelim(inf, MPV_DLM_PIC, &cls);
            if (next == NULL || next == delim) {
                return TRUE;
            }
        }
        break;
    case MPV_DLM_SEQ:
    case MPV_DLM_END:
        break;
    default:
        return TRUE;
    }
    return FALSE;
}

/* Offset of an address in the data of a ring buffer (the first chunk, then the second); 0 when it
 * is in neither. (PS2 0x1AD280) */
static Sint32 sfmpv_CalcDistance(SFBUF_RINF *inf, Sint8 *p) {
    if (inf->ck1.data <= p && p < inf->ck1.data + inf->ck1.len) {
        return p - inf->ck1.data;
    }
    if (inf->ck2.data <= p && p < inf->ck2.data + inf->ck2.len) {
        return inf->ck1.len + (p - inf->ck2.data);
    }
    return 0;
}

/* Checks that the input ring buffer is not so full that no further unit fits: the free room must be
 * at least the buffer's unit size. Returns 0, or the error code. (PS2 0x1AD2E8) */
static Sint32 sfmpv_CheckViBufSiz(SFD sfd) {
    Sint32 bufin = sfd->tr[SFMPV_TR].bufin;
    Sint32 size = SFBUF_GetRingBufSiz(sfd, bufin);

    if (size - SFBUF_RingGetDataSiz(sfd, bufin) < sfd->prm.unit) {
        return SFLIB_SetErr(sfd, SFMPV_ERR_RING_FULL);
    }
    return 0;
}

/* Finds the first start code of the classes in mask in the data of a ring buffer, in the first
 * chunk, across the join of the chunks (a start code can straddle it: the last bytes of the first
 * chunk and the first bytes of the second are searched together), then in the second chunk. Returns
 * its address; *cls gets its class. Both are 0 when there is none. The search across the join is
 * written out here and in sfmpv_BsearchDelim, as in both functions of the PlayStation 2 release.
 * (PS2 0x1AD370) */
static Sint8 *sfmpv_SearchDelim(SFBUF_RINF *inf, Sint32 mask, Sint32 *cls) {
    Sint8 edge[6];
    Sint8 *delim;
    Sint32 head;
    Sint32 tail;
    Sint32 i;
    Sint32 found;

    *cls = 0;
    delim = MPV_SearchDelim(inf->ck1.data, inf->ck1.len, mask);
    if (delim != NULL) {
        *cls = MPV_CheckDelim(delim);
        return delim;
    }
    if (inf->ck2.len == 0) {
        return NULL;
    }
    head = inf->ck1.len < 3 ? inf->ck1.len : 3;
    tail = inf->ck2.len < 3 ? inf->ck2.len : 3;
    memcpy(edge, inf->ck1.data + inf->ck1.len - head, head);
    memcpy(edge + head, inf->ck2.data, tail);
    for (i = 0; i < head + tail - 3; i++) {
        found = MPV_CheckDelim(&edge[i]);
        if (found & mask) {
            *cls = found;
            return inf->ck1.data + inf->ck1.len - head + i;
        }
    }
    delim = MPV_SearchDelim(inf->ck2.data, inf->ck2.len, mask);
    if (delim != NULL) {
        *cls = MPV_CheckDelim(delim);
        return delim;
    }
    return NULL;
}

/* Finds a start code of the classes in mask in the data of a ring buffer: the last one in the
 * second chunk, else the first across the join of the chunks, else the last one in the first chunk.
 * Returns its address; *cls gets its class. Both are 0 when there is none. (PS2 0x1AD4C8) */
static Sint8 *sfmpv_BsearchDelim(SFBUF_RINF *inf, Sint32 mask, Sint32 *cls) {
    Sint8 edge[6];
    Sint8 *delim;
    Sint32 head;
    Sint32 tail;
    Sint32 i;
    Sint32 found;

    *cls = 0;
    if (inf->ck2.len != 0) {
        delim = MPV_BsearchDelim(inf->ck2.data + inf->ck2.len, inf->ck2.len, mask);
        if (delim != NULL) {
            *cls = MPV_CheckDelim(delim);
            return delim;
        }
        head = inf->ck1.len < 3 ? inf->ck1.len : 3;
        tail = inf->ck2.len < 3 ? inf->ck2.len : 3;
        memcpy(edge, inf->ck1.data + inf->ck1.len - head, head);
        memcpy(edge + head, inf->ck2.data, tail);
        for (i = 0; i < head + tail - 3; i++) {
            found = MPV_CheckDelim(&edge[i]);
            if (found & mask) {
                *cls = found;
                return inf->ck1.data + inf->ck1.len - head + i;
            }
        }
    }
    delim = MPV_BsearchDelim(inf->ck1.data + inf->ck1.len, inf->ck1.len, mask);
    if (delim != NULL) {
        *cls = MPV_CheckDelim(delim);
        return delim;
    }
    return NULL;
}

/* Decodes one unit at the head of the video input ring. size, mask and partial are what
 * sfmpv_GetActiveSize reports: the length of the unit, the class of its start code and whether it
 * is data without a start code. A sequence end code ends the decoder or, in concatenated play,
 * starts the next file; sequence, GOP and picture headers are decoded as picture attributes; the
 * first slice decodes the picture or, when sfmpv_IsSkip says so, skips it; other data is discarded
 * up to the next start code. *more is set when the server should look at the ring again. Returns an
 * error code, 0 when there is none. */
static Sint32 sfmpv_DecodeOneUnit(SFD sfd, Sint32 size, Sint32 mask, Sint32 partial, Sint32 *more) {
    SFD_TR *tr;
    Sint32 ret;
    SFMPV_WORK *wk;
    Sint32 bufin;
    SJ sj;
    Sint32 result;
    SJCK ck;

    *more = 0;
    tr = &sfd->tr[SFMPV_TR];
    wk = tr->hn;
    bufin = tr->bufin;
    sfd->plyinf.vin_empty = 0;
    if (wk->dlmmask != MPV_DLM_PIC_BOUND || wk->dlmwait == 0) {
        mask &= MPV_DLM_PIC_BOUND;
    }
    ret = SFBUF_RingGetSj(sfd, bufin, &sj);
    if (ret != 0) {
        return 0;
    }
    if (sj == NULL) {
        return 0;
    }
    if (mask & (MPV_DLM_END | MPV_DLM_SEQ | MPV_DLM_GOP)) {
        SFMPVF_SetGopStat(sfd, 1);
    }
    if (mask == MPV_DLM_END) {
        sfmpv_FixedForSeek(sfd);
    }
    if (mask == MPV_DLM_END && SFCON_IsEndcodeSkip(sfd) != 0) {
        if (sfmpv_Concat(sfd, sj) == 0) {
            *more = 1;
        }
    } else if (mask == MPV_DLM_END && SFCON_IsVideoEndcodeSkip(sfd) != 0) {
        sfmpv_DiscardSec(sfd, sj);
        *more = 1;
    } else if (partial == 0 && sfmpv_IsTerm(sfd, size, mask)) {
        SFMPVF_TermDec(sfd);
    } else if (partial == 0 && size <= 4) {
        sfd->plyinf.vin_empty = 1;
    } else if (mask & (MPV_DLM_SEQ | MPV_DLM_GOP | MPV_DLM_PIC)) {
        sfmpv_PeekChnk(sfd, &ck);
        ret = sfmpv_DecodePicAtr(sfd, &ck, sj, mask, &result);
        if (ret != 0) {
            return ret;
        }
        if (result == 0) {
            if (mask & wk->dlmmask) {
                wk->dlmmask = MPV_DLM_PIC_BOUND;
            }
            wk->dlmwait = 1;
        }
        if (mask == MPV_DLM_SEQ && result == -2) {
            wk->dlmmask = MPV_DLM_END | MPV_DLM_SEQ;
        }
        *more = 1;
    } else if (mask & MPV_DLM_SLICE1) {
        sfmpv_PeekChnk(sfd, &ck);
        if (sfmpv_IsSkip(sfd, &ck)) {
            ret = sfmpv_SkipFrm(sfd, sj);
            if (ret == 0) {
                *more = 1;
            }
        } else {
            ret = sfmpv_DecodeFrm(sfd, sj);
        }
    } else if (mask != MPV_DLM_END) {
        if (sfmpv_GoDdelim(sfd, sj, MPV_DLM_PIC_BOUND) > 0) {
            *more = 1;
        }
    }
    return ret;
}

/* Gets the first chunk of the readable data of the video input ring in *ck; an empty chunk when the
 * ring cannot be read. (PS2 0x1AD900) */
static void sfmpv_PeekChnk(SFD sfd, SJCK *ck) {
    SFBUF_RINF inf;

    if (SFBUF_RingGetRead(sfd, sfd->tr[SFMPV_TR].bufin, &inf) != 0) {
        ck->data = NULL;
        ck->len = 0;
    } else {
        *ck = inf.ck1;
    }
}

/* At a sequence end code, each when not set yet: records the total read from the video input ring
 * up to the end of the code in the transfer record (endpos) and takes ttu1 as the total time.
 * (PS2 0x1AD950) */
static void sfmpv_FixedForSeek(SFD sfd) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFTIM_TTU *tot = &tim->tot;
    SFD_TR *tr = &sfd->tr[SFMPV_TR];
    Sint32 bufin = tr->bufin;

    if (tr->endpos < 0) {
        tr->endpos = SFBUF_GetRTot(sfd, bufin) + 4;
    }
    if (tot->val < 0) {
        *tot = tim->ttu1;
    }
}

/* A sequence end code in concatenated play: goes on to the next file and discards the end codes.
 * Returns -1 when the duration of the finished file is not known yet, 0 otherwise. */
static Sint32 sfmpv_Concat(SFD sfd, SJ sj) {
    if (sfmpv_ConcatSub(sfd) == -1) {
        return -1;
    }
    sfmpv_DiscardSec(sfd, sj);
    return 0;
}

/* Adds the duration of the finished file to the concatenation time and starts the times of the next
 * file afresh. The duration comes from the audio driver unless audio is off. Returns -1 when the
 * audio driver has no sample count, 0 otherwise. (PS2 0x1ADA58) */
static Sint32 sfmpv_ConcatSub(SFD sfd) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    Sint32 diff;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        diff = sfmpv_CalcVideoTotTime(sfd);
    } else {
        diff = sfmpv_CalcAudioTotTime(sfd);
        if (diff < 0) {
            return -1;
        }
    }
    if (diff > 0) {
        SFCON_UpdateConcatTime(sfd, diff);
        wk->concat_cnt++;
    }
    SFTIM_InitTtu(&tim->ttu0, 0x7FFFFFFF);
    SFTIM_InitTtu(&tim->ttu1, -1);
    wk->dlmmask = MPV_DLM_END | MPV_DLM_SEQ;
    return 0;
}

/* Duration of the file by its time codes: the time of the time code after the last one (ttu1) less
 * the time of the first picture (ttu0), 0 while ttu1 is not valid. (PS2 0x1ADB28) */
static Sint32 sfmpv_CalcVideoTotTime(SFD sfd) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFTIM_TTU *ttu0 = &tim->ttu0;
    SFTIM_TTU *ttu1 = &tim->ttu1;
    SFTIM_TC tc;
    Sint32 ncount;
    Sint32 tscale;

    if (ttu1->valid == 0) {
        return 0;
    }
    sfmpv_NextTc(&ttu1->tc, &tc);
    tc.frm2 = 0;
    SFTIM_Tc2Time(&tc, &ncount, &tscale);
    return ncount - ttu0->val;
}

/* Duration of the file by the sample count the audio driver reports for it (44100 Hz and none when
 * the driver is not the ADX one), or -1 when it has none yet. (PS2 0x1ADB88) */
static Sint32 sfmpv_CalcAudioTotTime(SFD sfd) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    Sint32 total;
    Sint32 sfreq;
    Sint32 diff;
    Sint32 tunit;

    if (sfd->prm.trif_tbl[SFADXT_TR] != &SFD_tr_ad_adxt) {
        total = 0;
        sfreq = 44100;
    } else if (SFCON_ReadTotSmplQue(sfd, &total, &sfreq) == 0) {
        return -1;
    }
    tunit = tim->ttu0.unit;
    tim->concat_smpl += total;
    diff = UTY_MulDiv(tim->concat_smpl, tunit, sfreq) - tim->ctime;
    if (diff < 0) {
        diff = 0;
    }
    return diff;
}

/* Discards the sequence end codes at the head of the stream joint's data, counting their bytes as
 * consumed. (PS2 0x1ADC30) */
static void sfmpv_DiscardSec(SFD sfd, SJ sj) {
    SJCK ck;

    for (;;) {
        SJ_GetChunk(sj, SJ_LIN_DATA, 4, &ck);
        if (ck.len != 4 || MPV_CheckDelim(ck.data) != MPV_DLM_END) {
            break;
        }
        SJ_PutChunk(sj, SJ_LIN_FREE, &ck);
        sfmpv_AddRtotSj(sfd, 4);
    }
    SJ_UngetChunk(sj, SJ_LIN_DATA, &ck);
}

/* Counts bytes the decoder took from the video input ring: in the ring's read total and in the
 * player information. (PS2 0x1ADCF0) */
static void sfmpv_AddRtotSj(SFD sfd, Sint32 nbyte) {
    SFBUF_AddRtotSj(sfd, sfd->tr[SFMPV_TR].bufin, nbyte);
    sfd->plyinf.video.consumed += nbyte;
}

/* Whether the unit at the head of the input ends the stream: a sequence end code, or only the start
 * code (4 bytes) is there and the input has terminated. (PS2 0x1ADD38) */
static Bool sfmpv_IsTerm(SFD sfd, Sint32 size, Sint32 mask) {
    if (mask == MPV_DLM_END) {
        return TRUE;
    }
    if (size <= 4 && sfmpv_GetTermSrc(sfd) == TRUE) {
        return TRUE;
    }
    return FALSE;
}

/* Whether the video input is terminated. (PS2 0x1ADD80) */
static Bool sfmpv_GetTermSrc(SFD sfd) {
    return SFBUF_GetTermFlg(sfd, sfd->tr[SFMPV_TR].bufin);
}

/* The error code for a result of the MPV decoder: the results -2 and -3 are errors only when the
 * decoder took no bytes (flow); any other nonzero result is reported as code. (PS2 0x1ADD98) */
static Sint32 sfmpv_ChkMpvErr(SFD sfd, Sint32 ret, Sint32 flow, Sint32 code) {
    Sint32 err;

    switch (ret) {
    case 0:
        err = 0;
        break;
    case -2:
        if (flow > 0) {
            err = 0;
        } else {
            err = SFLIB_SetErr(sfd, -2);
        }
        break;
    case -3:
        if (flow > 0) {
            err = 0;
        } else {
            err = SFLIB_SetErr(sfd, -3);
        }
        break;
    default:
        err = SFLIB_SetErr(sfd, code);
        break;
    }
    return err;
}

/* Decodes the sequence, GOP or picture header at the head of sj into the picture attributes (ck is
 * the first chunk of the input; mask the class of the start code). *result gets the decoder's
 * result; it is -2 as well for a sequence header that is ignored, as it changes the picture size or
 * the application's check rejects it. Then it matches the picture with the PTS recorded for its
 * position, sets the current time code and the times from it and, once, takes the stream
 * information from the first sequence header and sets the frame buffers up for it. Returns an error
 * code, 0 when there is none. */
static Sint32 sfmpv_DecodePicAtr(SFD sfd, SJCK *ck, SJ sj, Sint32 mask, Sint32 *result) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    MPV mpv = wk->mpv;
    MPV_PICATR *picatr = &wk->picatr;
    SFMPV_PICUSRINF *picusr = &wk->picusr;
    Sint32 flow;
    Sint32 err;
    Sint32 ret;
    Sint32 seqhdr;
    Sint32 tmpref;
    Sint8 *p;
    Sint64 pts;
    Sint64 rawpts;
    SFMPV_SIZECB sizecb;
    void *sizeobj;
    SFMPV_HDRCB hdrcb;
    void *hdrobj;

    picusr->cur.len = 0;
    MPV_SetPicUsrBuf(mpv, picusr->cur.buf, picusr->siz);
    flow = SJRBF_GetFlowCnt(sj, 0, 1);
    *result = MPV_DecodePicAtrSj(mpv, sj);
    flow = SJRBF_GetFlowCnt(sj, 0, 1) - flow;
    err = sfmpv_ChkMpvErr(sfd, *result, flow, SFMPV_ERR_PICATR_DEC);
    sfmpv_AddRtotSj(sfd, flow);
    if (err != 0) {
        return err;
    }
    if (*result == -2) {
        return 0;
    }
    ret = MPV_GetPicAtr(mpv, picatr);
    *result = ret;
    if (ret != 0) {
        return SFLIB_SetErr(sfd, SFMPV_ERR_PICATR_GET);
    }
    /* a sequence header: a change of the picture size is ignored, and so is a sequence the
     * application's check rejects; the callback and its object are both read with
     * SFD_COND_SIZECB_FN, as the original does */
    seqhdr = mask & MPV_DLM_SEQ;
    if (seqhdr) {
        if (sfd->mvinf.width > 0 &&
            (sfd->mvinf.width != picatr->width || sfd->mvinf.height != picatr->height)) {
            *result = -2;
            return 0;
        }
        sizecb = (SFMPV_SIZECB)SFSET_GetCond(sfd, SFD_COND_SIZECB_FN);
        sizeobj = (void *)SFSET_GetCond(sfd, SFD_COND_SIZECB_FN);
        if (sizecb != NULL && sizecb(sizeobj, picatr->width, picatr->height) != 0) {
            *result = -2;
            return 0;
        }
    }
    if (picatr->pic_type == MPV_PTYPE_I) {
        wk->tmpref_adj = 0;
    } else if (sfd->prm.buffmt == SFD_BUFFMT_PLN_YCC420 && wk->ref[1] != NULL) {
        tmpref = wk->ref[1]->picatr.temp_ref;
        if (picatr->pic_type == MPV_PTYPE_P) {
            if (picatr->temp_ref < tmpref && tmpref < 0x200) {
                wk->tmpref_adj = 1;
            }
        } else if (picatr->pic_type == MPV_PTYPE_B) {
            if (picatr->temp_ref >= tmpref) {
                wk->tmpref_adj = 1;
            }
        }
    }
    MPV_GetPicUsr(mpv, NULL, &wk->picusr.cur.len);
    if (wk->last_ngop != picatr->ngop) {
        wk->last_ngop = picatr->ngop;
        wk->newgop = 1;
    } else {
        wk->newgop = 0;
    }
    /* the application's header callback gets the bytes up to and including the first slice start
     * code */
    if (seqhdr) {
        hdrcb = (SFMPV_HDRCB)SFSET_GetCond(sfd, SFD_COND_SEQHDRCB_FN);
        hdrobj = (void *)SFSET_GetCond(sfd, SFD_COND_SEQHDRCB_OBJ);
        if (hdrcb != NULL) {
            p = MPV_SearchDelim(ck->data, ck->len, MPV_DLM_SLICE);
            if (p != NULL) {
                hdrcb(hdrobj, ck->data, p + 4 - ck->data);
            }
        }
    }
    /* the PTS recorded for this picture's position in the input gives the picture's time */
    p = MPV_SearchDelim(ck->data, ck->len, MPV_DLM_PIC);
    sfmpv_ReadPtsQue(sfd, picatr, p, &pts, &rawpts, wk->newgop);
    wk->pts = rawpts;
    if ((mask & wk->dlmmask) == 0) {
        return 0;
    }
    sfmpv_CalcRepeatField(sfd, picatr, wk->newgop);
    sfmpv_ReformTc(sfd, picatr, pts, wk->newgop);
    sfmpv_SetHeadTtu(sfd, picatr);
    sfmpv_SetDecTtu(sfd, picatr);
    return sfmpv_FirstPicAtr(sfd, mpv, picatr, ck);
}

/* Looks up the PTS recorded for the picture start code at p (0: none). *pts gets the time of the
 * picture, -1 without a PTS; *rawpts gets the PTS when sfmpv_ComplementPts takes it for a new one,
 * else -1. (PS2 0x1AE188) */
static void sfmpv_ReadPtsQue(SFD sfd, MPV_PICATR *picatr, Sint8 *p, Sint64 *pts, Sint64 *rawpts,
                             Sint32 newgop) {
    SFD_TR *tr = &sfd->tr[SFMPV_TR];
    SFMPV_WORK *wk = tr->hn;
    Sint32 bufin = tr->bufin;
    SFPTS_ENT ent;

    *pts = -1;
    *rawpts = -1;
    if (p != NULL) {
        SFPTS_ReadPtsQue(sfd, bufin, (Uint32)p, &ent);
        if (ent.pts >= 0) {
            *pts = sfmpv_ComplementPts(SFD_TIM(sfd), &wk->ptswk, picatr, &ent, newgop, rawpts);
        }
    }
}

/* Starts without a PTS entry to count the pictures from. (PS2 0x1AE230) */
static void sfmpv_InitComplementPts(SFMPV_PTSWK *ptswk) {
    ptswk->tmpref = 0;
    ptswk->ofst = 0;
    ptswk->max = 0;
    ptswk->ent.pts = -1;
    ptswk->ent.pos = 0;
    ptswk->ent.len = -1;
}

/* The time of a picture from the PTS entry recorded for its position in the input, counted from the
 * time of the first picture (pts_base, set here once). A new entry gives the time itself, its PTS
 * is returned in *rawpts and the pictures are counted from it (ptswk); for the same entry as before
 * the time of the pictures since then is added. newgop: the picture starts a new GOP.
 * (PS2 0x1AE258) */
static Sint64 sfmpv_ComplementPts(SFTIM_WORK *tim, SFMPV_PTSWK *ptswk, MPV_PICATR *picatr,
                                  SFPTS_ENT *ent, Sint32 newgop, Sint64 *rawpts) {
    Sint32 tmpref = picatr->temp_ref;
    Sint32 rate = SFTIM_prate[picatr->frame_rate];
    Sint64 pts;
    Sint64 base;
    Sint32 n;

    if (tim->pts_base < 0) {
        base = ent->pts - sfmpv_Nfrm2Pts(tmpref, rate);
        base = SFMPV_MAX(base, 0);
        tim->pts_base = base;
    }
    pts = ent->pts - tim->pts_base;
    pts = SFMPV_MAX(pts, 0);
    /* (sic) Only the first 4 bytes are compared: the low word of the PTS on the little-endian
     * PlayStation 2, its high word here. A later entry with the same high word is taken for the
     * first one, and the pictures since that one are added to its own PTS. */
    if (memcmp(&ptswk->ent, ent, 4) != 0) {
        ptswk->ent = *ent;
        ptswk->ofst = 0;
        ptswk->tmpref = tmpref;
        if (picatr->pic_type == MPV_PTYPE_B) {
            ptswk->max = 1;
        } else {
            ptswk->max = 0;
        }
        *rawpts = ent->pts;
    } else {
        if (newgop) {
            ptswk->ofst += ptswk->max + 1;
            ptswk->max = 0;
            ptswk->tmpref = 0;
        }
        n = tmpref - ptswk->tmpref;
        ptswk->max = SFMPV_MAX(ptswk->max, n);
        pts += sfmpv_Nfrm2Pts(ptswk->ofst + n, rate);
        pts = SFMPV_MAX(pts, 0);
    }
    return pts;
}

/* Duration of n pictures in PTS ticks at a picture rate (pictures in 1000 seconds).
 * (PS2 0x1AE3D8) */
static Sint64 sfmpv_Nfrm2Pts(Sint32 n, Sint32 rate) {
    return (Sint64)n * SFMPV_PTS_TICKS_PER_KSEC / rate;
}

/* Takes the GOP time code of the picture attributes, with the temporal reference as frames, as
 * the current time code and keeps the table of repeated fields (rfld, by temporal reference mod
 * 64): the repeat count of the picture and, as acc, the repeats counted before it, which give the
 * time code's field. newgop clears the table. The repeats a B picture brings are counted for the
 * reference picture that follows it (ref[1]), whose time is worked out again. */
static void sfmpv_CalcRepeatField(SFD sfd, MPV_PICATR *picatr, Sint32 newgop) {
    SFMPV_FRM *ref;
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFTIM_RFLD *rfld = tim->rfld;
    Sint32 i;
    Sint32 idx;
    Sint32 t;
    Sint32 first;
    Sint32 last;
    Sint32 slot;

    sfmpv_ReadTcode(picatr, &tim->tc);

    if (newgop != 0) {
        for (i = 0; i < 64; i++) {
            rfld[i].rpt = -1;
        }
        rfld[0].acc = -1;
    } else if (picatr->pic_type == MPV_PTYPE_I || picatr->pic_type == MPV_PTYPE_P) {
        /* the pictures between the previous reference picture and this one have no repeat count */
        ref = wk->ref[1];
        last = picatr->temp_ref;
        first = ref->picatr.temp_ref;
        if (last < first) {
            last += 0x400;
        }
        for (t = first + 1; t < last; t++) {
            rfld[t % 64].rpt = -1;
        }
    }

    idx = picatr->temp_ref % 64;
    rfld[idx].rpt = tim->tc.rptfld;
    if (newgop != 0) {
        rfld[idx].acc = 0;
    } else if (picatr->temp_ref == 0 && rfld[0].acc == -1) {
        rfld[0].acc = 0;
    } else {
        for (i = 0; i < 64; i++) {
            slot = (idx - i + 63) % 64;
            if (rfld[slot].rpt != -1) {
                rfld[idx].acc = rfld[slot].rpt + rfld[slot].acc;
                break;
            }
        }
    }
    tim->tc.field = rfld[idx].acc;

    if (picatr->pic_type == MPV_PTYPE_B && rfld[idx].rpt != 0) {
        slot = wk->ref[1]->picatr.temp_ref % 64;
        rfld[slot].acc = rfld[idx].rpt + rfld[idx].acc;
        wk->ref[1]->ttu.tc.field = rfld[slot].acc;
        sfmpv_UpdateFrmTtu(sfd, wk->ref[1]);
        sfmpv_SetFrmTime(sfd, wk->ref[1]);
    }
}

/* Works out the time of a frame, counted from the first picture (ttu0), from the frame's time code
 * again and keeps the latest one (ttu1). (PS2 0x1AE6A0) */
static void sfmpv_UpdateFrmTtu(SFD sfd, SFMPV_FRM *frm) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    Sint32 ncount;
    Sint32 tscale;

    SFTIM_Tc2Time(&frm->ttu.tc, &ncount, &tscale);
    frm->ttu.val = ncount - tim->ttu0.val;
    frm->ttu.unit = tscale;
    frm->ttu.valid = 1;
    if (tim->ttu1.val <= frm->ttu.val) {
        tim->ttu1 = frm->ttu;
    }
}

/* Once SFD_COND_REFORM_TC is set, replaces the current time code by the one sfmpv_DoReformTc works
 * out (from the PTS, or counted on from the last one). The condition is set here by a picture with
 * a PTS, before any GOP header or with repeat_first_field nonzero (-1 for MPEG-1, which does not
 * have it), and by a new GOP whose time code does not follow on from the last. (PS2 0x1AE770) */
static void sfmpv_ReformTc(SFD sfd, MPV_PICATR *picatr, Sint64 pts, Sint32 newgop) {
    Sint32 reform;

    reform = SFSET_GetCond(sfd, SFD_COND_REFORM_TC);
    if (reform == 0) {
        if (pts >= 0 || picatr->ngop == 0 || picatr->repeat_first_field != 0 ||
            (newgop != 0 && sfmpv_DetectTcErr(sfd, picatr))) {
            SFSET_SetCond(sfd, SFD_COND_REFORM_TC, 1);
            reform = 1;
        }
    }
    if (reform == 1) {
        sfmpv_DoReformTc(sfd, picatr, pts, newgop);
    }
}

/* Whether the time code of the new GOP does not follow on from that of the previous one: it is not
 * later than the previous time code or is later by at least SFD_COND_TCERR_SEC seconds. picatr is
 * not used. (PS2 0x1AE850) */
static Bool sfmpv_DetectTcErr(SFD sfd, MPV_PICATR *picatr) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFTIM_TTU *ttu1 = &tim->ttu1;
    SFTIM_TC tc;
    Sint32 now;
    Sint32 prev;
    Sint32 tscale;
    Sint32 limit;

    if (ttu1->valid == 0) {
        return FALSE;
    }
    tc = tim->tc;
    SFTIM_Tc2Time(&tc, &now, &tscale);
    SFTIM_Tc2Time(&ttu1->tc, &prev, &tscale);
    limit = tscale * SFSET_GetCond(sfd, SFD_COND_TCERR_SEC);
    if (now <= prev) {
        return TRUE;
    }
    if (now >= prev + limit) {
        return TRUE;
    }
    return FALSE;
}

/* Sets the current time code. With a PTS (newgop set, pts not negative) the time code is derived
 * from it; otherwise the time code continues from the last one (the one after it when a new GOP
 * began) or is zero when there is none yet and no seek work is attached. */
static void sfmpv_DoReformTc(SFD sfd, MPV_PICATR *picatr, Sint64 pts, Sint32 newgop) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    Sint32 type = picatr->frame_rate;
    Sint32 drop = picatr->tc_drop;
    Sint32 tmpref = picatr->temp_ref;

    if (newgop != 0 && pts >= 0) {
        sfmpv_Pts2Tc(pts, type, drop, tmpref, &tim->tc);
    } else if (tim->ttu1.valid == 0) {
        if (sfd->see.wk == NULL) {
            tim->tc.type = type;
            tim->tc.drop = 0;
            tim->tc.hour = 0;
            tim->tc.min = 0;
            tim->tc.sec = 0;
            tim->tc.frm = 0;
        } else {
            return;
        }
    } else if (newgop != 0) {
        sfmpv_NextTc(&tim->ttu1.tc, &tim->tc);
        tim->rfld[0].acc = tim->tc.field;
        /* As in the original, tmpref is used without the modulo 64 of sfmpv_CalcRepeatField. */
        tim->rfld[tmpref].acc = tim->tc.field;
    } else {
        tim->tc.type = tim->ttu1.tc.type;
        tim->tc.drop = tim->ttu1.tc.drop;
        tim->tc.hour = tim->ttu1.tc.hour;
        tim->tc.min = tim->ttu1.tc.min;
        tim->tc.sec = tim->ttu1.tc.sec;
        tim->tc.frm = tim->ttu1.tc.frm;
    }
}

/* The time code of a PTS (90 kHz): the field count at the picture rate less tmpref pictures (the
 * picture's temporal reference), split into hours, minutes, seconds and frames. Drop frame time
 * code at 29.97 and 59.94 Hz leaves out frames at the start of every minute but each tenth (the
 * constants of sfmpv_conv_29_97 and sfmpv_conv_59_94). */
static void sfmpv_Pts2Tc(Sint64 pts, Sint32 type, Sint32 drop, Sint32 tmpref, SFTIM_TC *tc) {
    Sint32 fps = sfmpv_fps_round[type];
    Sint32 rate = SFTIM_prate[type];
    Sint32 fields;
    const Sint32 *conv;
    Sint32 rest;
    Sint32 frames;
    Sint32 min;
    Sint32 tenmin;
    Sint32 sec;
    Sint32 frm;
    Sint32 sec_total;
    Sint32 min_total;
    Sint32 hour;

    fields = UTY_MulDivRound64(pts, rate * 2, SFMPV_PTS_TICKS_PER_KSEC);
    frames = (fields >> 1) - tmpref;
    tc->field = fields & 1;
    frames = frames > 0 ? frames : 0;
    tc->type = type;
    tc->drop = drop;
    if (drop != 0 && (rate == 29970 || rate == 59940)) {
        conv = rate == 29970 ? sfmpv_conv_29_97 : sfmpv_conv_59_94;
        hour = frames / conv[0];
        rest = frames % conv[0];
        tenmin = rest / conv[1];
        rest %= conv[1];
        if (rest < conv[2]) {
            min = 0;
            sec = rest / conv[5];
            frm = rest % conv[5];
        } else {
            rest -= conv[2];
            min = rest / conv[3] + 1;
            rest %= conv[3];
            if (rest < conv[4]) {
                sec = 0;
                frm = rest + conv[7];
            } else {
                rest -= conv[4];
                sec = rest / conv[5] + 1;
                frm = rest % conv[5];
            }
        }
        min += conv[6] * tenmin;
    } else {
        sec_total = frames / fps;
        frm = frames % fps;
        min_total = sec_total / 60;
        sec = sec_total % 60;
        hour = min_total / 60;
        min = min_total % 60;
    }
    tc->hour = hour;
    tc->min = min;
    tc->sec = sec;
    tc->frm = frm;
}

/* The time code one frame after src, with the repeated fields of src added. (PS2 0x1AEC20) */
static void sfmpv_NextTc(SFTIM_TC *src, SFTIM_TC *dst) {
    Sint32 fields;
    Sint32 type;
    Sint32 hour;
    Sint32 min;
    Sint32 sec;
    Sint32 frames;
    Sint32 field;
    Sint32 fps;

    type = src->type;
    fps = sfmpv_fps_round[type];
    fields = src->rptfld + src->field;
    frames = src->frm + src->frm2 + 1;
    frames += fields / 2;
    field = fields % 2;
    hour = src->hour;
    min = src->min;
    sec = src->sec;
    sec += frames / fps;
    frames %= fps;
    min += sec / 60;
    sec %= 60;
    hour += min / 60;
    min %= 60;
    if (src->drop != 0 && sec == 0 && min % 10 != 0 && (frames == 0 || frames == 1)) {
        frames = 2;
    }
    dst->type = type;
    dst->drop = src->drop;
    dst->hour = hour;
    dst->min = min;
    dst->sec = sec;
    dst->frm = frames;
    dst->field = field;
}

/* Takes the time of the first picture (ttu0) from the current time code. picatr is not used.
 * (PS2 0x1AED18) */
static void sfmpv_SetHeadTtu(SFD sfd, MPV_PICATR *picatr) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFTIM_TTU *ttu0 = &tim->ttu0;
    SFTIM_TC tc;
    Sint32 ncount;
    Sint32 tscale;

    if (ttu0->valid != 0) {
        return;
    }
    tc = tim->tc;
    tc.frm2 = 0;
    SFTIM_Tc2Time(&tc, &ncount, &tscale);
    ttu0->tc = tc;
    ttu0->val = ncount;
    ttu0->unit = tscale;
    ttu0->valid = 1;
}

/* Takes the time of the current picture (ttu3), counted from the first one, from the current time
 * code and keeps the latest one (ttu1). picatr is not used. (PS2 0x1AEDF8) */
static void sfmpv_SetDecTtu(SFD sfd, MPV_PICATR *picatr) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFTIM_TTU *ttu0 = &tim->ttu0;
    SFTIM_TTU *ttu1 = &tim->ttu1;
    SFTIM_TTU *ttu3 = &tim->ttu3;
    SFTIM_TC tc;
    Sint32 ncount;
    Sint32 tscale;

    tc = tim->tc;
    SFTIM_Tc2Time(&tc, &ncount, &tscale);
    ttu3->tc = tc;
    ttu3->val = ncount - ttu0->val;
    ttu3->unit = tscale;
    ttu3->valid = 1;
    if (ttu1->val <= ttu3->val) {
        *ttu1 = *ttu3;
    }
}

/* The time code of a picture: the GOP time code of its attributes with the temporal reference as
 * frm2 and the fields shown again as rptfld. (PS2 0x1AEF40) */
static void sfmpv_ReadTcode(MPV_PICATR *picatr, SFTIM_TC *tc) {
    tc->type = picatr->frame_rate;
    tc->drop = picatr->tc_drop;
    tc->hour = picatr->tc_hour;
    tc->min = picatr->tc_min;
    tc->sec = picatr->tc_sec;
    tc->frm = picatr->tc_pic;
    tc->frm2 = picatr->temp_ref;
    tc->rptfld = picatr->rptfld;
    tc->field = 0;
}

/* Takes the stream information from the first sequence header and sets the frame buffers up for it;
 * does nothing when the information is there already. Returns an error code, 0 when there is none.
 * (PS2 0x1AEF90) */
static Sint32 sfmpv_FirstPicAtr(SFD sfd, MPV mpv, MPV_PICATR *picatr, SJCK *ck) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    SFD_MVINF *vid = &sfd->mvinf;
    Sint32 bitrate;
    Sint32 bufsiz;
    Sint32 delay;
    Sint32 delay_bytes;
    Sint32 ringsiz;

    if (vid->bitrate != 0) {
        return 0;
    }
    if (MPV_GetBitRate(mpv, &bitrate) != 0) {
        return SFLIB_SetErr(sfd, SFMPV_ERR_BITRATE);
    }
    MPV_GetVbvBufSiz(mpv, &bufsiz, &delay, &delay_bytes);
    if (SFSET_GetCond(sfd, SFD_COND_USE_VBVSIZ) == 0) {
        wk->vbvsiz = 0;
    } else {
        ringsiz = SFBUF_GetRingBufSiz(sfd, SFBUF_VIDEO);
        if (delay_bytes == -1) {
            delay_bytes = bufsiz;
        }
        wk->vbvsiz = SFMPV_MIN(delay_bytes, ringsiz);
    }
    sfmpv_SetMpvHd(sfd, bitrate, ck);
    sfmpv_SetMvInf(vid, bitrate, picatr, bufsiz);
    return sfmpv_ChkBufSiz(sfd, vid);
}

/* Fills the video header analysis for seeking from the first sequence header (ck is the first chunk
 * of the input) unless it is there already. (PS2 0x1AF0C0) */
static void sfmpv_SetMpvHd(SFD sfd, Sint32 bitrate, SJCK *ck) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFSEE_VHDR *vhdr;
    SFSEE_HDRDAT *dat;

    vhdr = sfmpv_GetHd(sfd);
    if (vhdr == NULL) {
        return;
    }
    if (vhdr->analyzed != 0) {
        return;
    }
    dat = &vhdr->hdr;
    dat->len = SFMPV_MIN(ck->len, (Sint32)sizeof(dat->data));
    MEM_Copy(dat->data, ck->data, dat->len);
    if (bitrate == SFMPV_BITRATE_VARIABLE) {
        vhdr->byterate = 0;
        vhdr->fixflg = 0;
    } else {
        vhdr->byterate = bitrate * 50;
        vhdr->fixflg = 1;
    }
    vhdr->ttu = tim->ttu0;
    vhdr->analyzed = 1;
}

/* Fills the stream information from the picture attributes. (PS2 0x1AF1E0) */
static void sfmpv_SetMvInf(SFD_MVINF *vid, Sint32 bitrate, MPV_PICATR *picatr, Sint32 bufsiz) {
    vid->width = picatr->width;
    vid->height = picatr->height;
    vid->mb_width = picatr->mb_width;
    vid->mb_height = picatr->mb_height;
    vid->picrate = picatr->frame_rate;
    vid->bitrate = bitrate;
    vid->vbvbufsiz = bufsiz;
}

/* Lays out the frame buffers for the stream's picture size (vid) in the memory the application
 * supplied: when the parameters give a base address (para.ta_base) for the decoded frames, as many
 * frames of this size as fit in the room of para.nfrm frames of the maximum size are laid out at it
 * and the reference frames at para.rfb_base; the frame objects take the buffers. Fails with error
 * 0xFF000F17 when the two reference frames of the size (laid out one frame size apart) do not fit
 * in the room of two of the maximum size or fewer than para.nfrm frames fit. Returns an error code,
 * 0 when there is none. The frame sizes are written out at every use, as the original computes them
 * each time; with a local for each of the two sizes the code differs. */
static Sint32 sfmpv_ChkBufSiz(SFD sfd, SFD_MVINF *vid) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    SFMPV_PARA *para = &wk->para;
    SFMPV_FRM *frm = wk->frm;
    Sint32 width = vid->width;
    Sint32 height = vid->height;
    Sint32 nfrm = para->nfrm;
    Sint32 limit;
    Sint32 size;
    Sint32 n;
    Sint32 num;
    Sint32 i;
    Uint8 *rfb;
    Uint8 *base;

    if (SFMPV_FRMSIZE(width, height) * 2 > SFMPV_FRMSIZE(para->width, para->height) * 2) {
        return SFLIB_SetErr(sfd, SFMPV_ERR_FRMSIZE);
    }

    if (para->ta_base == NULL) {
        n = nfrm;
    } else {
        limit = nfrm * SFMPV_FRMSIZE(para->width, para->height);
        size = SFMPV_FRMSIZE(width, height);
        /* As in the original, n ends at SFMPV_FRM_NUM + 1 when every frame fits, and the loop
         * below then writes one entry past the end of ta_adr. */
        for (n = 1; n <= SFMPV_FRM_NUM; n++) {
            if (size > limit) {
                n--;
                break;
            }
            size += SFMPV_FRMSIZE(width, height);
        }
        if (n < nfrm) {
            return SFLIB_SetErr(sfd, SFMPV_ERR_FRMSIZE);
        }

        rfb = para->rfb_base;
        base = para->ta_base;
        wk->rfb_adr[0] = rfb;
        wk->rfb_adr[1] = rfb + SFMPV_FRMSIZE(width, height);
        for (i = 0; i < n; i++) {
            wk->ta_adr[i] = base + i * SFMPV_FRMSIZE(width, height);
        }
    }

    SFMPV_CALC_YCC_PLANE(wk->rfb_adr[0], width, height, &wk->rfbuf[0]);
    SFMPV_CALC_YCC_PLANE(wk->rfb_adr[1], width, height, &wk->rfbuf[1]);
    if (sfd->prm.buffmt == SFD_BUFFMT_PLN_YCC420) {
        /* two frames are kept as the reference pictures */
        num = SFMPV_MIN(n, SFMPV_FRM_NUM - 2);
        wk->nfrm = num + 2;
        sfmpv_InitFrmObj(frm, wk->rfb_adr, 2);
        sfmpv_InitFrmObj(&frm[2], wk->ta_adr, num);
        wk->ref[0] = SFMPVF_AllocFrm(sfd);
        wk->ref[1] = SFMPVF_AllocFrm(sfd);
    } else {
        num = SFMPV_MIN(n, SFMPV_FRM_NUM);
        wk->nfrm = num;
        sfmpv_InitFrmObj(frm, wk->ta_adr, num);
    }
    return 0;
}

/* Decides whether the picture whose first slice is at the head of ck is skipped instead of
 * decoded and advances the picture state (sfmpv_UpdateDefect). Returns TRUE to skip. */
static Bool sfmpv_IsSkip(SFD sfd, SJCK *ck) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    MPV_PICATR *picatr = &wk->picatr;
    Sint32 pic_type;
    Bool skip;

    if (SFSET_GetCond(sfd, SFD_COND_HEAD_ANALY) == 1) {
        return TRUE;
    }
    if (SFSET_GetCond(sfd, SFD_COND_NEVER_SKIP) == 1) {
        return FALSE;
    }
    if (picatr->second_field != 0) {
        return wk->skipret;
    }
    pic_type = picatr->pic_type;
    if (sfmpv_IsSeekSkip(sfd)) {
        skip = TRUE;
    } else if (sfmpv_IsPtypeSkip(sfd, pic_type)) {
        skip = TRUE;
    } else if (sfmpv_IsEmptyBpic(sfd, pic_type, ck)) {
        skip = TRUE;
    } else if (sfmpv_IsDefect(sfd, pic_type)) {
        skip = TRUE;
    } else if (sfmpv_IsLate(sfd, pic_type)) {
        skip = TRUE;
    } else {
        skip = FALSE;
    }
    sfmpv_UpdateDefect(sfd, picatr, skip);
    return skip;
}

/* Whether the picture state calls for skipping this picture type. (PS2 0x1AF4C8) */
static Bool sfmpv_IsDefect(SFD sfd, Sint32 pic_type) {
    SFMPV_PICSTAT picstat = SFMPV_WK(sfd)->picstat;
    Bool skip = FALSE;

    switch (picstat) {
    case SFMPV_PICSTAT_SKIP_PB:
        if (pic_type == MPV_PTYPE_P || pic_type == MPV_PTYPE_B) {
            skip = TRUE;
        }
        break;
    case SFMPV_PICSTAT_SKIP_B:
        if (pic_type == MPV_PTYPE_B) {
            skip = TRUE;
        }
        break;
    case SFMPV_PICSTAT_SKIP_NONE:
        break;
    default:
        break;
    }
    return skip;
}

/* Advances the picture state (picstat) after the skip decision: a skipped I or P picture puts the
 * decoder in SFMPV_PICSTAT_SKIP_PB, each decoded one moves it one state on. A new GOP restarts at
 * SFMPV_PICSTAT_SKIP_NONE when closed_gop is set, else at SFMPV_PICSTAT_SKIP_PB when broken_link is
 * set (forced while there is no video start offset and SFD_COND_BROKEN_LINK is 1). (PS2
 * 0x1AF528) */
static void sfmpv_UpdateDefect(SFD sfd, MPV_PICATR *picatr, Bool skip) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    MPV hn = wk->mpv;
    SFMPV_PICSTAT state;
    Sint32 closed;
    Sint32 broken;

    state = wk->picstat;
    if (wk->newgop != 0) {
        MPV_GetLinkFlg(hn, &closed, &broken);
        if (closed == 1) {
            state = SFMPV_PICSTAT_SKIP_NONE;
        } else {
            if (SFD_TIM(sfd)->vofst.valid == 0 && SFSET_GetCond(sfd, SFD_COND_BROKEN_LINK) == 1) {
                broken = 1;
            }
            if (broken == 1) {
                state = SFMPV_PICSTAT_SKIP_PB;
            }
        }
    }
    if (skip == TRUE) {
        if (picatr->pic_type == MPV_PTYPE_I || picatr->pic_type == MPV_PTYPE_P) {
            state = SFMPV_PICSTAT_SKIP_PB;
        }
    } else if (state == SFMPV_PICSTAT_SKIP_PB) {
        state = SFMPV_PICSTAT_SKIP_B;
    } else if (state == SFMPV_PICSTAT_SKIP_B) {
        state = SFMPV_PICSTAT_SKIP_NONE;
    }
    wk->picstat = state;
}

/* Whether the picture to be decoded precedes the position the application asked to seek to: a seek
 * position is set, no video start offset has been taken yet and the picture's time is before it.
 * (PS2 0x1AF630) */
static Bool sfmpv_IsSeekSkip(SFD sfd) {
    SFSEE_REQ *req = &sfd->see.req;
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFTIM_TTU *ttu = &tim->ttu3;
    SFTIM_TTU *vofst = &tim->vofst;

    if (req->pos < 0) {
        return FALSE;
    }
    if (vofst->valid != 0) {
        return FALSE;
    }
    if (UTY_CmpTime(req->pos, req->unit, ttu->val, ttu->unit) != 0) {
        return FALSE;
    }
    return TRUE;
}

/* Whether pictures of this type are switched off: conditions 2, 3 and 4 hold the switch for I, P
 * and B pictures; pictures of any other type are skipped. (PS2 0x1AF680) */
static Bool sfmpv_IsPtypeSkip(SFD sfd, Sint32 pic_type) {
    Sint32 *cond = sfd->cond;
    Sint32 enabled;

    switch (pic_type) {
    case MPV_PTYPE_I:
        enabled = cond[SFD_COND_DEC_IPIC];
        break;
    case MPV_PTYPE_P:
        enabled = cond[SFD_COND_DEC_PPIC];
        break;
    case MPV_PTYPE_B:
        enabled = cond[SFD_COND_DEC_BPIC];
        break;
    default:
        return TRUE;
    }
    if (enabled == 0) {
        return TRUE;
    }
    return FALSE;
}

/* Whether the picture is empty (without coded macroblocks, as MPV_IsEmptyPpic and MPV_IsEmptyBpic
 * judge from the bytes of the picture), P and B pictures only and unless SFD_COND_DEC_EMPTY_BPIC is
 * set; counts the empty pictures found in the player information. (PS2 0x1AF6D0) */
static Bool sfmpv_IsEmptyBpic(SFD sfd, Sint32 pic_type, SJCK *ck) {
    SFD_MVINF *mvinf = &sfd->mvinf;
    SFD_PLYINF *plyinf = &sfd->plyinf;
    Bool empty;

    if (SFSET_GetCond(sfd, SFD_COND_DEC_EMPTY_BPIC) != 0) {
        return FALSE;
    }
    if (pic_type == MPV_PTYPE_B) {
        empty = MPV_IsEmptyBpic(ck->data, ck->len, mvinf->mb_width * mvinf->mb_height);
        if (empty) {
            plyinf->nskipemptyb++;
        }
        return empty;
    }
    if (pic_type == MPV_PTYPE_P) {
        empty = MPV_IsEmptyPpic(ck->data, ck->len, mvinf->mb_width * mvinf->mb_height);
        if (empty) {
            plyinf->nskipemptyp++;
        }
        return empty;
    }
    return FALSE;
}

/* Whether the picture is late. A check set with SFD_SetUsrIsSkipFn decides alone. Otherwise it is
 * late when the clock has passed its display time, for I and P pictures the expected time of the
 * next I picture, less the margin of sfmpv_GetDtime; at a speed of at most 1000 no more than
 * SFD_COND_MAX_SKIP pictures are skipped in a row. Only I pictures update the I picture times.
 * (PS2 0x1AF7B0) */
static Bool sfmpv_IsLate(SFD sfd, Sint32 pic_type) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    Sint32 ftime;
    Sint32 tunit;
    Sint32 ncount;
    Sint32 tscale;
    Sint32 num;
    Sint32 den;
    SFTIM_ISSKIPFN isskipfn;
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFTIM_TTU *vofst = &tim->vofst;
    SFTIM_TTU *ttu3 = &tim->ttu3;

    if (vofst->valid == 0) {
        ftime = 0;
    } else {
        ftime = tim->ctime + (ttu3->val - vofst->val);
    }
    isskipfn = tim->isskipfn;
    tunit = ttu3->unit;
    if (isskipfn != NULL) {
        return isskipfn(sfd, pic_type, ftime, tunit);
    }
    if (pic_type == MPV_PTYPE_I) {
        SFTIM_UpdateItime(tim, ftime);
    }
    if (pic_type == MPV_PTYPE_I || pic_type == MPV_PTYPE_P) {
        ftime = SFTIM_GetNextItime(tim, ftime);
    }
    if (SFTIM_GetSpeed(sfd) <= 1000 && wk->nskip >= sfd->cond[SFD_COND_MAX_SKIP]) {
        return FALSE;
    }
    SFTIM_GetTime(sfd, &ncount, &tscale);
    if (ncount < 0) {
        return FALSE;
    }
    sfmpv_GetDtime(sfd, pic_type, &num, &den);
    /* (sic) den is not checked for 0. */
    ftime -= tunit * num / den;
    if (UTY_CmpTime(ncount, tscale, ftime, tunit) != 0) {
        return FALSE;
    }
    wk->nskip++;
    return TRUE;
}

/* How long before its display time a picture counts as late: *num / *den seconds
 * (SFD_COND_DTIME). pic_type is not used. (PS2 0x1AF928) */
static void sfmpv_GetDtime(SFD sfd, Sint32 pic_type, Sint32 *num, Sint32 *den) {
    Sint32 *cond = sfd->cond;

    *den = cond[SFD_COND_DTIME_UNIT];
    *num = cond[SFD_COND_DTIME];
}

/* Skips the picture at the head of sj (the decoder reads past it without decoding it) and counts
 * it. Returns an error code, 0 when there is none. (PS2 0x1AF940) */
static Sint32 sfmpv_SkipFrm(SFD sfd, SJ sj) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    MPV hn = wk->mpv;
    MPV_PICATR *picatr = &wk->picatr;
    Sint32 flow;
    Sint32 ret;
    Sint32 err;

    sfmpv_SetSkipTtu(sfd);
    flow = SJRBF_GetFlowCnt(sj, 0, 1);
    ret = MPV_SkipFrmSj(hn, sj);
    flow = SJRBF_GetFlowCnt(sj, 0, 1) - flow;
    err = sfmpv_ChkMpvErr(sfd, ret, flow, SFMPV_ERR_SKIP);
    sfmpv_AddRtotSj(sfd, flow);
    if (err != 0) {
        return err;
    }
    if (picatr->second_field == 0) {
        wk->skipret = 1;
    }
    SFPLY_AddSkipPic(sfd, 1, picatr->pic_type);
    return 0;
}

/* Moves the start of the video (vstart) to the current picture (ttu3) when that is before the video
 * start offset (vofst). (PS2 0x1AFA30) */
static void sfmpv_SetSkipTtu(SFD sfd) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFTIM_TTU *ttu3 = &tim->ttu3;
    SFTIM_TTU *vstart = &tim->vstart;

    if (ttu3->val < tim->vofst.val) {
        *vstart = *ttu3;
    }
}

/* Decodes one picture from the stream joint into a frame: sets up the frame, runs the decoder, adds
 * decode time and MPV-reported counters to the statistics. If data was consumed, it completes the
 * frame (display time, counts, state). Of two field pictures, the first leaves the frame pending
 * and the second completes it. Returns an error code, 0 when there is none. */
static Sint32 sfmpv_DecodeFrm(SFD sfd, SJ sj) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    MPV mpv = wk->mpv;
    MPV_PICATR *picatr = &wk->picatr;
    SFLIB_ERRINF *errinf = &sfd->err;
    MPV_FRM para;
    SFMPV_FRM *frm;
    Sint32 ref_errcnt;
    Sint32 ref_rcvcnt;
    Sint64 start;
    Sint32 flow;
    Sint32 result;
    Sint32 err;

    if (sfmpv_SetFrmPara(sfd, picatr, &para, &frm) != 0) {
        return 0;
    }
    sfmpv_GetRefCnt(sfd, wk, &ref_errcnt, &ref_rcvcnt);
    sfmpv_CopyPicUsrInf(frm->picusr, &wk->picusr.cur);
    sfmpv_SetStartTtu(sfd);
    start = SFTMR_GetTmr();
    flow = SJRBF_GetFlowCnt(sj, 0, 1);
    result = MPV_DecodeFrmSj(mpv, sj, &para);
    flow = SJRBF_GetFlowCnt(sj, 0, 1) - flow;
    SFTMR_AddTsum(&sfd->tmrinf.dec[picatr->pic_type], SFTMR_GetTmr() - start);
    errinf->errcnt += para.errcnt;
    errinf->rcvcnt += para.rcvcnt;
    err = sfmpv_ChkMpvErr(sfd, result, flow, SFMPV_ERR_DECODE);
    sfmpv_AddRtotSj(sfd, flow);
    if (err != 0) {
        SFMPVF_FreeFrm(frm);
        return err;
    }
    if (flow > 0) {
        SFMPVF_SetGopStat(sfd, 0);
        sfmpv_SetFrmTtu(sfd, frm);
        frm->concat_cnt = wk->concat_cnt;
        frm->errcnt = para.errcnt + ref_errcnt + wk->tmpref_adj;
        frm->rcvcnt = para.rcvcnt + ref_rcvcnt;
        if (picatr->picture_structure != MPV_PSTRUCT_FRAME && wk->pendfrm == NULL) {
            wk->pendfrm = frm;
        } else {
            wk->pendfrm = NULL;
        }
        wk->skipret = 0;
        wk->dlmwait = 0;
        if (wk->pendfrm == NULL) {
            if (sfd->prm.buffmt == SFD_BUFFMT_PLN_YCC420 &&
                (picatr->pic_type == MPV_PTYPE_I || picatr->pic_type == MPV_PTYPE_P)) {
                SFMPVF_RefStbyFrm(frm);
            } else {
                SFMPVF_StbyFrm(frm);
            }
            MPV_GetDctCnt(mpv, &sfd->plyinf.dctcnt0, &sfd->plyinf.dctcnt1);
            wk->nskip = 0;
        }
        SFPLY_AddDecPic(sfd, 1, picatr->pic_type);
    } else if (wk->pendfrm == NULL) {
        SFMPVF_FreeFrm(frm);
    }
    return 0;
}

/* Takes the frame a picture is decoded into (the pending frame if there is one, otherwise a free
 * one; none free sets the flag in the player information and returns -1) and fills in the frame
 * parameter block for MPV_DecodeFrmSj: the picture attributes, the output frame and the two
 * reference frames the macroblocks predict from. I and P pictures (picture types 1 and 2) become
 * the newer reference and the previous one the older. */
static Sint32 sfmpv_SetFrmPara(SFD sfd, MPV_PICATR *picatr, MPV_FRM *para, SFMPV_FRM **frm) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    Sint32 width;
    Sint32 height;
    MPV_RFB *rfbuf;

    if (wk->pendfrm != NULL) {
        *frm = wk->pendfrm;
    } else {
        *frm = SFMPVF_AllocFrm(sfd);
        if (*frm == NULL) {
            sfd->plyinf.nofrm = 1;
            return -1;
        }
    }
    (*frm)->picatr = *picatr;
    (*frm)->pts = wk->pts;
    if (sfd->prm.buffmt == SFD_BUFFMT_PLN_YCC420) {
        if ((picatr->pic_type == MPV_PTYPE_I || picatr->pic_type == MPV_PTYPE_P) &&
            wk->pendfrm == NULL) {
            SFMPVF_EndRefFrm(wk->ref[0]);
            wk->ref[0] = wk->ref[1];
            wk->ref[1] = *frm;
        }
        width = picatr->width;
        height = picatr->height;
        SFMPV_CALC_YCC_PLANE(wk->ref[0]->buf, width, height, &para->rfb[0]);
        SFMPV_CALC_YCC_PLANE(wk->ref[1]->buf, width, height, &para->rfb[1]);
    } else {
        if (picatr->pic_type == MPV_PTYPE_I || picatr->pic_type == MPV_PTYPE_P) {
            wk->refidx[0] ^= 1;
            wk->refidx[1] ^= 1;
            wk->ref[1] = *frm;
        }
        rfbuf = wk->rfbuf;
        para->rfb[0] = rfbuf[wk->refidx[0]];
        para->rfb[1] = rfbuf[wk->refidx[1]];
    }
    para->buf = (*frm)->buf;
    para->picatr = &(*frm)->picatr;
    para->errcnt = 0;
    para->rcvcnt = 0;
    sfd->plyinf.nofrm = 0;
    return 0;
}

/* The error and recovery counts of the reference frames a P or B picture is predicted from, those
 * of a B picture added up; 0 for other pictures and when no decoded frames are kept as the
 * reference pictures (prm.buffmt other than SFD_BUFFMT_PLN_YCC420). (PS2 0x1B0068) */
static void sfmpv_GetRefCnt(SFD sfd, SFMPV_WORK *wk, Sint32 *errcnt, Sint32 *rcvcnt) {
    if (sfd->prm.buffmt == SFD_BUFFMT_PLN_YCC420) {
        switch (wk->picatr.pic_type) {
        case MPV_PTYPE_I:
        default:
            *errcnt = 0;
            *rcvcnt = 0;
            break;
        case MPV_PTYPE_P:
            *errcnt = wk->ref[0]->errcnt;
            *rcvcnt = wk->ref[0]->rcvcnt;
            break;
        case MPV_PTYPE_B:
            *errcnt = wk->ref[0]->errcnt + wk->ref[1]->errcnt;
            *rcvcnt = wk->ref[0]->rcvcnt + wk->ref[1]->rcvcnt;
            break;
        }
    } else {
        *errcnt = 0;
        *rcvcnt = 0;
    }
}

/* Fixes the video start offset (vofst) from the GOP time code of the first frame decoded. The time
 * code's frm2 is left out unless B pictures are skipped, by the picture state or by
 * SFD_COND_DEC_BPIC. (PS2 0x1B00F0) */
static void sfmpv_SetStartTtu(SFD sfd) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFTIM_TTU *ttu0 = &tim->ttu0;
    SFTIM_TTU *vofst = &tim->vofst;
    SFTIM_TC tc;
    Sint32 ncount;
    Sint32 tscale;
    SFTIM_TTU *ttu3 = &tim->ttu3;

    if (vofst->valid == 0) {
        tc = ttu3->tc;
        if (!sfmpv_IsDefect(sfd, 3) && !sfmpv_IsPtypeSkip(sfd, 3)) {
            tc.frm2 = 0;
        }
        SFTIM_Tc2Time(&tc, &ncount, &tscale);
        vofst->tc = tc;
        vofst->val = ncount - ttu0->val;
        vofst->unit = tscale;
        vofst->valid = 1;
    }
}

/* Gives a decoded frame the time of the current picture (ttu3) and its display time.
 * (PS2 0x1B0208) */
static void sfmpv_SetFrmTtu(SFD sfd, SFMPV_FRM *frm) {
    SFTIM_WORK *tim = SFD_TIM(sfd);

    frm->ttu = tim->ttu3;
    sfmpv_SetFrmTime(sfd, frm);
}

/* The display time of a decoded frame from its time (ttu): the time with the concatenation time
 * added to it and the offset of the video start taken off, and the latest time seen.
 * (PS2 0x1B02B0) */
static void sfmpv_SetFrmTime(SFD sfd, SFMPV_FRM *frm) {
    SFTIM_WORK *tim = SFD_TIM(sfd);

    frm->tunit = frm->ttu.unit;
    frm->ftime = tim->ctime + (frm->ttu.val - tim->vofst.val);
    frm->time_per_file = frm->ttu.val;
    frm->time = frm->ttu.val + tim->ctime;
    if (tim->dec_ftime < frm->ftime) {
        tim->dec_ftime = frm->ftime;
        tim->dec_ftunit = frm->tunit;
    }
}

/* Copies the user data of a picture. (PS2 0x1B05B8) */
static void sfmpv_CopyPicUsrInf(SFMPV_PICUSR *dst, SFMPV_PICUSR *src) {
    memcpy(dst->buf, src->buf, src->len);
    dst->len = src->len;
}

/* Discards the video input up to the next start code of the classes in mask (the start code
 * itself is kept) and counts the bytes: all of them as consumed, and as discarded as well when they
 * (the first three, or all of them when fewer) were not all zero. The ring buffer data is two
 * chunks, so a start code can straddle them; when none is found the last three bytes stay, as they
 * may begin one. Returns the number of bytes consumed. The offset of the start code is worked out
 * here, not by sfmpv_CalcDistance; the PlayStation 2 release does the same (0x1B0600). */
static Sint32 sfmpv_GoDdelim(SFD sfd, SJ sj, Sint32 mask) {
    SFBUF_RINF inf;
    Sint8 *p;
    Bool nonzero;
    Sint32 i;
    Sint32 nbyte;
    Sint32 cls;
    Sint8 *delim;

    if (SFBUF_RingGetRead(sfd, sfd->tr[SFMPV_TR].bufin, &inf) != 0) {
        return 0;
    }
    if (inf.ck1.len == 0) {
        return 0;
    }
    delim = sfmpv_SearchDelim(&inf, mask, &cls);
    if (delim == NULL) {
        nbyte = SFMPV_MAX(inf.ck1.len + inf.ck2.len - 3, 0);
    } else if (inf.ck1.data <= delim && delim < inf.ck1.data + inf.ck1.len) {
        nbyte = delim - inf.ck1.data;
    } else if (inf.ck2.data <= delim && delim < inf.ck2.data + inf.ck2.len) {
        nbyte = inf.ck1.len + (delim - inf.ck2.data);
    } else {
        nbyte = 0;
    }
    sfmpv_RingAddRead(sfd, nbyte);

    nonzero = FALSE;
    for (i = 0; i < SFMPV_MIN(nbyte, 3); i++) {
        if (i < inf.ck1.len) {
            p = inf.ck1.data + i;
        } else {
            p = inf.ck2.data + (i - inf.ck1.len);
        }
        if (*p != 0) {
            nonzero = TRUE;
            break;
        }
    }
    if (nonzero) {
        sfd->plyinf.video.discarded += nbyte;
    }
    sfd->plyinf.video.consumed += nbyte;
    return nbyte;
}

/* Consumes nbyte bytes of the video input ring. (PS2 0x1B0760) */
static void sfmpv_RingAddRead(SFD sfd, Sint32 nbyte) {
    SFBUF_RingAddRead(sfd, sfd->tr[SFMPV_TR].bufin, nbyte);
}

/* Updates the flow count of the video input ring. (PS2 0x1B0780) */
static void sfmpv_UpdateFlowCnt(SFD sfd) {
    SJ sj;
    Sint32 wcnt;
    Sint32 rcnt;

    SFBUF_RingGetSj(sfd, sfd->tr[SFMPV_TR].bufin, &sj);
    if (sj != NULL) {
        SFBUF_GetFlowCnt(sj, &wcnt, &rcnt);
        sfd->plyinf.video.supplied = SFBUF_UpdateFlowCnt(sfd->plyinf.video.supplied, wcnt);
    }
}

/* Creates the decoder handle for the video stream when video is switched on. After a player
 * reset the picture user data area saved by SFMPV_Destroy is handed back. */
static Sint32 SFMPV_Create(SFD sfd) {
    SFMPV_WORK *wk;
    MPV hn;
    Sint32 err;

    if (SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) == 0) {
        return 0;
    }
    wk = sfd->tr[SFMPV_TR].hn = &sfd->mpv;
    err = sfmpv_InitInf(sfd, wk);
    if (err != 0) {
        return err;
    }
    hn = MPV_Create();
    if (hn == NULL) {
        return SFLIB_SetErr(NULL, SFMPV_ERR_CREATE);
    }
    if (MPV_SetErrFunc(hn, sfmpv_ErrFn, sfd) != 0) {
        sfmpv_DestroySub(hn);
        return SFLIB_SetErr(NULL, SFMPV_ERR_SETERRFN);
    }
    MPV_SetCond(hn, MPV_COND_ERR_RECOVER, SFSET_GetCond(sfd, SFD_COND_ERR_RECOVER));
    MPV_SetCond(hn, 2, SFSET_GetCond(sfd, SFD_COND_MPV_COND2));
    MPV_SetCond(hn, MPV_COND_BUFFMT, sfd->prm.buffmt);
    wk->mpv = hn;
    if (SFPLY_GetResetFlg() != 0) {
        sfmpv_SetPicUsrBuf(sfd, sfmpv_picusr_pbuf, sfmpv_picusr_bufnum, sfmpv_picusr_buf1siz);
    }
    return 0;
}

/* Sets the work up from the saved resources: the decoder starts in the picture state
 * SFMPV_PICSTAT_SKIP_NONE with all frames free. */
static Sint32 sfmpv_InitInf(SFD sfd, SFMPV_WORK *wk) {
    int i; /* int: Sint32 counters add guards before the loops that the original lacks */

    if (sfmpv_CheckMpvPara() != 0) {
        return SFLIB_SetErr(NULL, SFMPV_ERR_PARA);
    }
    wk->para = sfmpv_para;
    memcpy(wk->rfb_adr, sfmpv_rfb_adr_tbl, sizeof(wk->rfb_adr));
    memcpy(wk->ta_adr, sfmpv_ta_adr_tbl, sizeof(wk->ta_adr));
    wk->mpv = NULL;
    wk->curfrm = NULL;
    wk->picstat = SFMPV_PICSTAT_SKIP_NONE;
    wk->dlmmask = MPV_DLM_END | MPV_DLM_SEQ;
    wk->refidx[0] = 0;
    wk->refidx[1] = 1;
    wk->termflg = 0;
    wk->gopstat = 0;
    wk->ref[0] = NULL;
    wk->ref[1] = NULL;
    wk->pendfrm = NULL;
    wk->skipret = 0;
    wk->dlmwait = 0;
    wk->tmpref_adj = 0;
    sfmpv_InitFrmObj(wk->frm, wk->ta_adr, SFMPV_FRM_NUM);
    wk->nskip = 0;
    wk->concat_cnt = 0;
    sfmpv_InitPicAtr(&wk->picatr);
    wk->last_ngop = -1;
    wk->newgop = 0;
    wk->vbvsiz = 0x7FFFFFFF;
    sfmpv_InitComplementPts(&wk->ptswk);
    sfmpv_InitPicUsr(&wk->picusr);
    for (i = 0; i < SFMPV_FRM_NUM; i++) {
        wk->frm[i].picusr = &wk->picusr.slot[i];
    }
    return 0;
}

/* Checks the parameters and buffers saved by SFD_SetMpvParaTbl: 0 when they describe a usable frame
 * pool, -1 otherwise. (PS2 0x1B0B30) */
static Sint32 sfmpv_CheckMpvPara(void) {
    Sint32 i;

    if (sfmpv_para.nfrm <= 0 || sfmpv_para.nfrm > SFMPV_FRM_NUM) {
        return -1;
    }
    if (sfmpv_para.rfb_base == NULL || sfmpv_para.ta_base == NULL) {
        for (i = 0; i < 2; i++) {
            if (sfmpv_rfb_adr_tbl[i] == NULL) {
                return -1;
            }
        }
        for (i = 0; i < sfmpv_para.nfrm; i++) {
            if (sfmpv_ta_adr_tbl[i] == NULL) {
                return -1;
            }
        }
    }
    return 0;
}

/* Sets n decoded frames to their initial state, each with its frame buffer. (PS2 0x1B0BF8) */
static void sfmpv_InitFrmObj(SFMPV_FRM *frm, void **buf, Sint32 n) {
    Sint32 i;

    for (i = 0; i < n; i++, frm++) {
        frm->stat = SFMPV_FRM_FREE;
        frm->lock = 0;
        SFTIM_InitTtu(&frm->ttu, 0);
        frm->buf = buf[i];
        frm->ftime = 0;
        frm->tunit = 1;
        frm->errcnt = 0;
        frm->rcvcnt = 0;
        frm->concat_cnt = 0;
        frm->time_per_file = 0;
        frm->time = 0;
        frm->frmid = -1;
        sfmpv_InitPicAtr(&frm->picatr);
    }
}

/* Marks every member of the picture attributes as unknown. (PS2 0x1B0CA8) */
static void sfmpv_InitPicAtr(MPV_PICATR *picatr) {
    UTY_MemsetDword(picatr, -1, sizeof(MPV_PICATR) / 4);
}

/* Clears the picture user data bookkeeping. (PS2 0x1B0CC8) */
static void sfmpv_InitPicUsr(SFMPV_PICUSRINF *pu) {
    int i; /* int: a Sint32 counter adds a guard before the loop that the original lacks */

    pu->buf = NULL;
    pu->num = 0;
    pu->siz = 0;
    pu->cur.buf = NULL;
    pu->cur.len = 0;
    for (i = 0; i < SFMPV_FRM_NUM; i++) {
        pu->slot[i].buf = NULL;
        pu->slot[i].len = 0;
    }
}

/* Error callback of the MPV handle: reports every MPV error code except 0, -2 and -3. */
static void sfmpv_ErrFn(void *obj, Sint32 code) {
    switch (code) {
    case 0:
    case -2:
    case -3:
        break;
    default:
        SFLIB_SetErr((SFD)obj, code);
        break;
    }
}

/* Gives the decoder handle back, after saving the resources the application supplied. */
static Sint32 SFMPV_Destroy(SFD sfd) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    MPV hn = wk->mpv;

    if (hn == NULL) {
        return 0;
    }
    sfmpv_para = wk->para;
    memcpy(sfmpv_rfb_adr_tbl, wk->rfb_adr, sizeof(wk->rfb_adr));
    memcpy(sfmpv_ta_adr_tbl, wk->ta_adr, sizeof(wk->ta_adr));
    sfmpv_picusr_pbuf = wk->picusr.buf;
    sfmpv_picusr_bufnum = wk->picusr.num;
    sfmpv_picusr_buf1siz = wk->picusr.siz;
    if (sfmpv_DestroySub(hn) != 0) {
        return SFLIB_SetErr(sfd, SFMPV_ERR_DESTROY);
    }
    wk->mpv = NULL;
    return 0;
}

/* Destroys the decoder handle. (PS2 0x1B0EF0) */
static Sint32 sfmpv_DestroySub(MPV hn) {
    Sint32 ret;

    ret = MPV_Destroy(hn);
    return ret;
}

static Sint32 SFMPV_Standby(SFD sfd) {
    return 0;
}

static Sint32 SFMPV_Start(SFD sfd) {
    return 0;
}

static Sint32 SFMPV_Stop(SFD sfd) {
    return sfmpv_StopMpv(sfd);
}

/* The result of SFMPV_Stop: 0, whether the driver handle is set or not (an inferred function).
 *
 * Matching workaround: a test without effect in an inlined function. The original loads the handle,
 * compares it with zero and returns 0 without a branch (0x803F3B80). The compiler drops the second
 * of two equal constants, and with it the branch, only for variables of inlined functions; with the
 * same code in SFMPV_Stop itself both stay (6 instructions, the original has 4). The PlayStation 2
 * and Xbox releases return 0 without a test. Revisit if another build shows what depended on the
 * handle. */
static Sint32 sfmpv_StopMpv(SFD sfd) {
    Sint32 ret = 0;

    if (SFMPV_WK(sfd) == NULL) {
        ret = 0;
    }
    return ret;
}

static Sint32 SFMPV_Pause(SFD sfd) {
    return 0;
}

static Sint32 SFMPV_GetWrite(SFD sfd) {
    return SFLIB_SetErr(sfd, SFMPV_ERR_NOTSUPPORTED);
}

static Sint32 SFMPV_AddWrite(SFD sfd) {
    return SFLIB_SetErr(sfd, SFMPV_ERR_NOTSUPPORTED);
}

/* Hands out the next frame to display: its information (SFD_VFRM_INF, *inf) when the frame is due,
 * otherwise *inf is 0. With frame ids the frame also gets an id, returned in *id. */
static Sint32 SFMPV_GetRead(SFD sfd, SFD_VFRM_INF **inf, Sint32 *id) {
    SFTIM_WORK *tim = SFD_TIM(sfd);
    SFMPV_FRM *frm = SFMPVF_HoldFrm(sfd);
    Sint32 frmid;

    if (frm == NULL) {
        *inf = NULL;
        return 0;
    }
    sfmpv_SetFrmInf(sfd, frm, inf);
    tim->vterm = (*inf)->ftime;
    tim->vterm_unit = (*inf)->tunit;
    if (!SFTIM_IsGetFrmTime(sfd, *inf)) {
        *inf = NULL;
        return 0;
    }
    if (sfd->frmaccess == SFD_FRMACCESS_ID) {
        frmid = SFMPVF_GetNewFrmId(sfd);
        frm->frmid = frmid;
        *id = frmid;
    }
    return 0;
}

/* Fills in the picture information of the frame slot paired with frm, marks the slot as handed out
 * and makes frm the current frame. *out gets the information. */
static void sfmpv_SetFrmInf(SFD sfd, SFMPV_FRM *frm, SFD_VFRM_INF **out) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    MPV_PICATR *picatr = &frm->picatr;
    SFD_VFRM *vfrm = SFMPVF_SearchVfrmData(sfd, frm);

    *out = &vfrm->inf;
    vfrm->used = 1;
    wk->curfrm = frm;
    (*out)->width = picatr->width;
    (*out)->height = picatr->height;
    (*out)->mb_width = picatr->mb_width;
    (*out)->mb_height = picatr->mb_height;
    (*out)->pic_type = picatr->pic_type;
    (*out)->ftime = frm->ftime;
    (*out)->tunit = frm->tunit;
    (*out)->buffmt = sfd->prm.buffmt;
    (*out)->buf = frm->buf;
    (*out)->errcnt = frm->errcnt;
    (*out)->rcvcnt = frm->rcvcnt;
    (*out)->concat_cnt = frm->concat_cnt;
    (*out)->time_per_file = frm->time_per_file;
    (*out)->time = frm->time;
    (*out)->picusr = frm->picusr;
    (*out)->chromapos_h = picatr->chromapos_h;
    (*out)->chromapos_v = picatr->chromapos_v;
    if (picatr->chromapos_h == 0) {
        (*out)->frmcodec.videocodec = SFD_VIDEOCODEC_M2V;
    } else {
        (*out)->frmcodec.videocodec = SFD_VIDEOCODEC_M1V;
    }
    (*out)->frmcodec.frmm2v.pts = frm->pts;
    (*out)->frmcodec.frmm2v.picture_structure = picatr->picture_structure;
    (*out)->frmcodec.frmm2v.chroma_format = picatr->chroma_format;
    (*out)->frmcodec.frmm2v.bit_rate = picatr->bit_rate;
    (*out)->frmcodec.frmm2v.vbv_buffer_size = picatr->vbv_buffer_size;
    (*out)->frmcodec.frmm2v.display_horizontal_size = picatr->display_horizontal_size;
    (*out)->frmcodec.frmm2v.display_vertical_size = picatr->display_vertical_size;
    (*out)->frmcodec.frmm2v.progressive_frame = picatr->progressive_frame;
    (*out)->frmcodec.frmm2v.top_field_first = picatr->top_field_first;
    (*out)->frmcodec.frmm2v.repeat_first_field = picatr->repeat_first_field;
    (*out)->frmcodec.frmm2v.aspect_ratio_information = picatr->aspect_ratio_information;
    (*out)->frmcodec.frmm2v.constrained_parameters_flag = picatr->constrained_parameters_flag;
    (*out)->frmcodec.frmm2v.frame_rate_extension_n = picatr->frame_rate_extension_n;
    (*out)->frmcodec.frmm2v.frame_rate_extension_d = picatr->frame_rate_extension_d;
    (*out)->frmcodec.frmm2v.profile_and_level_indication = picatr->profile_and_level_indication;
    (*out)->frmcodec.frmm2v.progressive_sequence = picatr->progressive_sequence;
    (*out)->frmcodec.frmm2v.low_delay = picatr->low_delay;
    (*out)->frmcodec.frmm2v.video_format = picatr->video_format;
    (*out)->frmcodec.frmm2v.colour_description = picatr->colour_description;
    (*out)->frmcodec.frmm2v.colour_primaries = picatr->colour_primaries;
    (*out)->frmcodec.frmm2v.transfer_characteristics = picatr->transfer_characteristics;
    (*out)->frmcodec.frmm2v.matrix_coefficients = picatr->matrix_coefficients;
}

/* Takes back a frame handed out by SFMPV_GetRead once the application has displayed it. With frame
 * ids the frame is found by id, otherwise it must be the one handed out last. */
static Sint32 SFMPV_AddRead(SFD sfd, SFD_VFRM_INF *inf, Sint32 id) {
    Sint32 cs;
    Sint32 ret;

    SFLIB_LockCs(&cs);
    ret = sfmpv_AddReadSub(sfd, inf, id);
    SFLIB_UnlockCs(&cs);
    return ret;
}

/* The checks and the release of SFMPV_AddRead, inside its critical section. (PS2 0x1B1290) */
static Sint32 sfmpv_AddReadSub(SFD sfd, SFD_VFRM_INF *inf, Sint32 id) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    SFMPV_FRM *frm;
    SFD_VFRM *vfrm;

    if (sfd->frmaccess == SFD_FRMACCESS_ID) {
        frm = SFMPVF_SearchFrmObjFromId(sfd, id);
        if (frm == NULL) {
            return SFLIB_SetErr(sfd, SFMPV_ERR_FRM_ID);
        }
        vfrm = SFMPVF_SearchVfrmData(sfd, frm);
    } else {
        vfrm = sfmpv_GetVfrmDataFromFrmInf(sfd, inf);
        if (vfrm->used != 1) {
            return SFLIB_SetErr(sfd, SFMPV_ERR_FRM_UNUSED);
        }
        frm = SFMPVF_SearchFrmObj(sfd, inf);
        if (wk->curfrm != frm) {
            return SFLIB_SetErr(sfd, SFMPV_ERR_FRM_NOT_CURRENT);
        }
    }
    vfrm->used = 0;
    SFMPVF_EndDrawFrm(frm);
    return 0;
}

/* The frame record that holds the information handed to the application. The player is not used;
 * the PlayStation 2 function (0x1B13B8) takes the information in the second argument register. */
static SFD_VFRM *sfmpv_GetVfrmDataFromFrmInf(SFD sfd, SFD_VFRM_INF *inf) {
    return (SFD_VFRM *)((Uint8 *)inf - offsetof(SFD_VFRM, inf));
}

/* Prepares the decoder for a seek: decodes the header kept by the seek analysis and resets the
 * picture state and the delimiter mask. */
static Sint32 SFMPV_Seek(SFD sfd) {
    SFMPV_WORK *wk = SFMPV_WK(sfd);
    Bool analysed;
    Sint32 err;

    err = sfmpv_ReprocessShc(sfd, wk, &analysed);
    if (err != 0) {
        return err;
    }
    wk->picstat = SFMPV_PICSTAT_SKIP_PB;
    if (!analysed || SFSET_GetCond(sfd, SFD_COND_SEEK_GOP_DLM) == 0) {
        wk->dlmmask = MPV_DLM_END | MPV_DLM_SEQ;
    } else {
        wk->dlmmask = MPV_DLM_END | MPV_DLM_SEQ | MPV_DLM_GOP;
    }
    return 0;
}

/* Decodes the header data kept by the seek analysis; sets *analysed when it did. (PS2 0x1B1430) */
static Sint32 sfmpv_ReprocessShc(SFD sfd, SFMPV_WORK *wk, Bool *analysed) {
    SFSEE_VHDR *hdr;
    SFSEE_HDRDAT *dat;
    MPV hn;
    SJCK ck;
    Sint32 used;

    *analysed = FALSE;
    hdr = sfmpv_GetHd(sfd);
    if (hdr == NULL) {
        return 0;
    }
    if (hdr->analyzed == 0) {
        return 0;
    }
    hn = wk->mpv;
    SFD_TIM(sfd)->ttu0 = hdr->ttu;
    dat = &hdr->hdr;
    ck.data = dat->data;
    ck.len = dat->len;
    if (MPV_DecodePicAtr(hn, &ck, &used) != 0) {
        return SFLIB_SetErr(sfd, SFMPV_ERR_PICATR);
    }
    *analysed = TRUE;
    return 0;
}

/* The video header analysis of the seek work, or NULL when no seek work is attached or after a
 * concatenation (nconcat > 0). (PS2 0x1B1528) */
static SFSEE_VHDR *sfmpv_GetHd(SFD sfd) {
    SFSEE_WORK *see = sfd->see.wk;
    SFMPV_WORK *wk = SFMPV_WK(sfd);

    if (see == NULL) {
        return NULL;
    }
    if (wk->concat_cnt > 0) {
        return NULL;
    }
    return &see->vid;
}
