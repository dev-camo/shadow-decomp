/* CRI Sofdec MW player decoded frames (mwsfdfrm.c): the Sofdec header callback, the table of what
 * the headers said about the video, and mwPlyGetCurFrm / mwPlyRelCurFrm, which convert the
 * decoder's frame into the application's.
 *
 * Names follow the RE4 GameCube decompilation of the same file. This version differs from it: the
 * application's frame record has an extra field (x04), and the picture user data search and the
 * frame/field decision are part of the frame conversion.
 *
 * The original object also held player functions the linker removed. Their error texts remain
 * in .rodata between the surviving functions' texts, which fixes the order of the definitions
 * below. mwPlyIsNextFrmReady and mwsffrm_DecideFrmType are real functions reconstructed from the
 * code inlined into their callers; the stand-ins are marked.
 *
 * Most static functions exist only as inline expansions here. The PlayStation 2 release
 * (SLUS-21261) has the same Sofdec version compiled without automatic inlining and keeps them as
 * functions of their own; "PS2" at the end of a comment gives the address there. The names of
 * mwsffrm_AnalyTotalFrm and mwl_convBufFmtFromSFD are from an unstripped PS2 binary of Sonic
 * Heroes. That game has an older version of this file with these functions in the same order.
 * mwsffrm_AnalyFxType is an official symbol of the Resident Evil 4 build, at the same position. The
 * name of mwsffrm_GetCcs is inferred.
 */
#include <string.h>

#include "CRI/mwsfd.h"
#include "CRI/mwsfdsvm.h"
#include "CRI/sfh.h"
#include "CRI/sud.h"
#include "CRI/uty.h"

/* stream id of the video element stream in Sofdec headers */
#define MWSFFRM_VID_STMID 0xE0

/* size of the header block the header callback needs to analyse */
#define MWSFFRM_SFH_SIZE 0x800

/* Matching workaround: stand-in for a function of the original file that the linker removed:
 * mwPlyGetNumRemainFrm. Only its error text is known (the literal stays in .rodata at this
 * position); the body is not the original's. Never called. The same holds for each stand-in
 * below. Revisit when the stripped code is known. */
static void mwsffrm_StrippedNumRemainFrm(void) {
    MWSFSVM_Error("E409171: mwPlyGetNumRemainFrm: handle is invalid.");
}

/* The header callback's three queries. Without them the player and analyser exchange r30 and r31
 * in the callback, changing 17 of 118 words. Restoring just the colour, count or layout block
 * changes 15, 23 or 32 words respectively. Returning the colour comparison directly leaves 88
 * differences in 117 words, querying the count into maxfrm leaves 108 in 116, and returning from
 * the switch cases changes 25 of 118. */

/* Whether the header gives the video stream colour type 3. (PS2 0x19D350) */
static inline Bool mwsffrm_GetCcs(SFH sfh) {
    Sint32 exist;
    Sint32 coltype;
    Bool ccs = FALSE;

    if (SFH_IsExistStmId(sfh, MWSFFRM_VID_STMID, &exist) != TRUE || exist != TRUE) {
        return FALSE;
    }
    if (SFH_AnlyFtrColType(sfh, MWSFFRM_VID_STMID, &coltype) != TRUE) {
        return FALSE;
    }
    if (coltype == 3) {
        ccs = TRUE;
    }
    return ccs;
}

/* The header's number of frames, -1 when the query fails. (PS2 0x19CEE8) */
static inline Sint32 mwsffrm_AnalyTotalFrm(SFH sfh) {
    Sint32 num;

    if (SFH_AnlyMaxFrmNum(sfh, &num) != TRUE) {
        return -1;
    }
    return num;
}

/* Map the header's fxtype to a converter layout. Older headers can lack this field.
 * (PS2 0x19D080) */
