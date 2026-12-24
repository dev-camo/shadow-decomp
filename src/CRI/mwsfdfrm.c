/* CRI Sofdec MW player (mwsfdfrm.c): hands the decoder's frames to the user and describes them, and
 * has the table of what the headers of the stream said about the video.
 *
 * The name of mwsffrm_SetSudDatInf is known from Xenoblade Chronicles. The names of
 * mwsffrm_CheckFrmApi, mwsffrm_AnalyNumVideoCh, mwsffrm_AnalyNumAudioCh and mwsffrm_AnalyColAdj are
 * inferred. */
#include <string.h>

#include "CRI/mwsfd.h"
#include "CRI/mwsfdsvm.h"
#include "CRI/sfh.h"
#include "CRI/sud.h"
#include "CRI/uty.h"

/* stream id of the video element stream in Sofdec headers */
#define MWSFFRM_VID_STMID 0xE0

/* size of the block with the Sofdec header */
#define MWSFFRM_SFH_SIZE 0x800

/* The start code in front of the user data of a picture. */
#define MWSFFRM_USRSC_SIZE 4

/* The two pairs of functions that take and give back frames (MWPLY_OBJ.frmapi). */
#define MWSFFRM_API_CURFRM 1 /* mwPlyGetCurFrm and mwPlyRelCurFrm */
#define MWSFFRM_API_FRM 2    /* mwPlyGetFrm and mwPlyRelFrm */

static void mwsffrm_CheckFrmApi(MWPLY_OBJ *mwply, Sint32 frmapi);
static void mwsffrm_CheckAinf(MWPLY_OBJ *mwply, MwsfdFrmObj *frm);
static void mwsffrm_SetPicUsrInf(MWPLY_OBJ *mwply, SFD_VFRM_INF *vfrm, MwsfdFrmObj *frm);
static Sint32 mwsffrm_CalcFrmCnt(Sint32 time, Sint32 fps, Sint32 tunit);
static MwsfdFrmType mwsffrm_DecideFrmType(MWPLY_OBJ *mwply, SFD_VFRM_INF *vfrm, void *sud_ptr,
                                          Sint32 sud_size);
static void mwsffrm_SaveFrmDetail(MWPLY_OBJ *mwply, SFD_VFRM_INF *vfrm);
static void mwsffrm_SetSudDatInf(MWPLY_OBJ *mwply, SFD_VFRM_INF *vfrm, MwsfdFrmObj *frm);
static Sint32 mwsffrm_AnalyTotalFrm(SFH sfh);
static Sint32 mwsffrm_AnalyFxType(SFH sfh);
static Sint32 mwsffrm_AnalyNumAudioCh(SFH sfh);
static Sint32 mwsffrm_AnalyNumVideoCh(SFH sfh);
static void mwsffrm_AnalySofdecHeader(void *obj, Uint8 *data, Sint32 size);
static Bool mwsffrm_AnalyColAdj(SFH sfh);

/* Selects whether mwPlyGetCurFrm skips late frames (MWSFD_FRMSYNC_*). (PS2 0x19C1A0) */
void mwPlySetFrmSync(MWPLY mwply, MwsfdFrmSync frmsync) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122629: mwPlySetFrmSync: handle is invalid.");
        return;
    }
    obj->frmsync = frmsync;
}

/* (PS2 0x19C1F8) */
MwsfdFrmSync mwPlyGetFrmSync(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E2010801: mwPlyGetFrmSync: handle is invalid.");
        return MWSFD_FRMSYNC_TIME;
    }
    return MWSFD_GetFrmSync(obj);
}

/* (PS2 0x19C248) */
MwsfdFrmSync MWSFD_GetFrmSync(MWPLY_OBJ *mwply) {
    return mwply->frmsync;
}

/* Takes the next decoded frame. Several frames can be taken at a time; *frmid receives the id with
 * which mwPlyRelFrm gives this one back. Returns FALSE when there is no frame. (PS2 0x19C250) */
Bool mwPlyGetFrm(MWPLY mwply, Sint32 *frmid, MwsfdFrmObj *frm) {
    MWPLY_OBJ *obj = mwply;
    SFD_VFRM_INF *vfrm;
    SFD sfd;

    memset(frm, 0, sizeof(MwsfdFrmObj));
    frm->bufadr = NULL;
    frm->frmid = -1;
    *frmid = -1;
    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E410131: mwPlyGetFrm: handle is invalid.");
        return FALSE;
    }
    mwsffrm_CheckFrmApi(obj, MWSFFRM_API_FRM);
    sfd = mwPlyGetSfdHn(mwply);
    if (sfd == NULL) {
        return FALSE;
    }
    if (SFD_GetFrmWithId(sfd, frmid, &vfrm) != TRUE) {
        return FALSE;
    }
    obj->curfrm = vfrm;
    mwsffrm_SaveFrmDetail(obj, vfrm);
    mwl_convFrmInfFromSFD(obj, vfrm, frm);
    frm->frmid = *frmid;
    obj->sfh_cur = frm->concat_cnt;
    mwsffrm_CheckAinf(obj, frm);
    return TRUE;
}

/* Takes the next decoded frame, first skipping frames that are already late; frm->bufadr is NULL
 * when there is none. mwPlyRelCurFrm gives the frame back. (PS2 0x19C358) */
void mwPlyGetCurFrm(MWPLY mwply, MwsfdFrmObj *frm) {
    MWPLY_OBJ *obj = mwply;
    SFD sfd;
    SFD_VFRM_INF *vfrm;
    Sint32 i;
    Sint32 nfrm;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122614: mwPlyGetCurFrm: handle is invalid.");
        memset(frm, 0, sizeof(MwsfdFrmObj));
        frm->bufadr = NULL;
        return;
    }
    mwsffrm_CheckFrmApi(obj, MWSFFRM_API_CURFRM);
    sfd = mwPlyGetSfdHn(mwply);
    if (sfd == NULL) {
        memset(frm, 0, sizeof(MwsfdFrmObj));
        frm->bufadr = NULL;
        return;
    }

    SFD_GetFrm(sfd, &vfrm);
    if (vfrm != NULL && obj->frmsync == MWSFD_FRMSYNC_TIME) {
        nfrm = obj->prm.nfrm_pool_wk;
        for (i = 0; i < nfrm; i++) {
            if (mwPlyIsNextFrmReady(mwply) != TRUE) {
                break;
            }
            SFD_RelFrm(sfd, vfrm);
            obj->nskipdisp++;
            SFD_GetFrm(sfd, &vfrm);
        }
    }

    if (vfrm != NULL) {
        obj->ngetfrm++;
        obj->curfrm = vfrm;
        mwsffrm_SaveFrmDetail(obj, vfrm);
        mwl_convFrmInfFromSFD(obj, vfrm, frm);
        frm->frmid = frm->fno;
        obj->sfh_cur = frm->concat_cnt;
        mwsffrm_CheckAinf(obj, frm);
    } else {
        frm->bufadr = NULL;
    }
}

/* A player has to use one of the two pairs of functions for all of its frames. (PS2 0x19C4C0) */
static void mwsffrm_CheckFrmApi(MWPLY_OBJ *mwply, Sint32 frmapi) {
    if (mwply->frmapi == 0) {
        mwply->frmapi = frmapi;
    } else if (mwply->frmapi != frmapi) {
        MWSFSVM_Error("E4110902: Don't use another type get/rel frame API together.");
    }
}

/* Looks for a new tag block when the frame is the first one of the next concatenated movie.
 * (PS2 0x19C508) */
static void mwsffrm_CheckAinf(MWPLY_OBJ *mwply, MwsfdFrmObj *frm) {
    if (mwply->tag_no < frm->concat_cnt) {
        MWSFTAG_UpdateTagInf(mwply);
    }
    mwply->tag_no = frm->concat_cnt;
}