static inline Sint32 mwsffrm_AnalyFxType(SFH sfh) {
    Sint32 type;
    Sint32 fxtype;

    if (SFH_AnlyFtrFxType(sfh, MWSFFRM_VID_STMID, &type) != TRUE) {
        return SFX_COMPO_YCC420PLN;
    }
    switch (type) {
    case 1:
        fxtype = SFX_COMPO_YCC420PLN_UPHALF;
        break;
    case 3:
        fxtype = SFX_COMPO_0x51;
        break;
    case 6:
        fxtype = SFX_COMPO_0x61;
        break;
    case 0:
    case 2:
    case 4:
    case 5:
    case 7:
    case 8:
    default:
        fxtype = SFX_COMPO_YCC420PLN;
        break;
    }
    return fxtype;
}

/* sfhds_SetHdrRaw calls this through SFHDS_HDRCB. Count every notification, including short
 * packets. Only a valid Sofdec header advances the eight-slot history. The player initializes
 * sfh_wr to zero and the counter must remain in the signed 32-bit range. */
static void mwsffrm_AnalySofdecHeader(void *obj, Uint8 *data, Sint32 size) {
    MWPLY mwply = obj;
    SFH sfh;
    Sint32 issfd;
    Sint32 ccs;
    Sint32 maxfrm;
    Sint32 fxtype;
    Sint32 wr;

    mwply->sfh_cnt++;
    if (size < MWSFFRM_SFH_SIZE || data == NULL) {
        return;
    }
    sfh = SFH_Create(data, size);
    if (sfh == NULL) {
        return;
    }
    if (SFH_IsSfdHeader(sfh, &issfd) != TRUE || issfd != TRUE) {
        SFH_Destroy(sfh);
        return;
    }

    ccs = mwsffrm_GetCcs(sfh);
    maxfrm = mwsffrm_AnalyTotalFrm(sfh);
    fxtype = mwsffrm_AnalyFxType(sfh);

    wr = mwply->sfh_wr;
    mwply->sfhinf[wr].no = mwply->sfh_cnt - 1;
    mwply->sfhinf[wr].ccs = ccs;
    mwply->sfhinf[wr].maxfrm = maxfrm;
    mwply->sfhinf[wr].fxtype = fxtype;
    mwply->sfhinf[wr].valid = 1;
    mwply->sfh_wr++;
    mwply->sfh_wr %= MWSFFRM_SFHINF_NUM;
    SFH_Destroy(sfh);
}

/* Installs the Sofdec header callback on the player's SFD handle. */
void MWSFFRM_SetShfCbFn(MWPLY mwply) {
    SFD sfd = mwply->sfd;

    SFD_SetCond(sfd, SFD_COND_HDRCB_FN, (Sint32)mwsffrm_AnalySofdecHeader);
    SFD_SetCond(sfd, SFD_COND_HDRCB_OBJ, (Sint32)mwply);
}

/* Empties the Sofdec header table; every slot starts with the default component layout. */
void MWSFFRM_InitSfhInfTable(MWPLY mwply) {
    Sint32 i;

    mwply->sfh_cnt = 0;
    mwply->sfh_cur = 0;
    mwply->sfh_wr = 0;
    for (i = 0; i < MWSFFRM_SFHINF_NUM; i++) {
        mwply->sfhinf[i].valid = 0;
        mwply->sfhinf[i].no = 0;
        mwply->sfhinf[i].ccs = 0;
        mwply->sfhinf[i].maxfrm = 0;
        mwply->sfhinf[i].fxtype = SFX_COMPO_YCC420PLN;
    }
}

/* Matching workaround: stand-ins, as above, for mwPlyGetNumSkipDisp and mwPlyGetNextPicUsr. */
static void mwsffrm_StrippedNumSkipDisp(void) {
    MWSFSVM_Error("E202231: mwPlyGetNumSkipDisp: handle is invalid.");
}

static void mwsffrm_StrippedNextPicUsr(void) {
    MWSFSVM_Error("E3122201: mwPlyGetNextPicUsr: handle is invalid.");
}

/* Whether the decoder has another frame ready; the frame skipping of mwPlyGetCurFrm asks it. */
Sint32 mwPlyIsNextFrmReady(MWPLY mwply) {
    SFD sfd;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122618: mwPlyIsNextFrmReady: handle is invalid.");
        return 0;
    }
    sfd = mwPlyGetSfdHn(mwply);
    if (sfd == NULL) {
        return 0;
    }
    return SFD_IsNextFrmReady(sfd);
}