/* Converts the decoder's description of a frame into the application's. (PS2 0x19C558) */
void mwl_convFrmInfFromSFD(MWPLY_OBJ *mwply, SFD_VFRM_INF *vfrm, MwsfdFrmObj *frm) {
    SFD sfd = mwply->sfd;
    Uint8 *bufadr;
    MwsfdBufFmt buffmt;
    Sint32 width;
    Sint32 height;
    Sint32 x_mb;
    Sint32 y_mb;
    MwsfdPtype ptype;
    Sint32 fps;
    Sint32 fno;
    Sint32 fno_per_file;
    Sint32 time;
    Sint32 tunit;
    Sint32 time_per_file;
    Sint32 errcnt;
    Sint32 rcvcnt;
    Sint32 concat_cnt;

    bufadr = vfrm->buf;
    buffmt = mwl_convBufFmtFromSFD(vfrm->buffmt);
    width = vfrm->width;
    height = vfrm->height;
    x_mb = vfrm->mb_width;
    y_mb = vfrm->mb_height;
    ptype = mwl_convPtypeFromSFD(vfrm->pic_type);
    time = vfrm->time;
    tunit = vfrm->tunit;
    time_per_file = vfrm->time_per_file;
    concat_cnt = vfrm->concat_cnt;
    errcnt = vfrm->errcnt;
    rcvcnt = vfrm->rcvcnt;
    if (SFD_GetFps(sfd, &fps) != 0) {
        MWSFSVM_Error("E201301: MWSFD: GetFps failed.");
    }
    fno = mwsffrm_CalcFrmCnt(time, fps, tunit);
    fno_per_file = mwsffrm_CalcFrmCnt(time_per_file, fps, tunit);

    frm->bufadr = bufadr;
    frm->buffmt = buffmt;
    frm->width = width;
    frm->height = height;
    frm->x_mb = x_mb;
    frm->y_mb = y_mb;
    frm->ptype = ptype;
    frm->fps = fps;
    frm->fno = fno;
    frm->time = time;
    frm->tunit = tunit;
    frm->concat_cnt = concat_cnt;
    frm->fno_per_file = fno_per_file;
    frm->time_per_file = time_per_file;
    frm->errcnt = errcnt;
    frm->rcvcnt = rcvcnt;
    mwsffrm_SetPicUsrInf(mwply, vfrm, frm);
    mwsffrm_SetSudDatInf(mwply, vfrm, frm);
    frm->frmtype = mwsffrm_DecideFrmType(mwply, vfrm, frm->sud_ptr, frm->sud_size);
    memcpy(&frm->frmcodec, &vfrm->frmcodec, sizeof(frm->frmcodec));
}

/* The user data of the picture, behind its start code. There is none unless the library was told to
 * capture it and the application gave the player a buffer for it. (PS2 0x19C738) */
static void mwsffrm_SetPicUsrInf(MWPLY_OBJ *mwply, SFD_VFRM_INF *vfrm, MwsfdFrmObj *frm) {
    Uint8 *usrdat = vfrm->picusr->buf;
    Sint32 usrdatsize = vfrm->picusr->len;
    MWSFD_PICUSR *picusr = mwply->picusr_ptr;
    MWSFD_PICUSR *inner_picusr = &mwply->picusr;

    if (MWSFD_GetUsePicUsr() != TRUE) {
        frm->usrdatptr = NULL;
        frm->usrdatsize = 0;
        return;
    }
    if (picusr == inner_picusr) {
        frm->usrdatptr = NULL;
        frm->usrdatsize = 0;
        return;
    }
    if (usrdat != NULL && usrdatsize > MWSFFRM_USRSC_SIZE) {
        usrdat += MWSFFRM_USRSC_SIZE;
        usrdatsize -= MWSFFRM_USRSC_SIZE;
    }
    frm->usrdatptr = usrdat;
    frm->usrdatsize = usrdatsize;
}

/* The number of the frame that is shown at the given time. (PS2 0x19C7D0) */
static Sint32 mwsffrm_CalcFrmCnt(Sint32 time, Sint32 fps, Sint32 tunit) {
    return UTY_MulDiv(time, fps, tunit * 1000);
}

/* The buffer format of SFD_VFRM_INF as that of MwsfdFrmObj. An unknown one is taken for planar
 * YCC 4:2:0. (PS2 0x19C800) */