/* Gives the frame mwPlyGetCurFrm handed out back to the decoder. */
void mwPlyRelCurFrm(MWPLY mwply) {
    SFD_VFRM_INF *frm;
    Sint32 ngetfrm;
    Sint32 nrelfrm;
    SFD sfd;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122615: mwPlyRelCurFrm: handle is invalid.");
        return;
    }
    frm = mwply->curfrm;
    ngetfrm = mwply->ngetfrm;
    nrelfrm = mwply->nrelfrm;
    if (mwply->frmapi == 0) {
        mwply->frmapi = 1;
    } else if (mwply->frmapi != 1) {
        MWSFSVM_Error("E4110902: Don't use another type get/rel frame API together.");
    }
    sfd = mwPlyGetSfdHn(mwply);
    if (ngetfrm > nrelfrm) {
        SFD_RelFrm(sfd, frm);
        mwply->nrelfrm++;
        mwply->ngetfrm = mwply->nrelfrm;
    }
}

/* Matching workaround: stand-ins, as above, for mwPlyRelFrm and mwl_convPtypeToSFD. */
static void mwsffrm_StrippedRelFrm(void) {
    MWSFSVM_Error("E410132: mwPlyRelFrm: handle is invalid.");
}

static void mwsffrm_StrippedConvPtypeToSFD(void) {
    MWSFSVM_Error("mwl_convPtypeToSFD : Invalid Ptype");
}

/* Plane addresses and strides of a planar YCC 4:2:0 frame buffer of the given size. */
void mwPlyCalcYccPlane(void *buf, Sint32 width, Sint32 height, MWSFD_YCCPLN *out) {
    MPV_RFB rfb;

    SFD_CalcYccPlane(buf, width, height, &rfb);
    out->y = rfb.pln[2];
    out->cb = rfb.pln[0];
    out->cr = rfb.pln[1];
    out->ywidth = rfb.ypitch;
    out->cbwidth = rfb.cpitch;
    out->crwidth = rfb.cpitch;
}

/* Frame type from the picture structure: 2 for field pictures and for frame pictures that are not
 * progressive, else 0. Not declared inline: as a static inline function its error text is pooled
 * after mwl_convPtypeFromSFD's. In the PlayStation 2 release this function returns the type and has
 * the caller's test for field division, too. (PS2 0x19C8A8) */
static void mwsffrm_DecideFrmType(SFD_VFRM_INF *vfrm, Sint32 *ftype) {
    *ftype = 0;
    switch (vfrm->frmcodec.frmm2v.picture_structure) {
    case MPV_PSTRUCT_FRAME:
        if (vfrm->frmcodec.frmm2v.progressive_frame == 0) {
            *ftype = 2;
        }
        break;
    case MPV_PSTRUCT_TOP:
    case MPV_PSTRUCT_BOTTOM:
        *ftype = 2;
        break;
    case 0:
    default:
        MWSFSVM_Error("E301271: mwsffrm_DecideFrmType() : Invalid Pstruct");
        break;
    }
}

/* Buffer format (SFD_VFRM_INF.buffmt to MWS_FRM.fmt, MwsfdBufFmt): 1, 2 or 3; everything else is 3.
 * (PS2 0x19C800) */
static inline Sint32 mwl_convBufFmtFromSFD(Sint32 ftype) {
    Sint32 ret;

    switch (ftype) {
    case 1:
        ret = 1;
        break;
    case 2:
        ret = 2;
        break;
    case 3:
        ret = 3;
        break;
    default:
        ret = 3;
        break;
    }
    return ret;
}

/* Picture type (SFD_VFRM_INF.pic_type to MWS_FRM.ptype): 1 to 4; others are reported and 1.
 * (PS2 0x19C840) */
static inline Sint32 mwl_convPtypeFromSFD(Sint32 ptype) {
    Sint32 ret;

    switch (ptype) {
    case 1:
        ret = 1;
        break;
    case 2:
        ret = 2;
        break;
    case 3:
        ret = 3;
        break;
    case 4:
        ret = 4;
        break;
    default:
        MWSFSVM_Error("mwl_convPtypeFromSFD : Invalid Ptype");
        ret = 1;
        break;
    }
    return ret;
}