MwsfdBufFmt mwl_convBufFmtFromSFD(Sint32 sfdfmt) {
    MwsfdBufFmt buffmt;

    switch (sfdfmt) {
    case SFD_BUFFMT_MB_YCC420:
        buffmt = MWSFD_BUFFMT_MB_YCC420;
        break;
    case SFD_BUFFMT_MB_ARGB8888:
        buffmt = MWSFD_BUFFMT_MB_ARGB8888;
        break;
    case SFD_BUFFMT_PLN_YCC420:
        buffmt = MWSFD_BUFFMT_PLN_YCC420;
        break;
    default:
        buffmt = MWSFD_BUFFMT_PLN_YCC420;
        break;
    }
    return buffmt;
}

/* The picture type of SFD_VFRM_INF.pic_type as that of MwsfdFrmObj.ptype. An unknown one is
 * reported and taken for an I picture. (PS2 0x19C840) */
MwsfdPtype mwl_convPtypeFromSFD(Sint32 sfdptype) {
    MwsfdPtype ptype;

    switch (sfdptype) {
    case MPV_PTYPE_I:
        ptype = MWSFD_PTYPE_I;
        break;
    case MPV_PTYPE_P:
        ptype = MWSFD_PTYPE_P;
        break;
    case MPV_PTYPE_B:
        ptype = MWSFD_PTYPE_B;
        break;
    case MPV_PTYPE_D:
        ptype = MWSFD_PTYPE_D;
        break;
    default:
        MWSFSVM_Error("mwl_convPtypeFromSFD : Invalid Ptype");
        ptype = MWSFD_PTYPE_I;
        break;
    }
    return ptype;
}

/* The frame is interlaced when it consists of field pictures, when its frame picture is not
 * progressive, or when the SUD record of the picture says so. (PS2 0x19C8A8) */
static MwsfdFrmType mwsffrm_DecideFrmType(MWPLY_OBJ *mwply, SFD_VFRM_INF *vfrm, void *sud_ptr,
                                          Sint32 sud_size) {
    MwsfdFrmType frmtype = MWSFD_FRMTYPE_UNKNOWN;

    switch (vfrm->frmcodec.frmm2v.picture_structure) {
    case MPV_PSTRUCT_FRAME:
        if (vfrm->frmcodec.frmm2v.progressive_frame == 0) {
            frmtype = MWSFD_FRMTYPE_INTERLACE;
        }
        break;
    case MPV_PSTRUCT_TOP:
    case MPV_PSTRUCT_BOTTOM:
        frmtype = MWSFD_FRMTYPE_INTERLACE;
        break;
    case 0:
    default:
        MWSFSVM_Error("E301271: mwsffrm_DecideFrmType() : Invalid Pstruct");
        break;
    }
    if (MWSFD_GetUsePicUsr() == TRUE && SUD_AnalyTypeDivField(sud_ptr, sud_size) == TRUE) {
        frmtype = MWSFD_FRMTYPE_INTERLACE;
    }
    return frmtype;
}

/* Keeps the details of the frame that the application's record does not have. (PS2 0x19C960) */
static void mwsffrm_SaveFrmDetail(MWPLY_OBJ *mwply, SFD_VFRM_INF *vfrm) {
    MWSFD_FRMDETAIL *detail = &mwply->frmdetail;

    detail->picture_structure = vfrm->frmcodec.frmm2v.picture_structure;
    detail->chroma_format = vfrm->frmcodec.frmm2v.chroma_format;
    detail->progressive_frame = vfrm->frmcodec.frmm2v.progressive_frame;
    detail->top_field_first = vfrm->frmcodec.frmm2v.top_field_first;
    detail->repeat_first_field = vfrm->frmcodec.frmm2v.repeat_first_field;
    detail->chromapos_h = vfrm->chromapos_h;
    detail->chromapos_v = vfrm->chromapos_v;
    detail->x1c = 0;
}

/* The SUD record in the user data of the picture. (PS2 0x19C9A8) */
static void mwsffrm_SetSudDatInf(MWPLY_OBJ *mwply, SFD_VFRM_INF *vfrm, MwsfdFrmObj *frm) {
    void *sud_ptr = NULL;
    Sint32 sud_size = 0;
    Uint8 *usrdat = vfrm->picusr->buf;
    Sint32 usrdatsize = vfrm->picusr->len;

    frm->sud_ptr = NULL;
    frm->sud_size = 0;
    if (usrdat != NULL && usrdatsize > MWSFFRM_USRSC_SIZE) {
        SUD_SearchSudDat(usrdat + MWSFFRM_USRSC_SIZE, usrdatsize - MWSFFRM_USRSC_SIZE, &sud_ptr,
                         &sud_size);
    }
    if (sud_ptr != NULL && sud_size > 0) {
        frm->sud_ptr = sud_ptr;
        frm->sud_size = sud_size;
    }
}