/* Converts the decoder's frame record into the application's, including its picture user data and
 * the frame/field decision. */
static void mwl_convFrmInfFromSFD(MWPLY mwply, SFD_VFRM_INF *vfrm, MWS_FRM *frm) {
    Sint32 fno;
    Sint32 ftype;
    Sint32 ptype;
    SFD sfd;
    Sint32 scale;
    void *bufadr;
    Sint32 fps;
    Sint32 fno_per_file;
    MWSFD_PICUSR *pptr;
    MWSFD_PICUSR *noptr;
    Sint32 usrlen;
    Uint8 *usrptr;
    SFMPV_PICUSR *usr;
    Sint32 sulen;
    Uint8 *sudat;
    Uint8 *dat;
    Sint32 len;
    Sint32 fmt;
    Sint32 width;
    Sint32 height;
    Sint32 mb_width;
    Sint32 mb_height;
    Sint32 x34;
    Sint32 tunit;
    Sint32 x30;
    Sint32 x24;
    Sint32 x28;
    Sint32 gopno;

    sfd = mwply->sfd;
    bufadr = vfrm->buf;
    fmt = mwl_convBufFmtFromSFD(vfrm->buffmt);
    width = vfrm->width;
    height = vfrm->height;
    mb_width = vfrm->mb_width;
    mb_height = vfrm->mb_height;
    ptype = mwl_convPtypeFromSFD(vfrm->pic_type);
    x34 = vfrm->time;
    tunit = vfrm->tunit;
    x30 = vfrm->time_per_file;
    gopno = vfrm->concat_cnt;
    x24 = vfrm->errcnt;
    x28 = vfrm->rcvcnt;
    if (SFD_GetFps(sfd, &fps) != 0) {
        MWSFSVM_Error("E201301: MWSFD: GetFps failed.");
    }
    scale = tunit * 1000;
    fno = UTY_MulDiv(x34, fps, scale);
    fno_per_file = UTY_MulDiv(x30, fps, scale);
    noptr = &mwply->picusr;
    frm->bufadr = bufadr;
    frm->fmt = fmt;
    frm->width = width;
    frm->height = height;
    frm->x_mb = mb_width;
    frm->y_mb = mb_height;
    frm->ptype = ptype;
    frm->fps = fps;
    frm->fno = fno;
    frm->time = x34;
    frm->tunit = tunit;
    frm->concat_cnt = gopno;
    frm->fno_per_file = fno_per_file;
    frm->time_per_file = x30;
    frm->errcnt = x24;
    frm->rcvcnt = x28;

    pptr = mwply->picusr_ptr;
    usrptr = vfrm->picusr->buf;
    usrlen = vfrm->picusr->len;
    if (MWSFD_GetUsePicUsr() != 1) {
        frm->usrdat = NULL;
        frm->usrdatsize = 0;
    } else if (pptr == noptr) {
        frm->usrdat = NULL;
        frm->usrdatsize = 0;
    } else {
        if (usrptr != NULL && usrlen > 4) {
            usrptr += 4;
            usrlen -= 4;
        }
        frm->usrdat = usrptr;
        frm->usrdatsize = usrlen;
    }

    sudat = NULL;
    sulen = 0;
    usr = vfrm->picusr;
    usrptr = usr->buf;
    usrlen = usr->len;
    frm->sudat = NULL;
    frm->sud_size = 0;
    if (usrptr != NULL && usrlen > 4) {
        SUD_SearchSudDat(usrptr + 4, usrlen - 4, (void **)&sudat, &sulen);
    }
    if (sudat != NULL && sulen > 0) {
        frm->sudat = sudat;
        frm->sud_size = sulen;
    }

    len = frm->sud_size;
    dat = frm->sudat;
    /* Fields by the picture structure, or when the SUD record asks for field division. */
    mwsffrm_DecideFrmType(vfrm, &ftype);
    if (MWSFD_GetUsePicUsr() == 1 && SUD_AnalyTypeDivField(dat, len) == 1) {
        ftype = 2;
    }
    frm->ftype = ftype;
    memcpy(&frm->frmcodec, &vfrm->frmcodec, sizeof(frm->frmcodec));
}