/* Plane addresses and strides of a planar YCC 4:2:0 frame buffer of the given size.
 * (PS2 0x19CA28) */
void mwPlyCalcYccPlane(Uint8 *bufptr, Sint32 width, Sint32 height, MwsfdYccPlane *ycc) {
    MPV_RFB rfb;

    SFD_CalcYccPlane(bufptr, width, height, &rfb);
    mwl_convYccPlaneFromSFD(&rfb, ycc);
}

/* The reverse of mwl_convPtypeFromSFD. (PS2 0x19CB68) */
Sint32 mwl_convPtypeToSFD(MwsfdPtype ptype) {
    Sint32 sfdptype;

    switch (ptype) {
    case MWSFD_PTYPE_I:
        sfdptype = MPV_PTYPE_I;
        break;
    case MWSFD_PTYPE_P:
        sfdptype = MPV_PTYPE_P;
        break;
    case MWSFD_PTYPE_B:
        sfdptype = MPV_PTYPE_B;
        break;
    case MWSFD_PTYPE_D:
        sfdptype = MPV_PTYPE_D;
        break;
    default:
        MWSFSVM_Error("mwl_convPtypeToSFD : Invalid Ptype");
        sfdptype = MPV_PTYPE_I;
        break;
    }
    return sfdptype;
}

/* (PS2 0x19CBD0) */
void mwl_convYccPlaneFromSFD(MPV_RFB *rfb, MwsfdYccPlane *ycc) {
    ycc->y_ptr = rfb->pln[2];
    ycc->cb_ptr = rfb->pln[0];
    ycc->cr_ptr = rfb->pln[1];
    ycc->y_width = rfb->ypitch;
    ycc->cb_width = rfb->cpitch;
    ycc->cr_width = rfb->cpitch;
}

/* Gives a frame of mwPlyGetFrm back. (PS2 0x19CC00) */
void mwPlyRelFrm(MWPLY mwply, Sint32 frmid) {
    MWPLY_OBJ *obj = mwply;
    SFD sfd;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E410132: mwPlyRelFrm: handle is invalid.");
        return;
    }
    mwsffrm_CheckFrmApi(obj, MWSFFRM_API_FRM);
    sfd = mwPlyGetSfdHn(mwply);
    SFD_RelFrmById(sfd, frmid);
}

/* Gives the frame of mwPlyGetCurFrm back. (PS2 0x19CC78) */
void mwPlyRelCurFrm(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;
    SFD_VFRM_INF *curfrm;
    Sint32 ngetfrm;
    Sint32 nrelfrm;
    SFD sfd;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122615: mwPlyRelCurFrm: handle is invalid.");
        return;
    }
    curfrm = obj->curfrm;
    ngetfrm = obj->ngetfrm;
    nrelfrm = obj->nrelfrm;
    mwsffrm_CheckFrmApi(obj, MWSFFRM_API_CURFRM);
    sfd = mwPlyGetSfdHn(mwply);
    if (ngetfrm > nrelfrm) {
        SFD_RelFrm(sfd, curfrm);
        obj->nrelfrm++;
        obj->ngetfrm = obj->nrelfrm;
    }
}

/* Whether the frame after the one shown at present is due as well. (PS2 0x19CD30) */
Bool mwPlyIsNextFrmReady(MWPLY mwply) {
    SFD sfd;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E1122618: mwPlyIsNextFrmReady: handle is invalid.");
        return FALSE;
    }
    sfd = mwPlyGetSfdHn(mwply);
    if (sfd == NULL) {
        return FALSE;
    }
    return SFD_IsNextFrmReady(sfd);
}

/* The user data of the next picture, behind its start code, before the frame is taken; NULL and 0
 * when that frame is not due yet. (PS2 0x19CDA0) */
void mwPlyGetNextPicUsr(MWPLY mwply, void **usrdatptr, Sint32 *usrdatsize) {
    SFD sfd;

    *usrdatptr = NULL;
    *usrdatsize = 0;
    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E3122201: mwPlyGetNextPicUsr: handle is invalid.");
        return;
    }
    sfd = mwPlyGetSfdHn(mwply);
    if (sfd == NULL) {
        return;
    }
    SFD_GetNextPicUsr(sfd, usrdatptr, usrdatsize);
    if (*usrdatsize >= MWSFFRM_USRSC_SIZE) {
        *usrdatsize -= MWSFFRM_USRSC_SIZE;
        *usrdatptr = (Uint8 *)*usrdatptr + MWSFFRM_USRSC_SIZE;
    }
}

/* The number of frames that mwPlyGetCurFrm has skipped. (PS2 0x19CE80) */
Sint32 mwPlyGetNumSkipDisp(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E202231: mwPlyGetNumSkipDisp: handle is invalid.");
        return 0;
    }
    return obj->nskipdisp;
}

/* The header's number of frames, -1 when the query fails. (PS2 0x19CEE8) */
static Sint32 mwsffrm_AnalyTotalFrm(SFH sfh) {
    Sint32 frmnum;

    if (SFH_AnlyMaxFrmNum(sfh, &frmnum) != TRUE) {
        return -1;
    }
    return frmnum;
}

/* Reads the members of the movie's description that come from the Sofdec header. The header is in
 * the second or third block of the file. (PS2 0x19CF18) */
void MWSFFRM_AnalyTotalFrmNum(Sint8 *buf, Sint32 bsize, MwsfdHdrInf *hdrinf) {
    SFH sfh;
    Sint32 issfd;
    Sint32 no;
    Sint32 ofst;

    hdrinf->frmnum = -1;
    if (bsize < MWSFFRM_SFH_SIZE || buf == NULL) {
        return;
    }
    for (no = 2; no < 4; no++) {
        ofst = (no - 1) * MWSFFRM_SFH_SIZE;
        sfh = SFH_Create(buf + ofst, bsize - ofst);
        if (sfh == NULL) {
            continue;
        }
        if (SFH_IsSfdHeader(sfh, &issfd) != TRUE || issfd != TRUE) {
            hdrinf->frmnum = -1;
            hdrinf->fxtype = -1;
            SFH_Destroy(sfh);
            continue;
        }
        hdrinf->frmnum = mwsffrm_AnalyTotalFrm(sfh);
        hdrinf->fxtype = mwsffrm_AnalyFxType(sfh);
        hdrinf->num_video_ch = mwsffrm_AnalyNumVideoCh(sfh);
        hdrinf->num_audio_ch = mwsffrm_AnalyNumAudioCh(sfh);
        SFH_Destroy(sfh);
        return;
    }
}

/* The composition mode that the header of the current frame gave. The two kinds of three alpha
 * values are both given as MWSFD_COMPO_ALPH3. (PS2 0x19D040) */
Sint32 mwPlyGetFxType(MWPLY mwply) {
    MWPLY_OBJ *obj = mwply;
    Sint32 fxtype = MWSFD_GetFxType(obj, obj->sfh_cur);

    if (fxtype == SFX_COMPO_ALPH3110 || fxtype == SFX_COMPO_ALPH3211) {
        fxtype = MWSFD_COMPO_ALPH3;
    }
    return fxtype;
}

/* The converter's composition mode for the header's fxtype, which older headers do not have.
 * (PS2 0x19D080) */
static Sint32 mwsffrm_AnalyFxType(SFH sfh) {
    Sint32 type;
    Sint32 fxtype;

    if (SFH_AnlyFtrFxType(sfh, MWSFFRM_VID_STMID, &type) != TRUE) {
        return SFX_COMPO_OPAQ;
    }
    switch (type) {
    case 1:
        fxtype = SFX_COMPO_ALPHFULL;
        break;
    case 3:
        fxtype = SFX_COMPO_ALPH3110;
        break;
    case 6:
        fxtype = SFX_COMPO_ALPH3211;
        break;
    case 0:
    case 2:
    case 4:
    case 5:
    case 7:
    case 8:
    default:
        fxtype = SFX_COMPO_OPAQ;
        break;
    }
    return fxtype;
}