/* Hands out the next decoded frame (bufadr NULL when there is none), first skipping frames that
 * are already late.
 *
 * Matching workaround: the handles are taken as void * and converted to typed locals, as in
 * mwPlySetOutVol. With typed parameters the handle and the frame record exchange registers
 * throughout the function (38 differing words). Revisit when the original public prototype is
 * known. */
void mwPlyGetCurFrm(void *obj, void *frmobj) {
    MWPLY mwply = obj;
    MWS_FRM *frm = frmobj;
    SFD sfd;
    void *vfrm;
    SFD_VFRM_INF *inf;
    Sint32 i;
    Sint32 nskip;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122614: mwPlyGetCurFrm: handle is invalid.");
        memset(frm, 0, sizeof(MWS_FRM));
        frm->bufadr = NULL;
        return;
    }
    if (mwply->frmapi == 0) {
        mwply->frmapi = 1;
    } else if (mwply->frmapi != 1) {
        MWSFSVM_Error("E4110902: Don't use another type get/rel frame API together.");
    }
    sfd = mwPlyGetSfdHn(mwply);
    if (sfd == NULL) {
        memset(frm, 0, sizeof(MWS_FRM));
        frm->bufadr = NULL;
        return;
    }

    SFD_GetFrm(sfd, &vfrm);
    if (vfrm != NULL && mwply->noskip == 0) {
        nskip = mwply->prm.nfrm_pool_wk;
        for (i = 0; i < nskip; i++) {
            if (mwPlyIsNextFrmReady(mwply) != 1) {
                break;
            }
            SFD_RelFrm(sfd, vfrm);
            mwply->nskipdisp++;
            SFD_GetFrm(sfd, &vfrm);
        }
    }

    if (vfrm != NULL) {
        mwply->ngetfrm++;
        mwply->curfrm = vfrm;
        /* Matching workaround: the frame is read through a typed copy of the void * that SFD_GetFrm
         * fills. With vfrm typed SFD_VFRM_INF * (passed as (void **)&vfrm) the function is 0x238
         * bytes instead of 0x220 and 48 words differ. Revisit with the original SFD_GetFrm
         * prototype. */
        inf = vfrm;
        mwply->picture_structure = inf->frmcodec.frmm2v.picture_structure;
        mwply->chroma_format = inf->frmcodec.frmm2v.chroma_format;
        mwply->progressive_frame = inf->frmcodec.frmm2v.progressive_frame;
        mwply->top_field_first = inf->frmcodec.frmm2v.top_field_first;
        mwply->repeat_first_field = inf->frmcodec.frmm2v.repeat_first_field;
        mwply->chromapos_h = inf->chromapos_h;
        mwply->chromapos_v = inf->chromapos_v;
        mwply->xa4 = 0;
        mwl_convFrmInfFromSFD(mwply, vfrm, frm);
        frm->frmid = frm->fno;
        mwply->sfh_cur = frm->concat_cnt;
        if (mwply->tag_no < frm->concat_cnt) {
            MWSFTAG_UpdateTagInf(mwply);
        }
        mwply->tag_no = frm->concat_cnt;
    } else {
        frm->bufadr = NULL;
    }
}

/* Matching workaround: stand-ins, as above, for mwPlyGetFrm, mwPlyGetFrmSync and
 * mwPlySetFrmSync. */
static void mwsffrm_StrippedGetFrm(void) {
    MWSFSVM_Error("E410131: mwPlyGetFrm: handle is invalid.");
}

static void mwsffrm_StrippedGetFrmSync(void) {
    MWSFSVM_Error("E2010801: mwPlyGetFrmSync: handle is invalid.");
}

static void mwsffrm_StrippedSetFrmSync(void) {
    MWSFSVM_Error("E1122629: mwPlySetFrmSync: handle is invalid.");
}