/* The header's number of audio streams, -1 when the query fails. (PS2 0x19D0F0) */
static Sint32 mwsffrm_AnalyNumAudioCh(SFH sfh) {
    Sint32 num;

    if (SFH_AnlyNumElemAud(sfh, &num) != TRUE) {
        return -1;
    }
    return num;
}

/* The header's number of video streams, -1 when the query fails. (PS2 0x19D120) */
static Sint32 mwsffrm_AnalyNumVideoCh(SFH sfh) {
    Sint32 num;

    if (SFH_AnlyNumElemVid(sfh, &num) != TRUE) {
        return -1;
    }
    return num;
}

/* Empties the Sofdec header table; every slot starts with the opaque mode.
 * (PS2 0x19D150) */
void MWSFFRM_InitSfhInfTable(MWPLY_OBJ *mwply) {
    Sint32 i;

    mwply->sfh_cnt = 0;
    mwply->sfh_cur = 0;
    mwply->sfh_wr = 0;
    for (i = 0; i < MWSFFRM_SFHINF_NUM; i++) {
        mwply->sfhinf[i].valid = 0;
        mwply->sfhinf[i].no = 0;
        mwply->sfhinf[i].coladj = 0;
        mwply->sfhinf[i].maxfrm = 0;
        mwply->sfhinf[i].fxtype = SFX_COMPO_OPAQ;
    }
}

/* Installs the Sofdec header callback on the player's SFD handle. (PS2 0x19D1B8) */
void MWSFFRM_SetShfCbFn(MWPLY_OBJ *mwply) {
    SFD sfd = mwply->sfd;

    SFD_SetCond(sfd, SFD_COND_HDRCB_FN, (Sint32)mwsffrm_AnalySofdecHeader);
    SFD_SetCond(sfd, SFD_COND_HDRCB_OBJ, (Sint32)mwply);
}

/* The header callback (SFHDS_HDRCB). Every call is counted, also with a short block; only a valid
 * Sofdec header takes the next of the eight slots. (PS2 0x19D208) */
static void mwsffrm_AnalySofdecHeader(void *obj, Uint8 *data, Sint32 size) {
    MWPLY_OBJ *mwply = obj;
    SFH sfh;
    Sint32 issfd;
    Sint32 coladj;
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

    coladj = mwsffrm_AnalyColAdj(sfh);
    maxfrm = mwsffrm_AnalyTotalFrm(sfh);
    fxtype = mwsffrm_AnalyFxType(sfh);

    wr = mwply->sfh_wr;
    mwply->sfhinf[wr].no = mwply->sfh_cnt - 1;
    mwply->sfhinf[wr].coladj = coladj;
    mwply->sfhinf[wr].maxfrm = maxfrm;
    mwply->sfhinf[wr].fxtype = fxtype;
    mwply->sfhinf[wr].valid = 1;
    mwply->sfh_wr++;
    mwply->sfh_wr %= MWSFFRM_SFHINF_NUM;
    SFH_Destroy(sfh);
}

/* Whether the header gives the video stream colour type 3. (PS2 0x19D350) */
static Bool mwsffrm_AnalyColAdj(SFH sfh) {
    Sint32 exist;
    Sint32 coltype;
    Bool coladj = FALSE;

    if (SFH_IsExistStmId(sfh, MWSFFRM_VID_STMID, &exist) != TRUE || exist != TRUE) {
        return FALSE;
    }
    if (SFH_AnlyFtrColType(sfh, MWSFFRM_VID_STMID, &coltype) != TRUE) {
        return FALSE;
    }
    if (coltype == 3) {
        coladj = TRUE;
    }
    return coladj;
}

/* The number of decoded frames that are due and have not been taken, at most two.
 * (PS2 0x19D428) */
Sint32 mwPlyGetNumRemainFrm(MWPLY mwply) {
    SFD sfd;

    if (MWSFD_IsEnableHndl(mwply) != TRUE) {
        MWSFSVM_Error("E409171: mwPlyGetNumRemainFrm: handle is invalid.");
        return 0;
    }
    sfd = mwPlyGetSfdHn(mwply);
    if (sfd == NULL) {
        return 0;
    }
    return SFD_GetNumRemainFrm(sfd);
}
