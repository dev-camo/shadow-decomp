/* CRI Sofdec (sfd_hds.c): the header of a movie file: has the 0x800 bytes of the header packet read
 * by SFH and keeps the values in SFHDS_FHD. */
#include "CRI/sfd.h"
#include "CRI/sfh.h"

#include <stddef.h>

#define SFHDS_SFH_NUM 0x20
#define SFHDS_SFH_WORK_SIZE 0x204

/* kinds of streams (SFHDS_SetHdr) */
#define SFHDS_STMTYPE_PRVATE2 2

/* stream ids, and the start code of a private stream 2 packet */
#define SFHDS_STMID_PRVATE1 0xBD
#define SFHDS_STMID_PRVATE2 0xBF
#define SFHDS_STMID_AUDIO_MIN 0xC0
#define SFHDS_STMID_AUDIO_MAX 0xDF
#define SFHDS_STMID_VIDEO_MIN 0xE0
#define SFHDS_STMID_VIDEO_MAX 0xEF
#define SFHDS_PRVATE2_STARTCODE (0x100 | SFHDS_STMID_PRVATE2)

/* lengths of a pack header and of the two forms of a private stream 2 packet header */
#define SFHDS_PACKHD_LEN 12
#define SFHDS_PKETHD_LEN 6
#define SFHDS_PKETHD_EXTRA_LEN 2

typedef void (*SFHDS_HDRCB)(void *obj, Uint8 *data, Sint32 size);

/* the analyser's queries: about the file, and about one of its streams */
typedef Bool (*SFHDS_NFUNC)(SFH sfh, Sint32 *val);
typedef Bool (*SFHDS_SFUNC)(SFH sfh, Uint8 stmid, Sint32 *val);

static Uint8 sfhds_sfhlib_work[SFHDS_SFH_WORK_SIZE];

static Bool sfhds_IsPrvate2PketStart(const Uint8 *p);
static Sint32 sfhds_ReadLong(const Uint8 *p);
static Sint32 sfhds_SetHdrRaw(SFD sfd, Uint8 *data, Sint32 size);
static void sfhds_SetHdrSeek(SFD sfd);
static void sfhds_CopyFhd(SFHDS_FHD *dst, const SFHDS_FHD *src);
static SFHDS_FHD *sfhds_GetHd(SFD sfd);
static void sfhds_DoProcessHdr(SFH sfh, SFHDS_FHD *fhd);
static void sfhds_AnlyHead(SFH sfh, SFHDS_FHD *fhd);
static void sfhds_AnlySys(SFH sfh, SFHDS_SYS *sys);
static Sint32 sfhds_AnlyUsedStmid(SFH sfh, Sint32 first, Sint32 last);
static void sfhds_AnlyAudio(SFH sfh, Sint32 stmid, SFHDS_AUD *aud);
static void sfhds_AnlyVideo(SFH sfh, Sint32 stmid, SFHDS_VID *vid);
static Sint32 sfhds_CallN(SFH sfh, SFHDS_NFUNC func);
static Sint32 sfhds_CallS(SFH sfh, Sint32 stmid, SFHDS_SFUNC func);
static void sfhds_SetMvInf(SFD sfd);

/* Library init: gives the SFH analyser the work for its 32 objects. */
void SFHDS_Init(void) {
    SFH_Init(SFHDS_SFH_NUM, sfhds_sfhlib_work);
}

/* Library finish: finishes the SFH analyser. */
void SFHDS_Finish(void) {
    SFH_Finish();
}

/* Clears the header analysis (handle creation). */
void SFHDS_InitFhd(SFHDS_FHD *fhd) {
    fhd->valid = FALSE;
    fhd->ver_major = 0;
    fhd->ver_minor = 0;
    fhd->byterate = 0;
    fhd->rawsiz = 0;
}

/* Invalidates the header analysis (handle reset). */
void SFHDS_FinishFhd(SFHDS_FHD *fhd) {
    fhd->valid = FALSE;
    fhd->byterate = 0;
    fhd->rawsiz = 0;
}

/* Takes the payload of a packet; returns TRUE when it is a Sofdec header. *result is 1 only when
 * the header is newly stored. The buffer has to contain the packet header (6 bytes, 8 with the two
 * extra ones) and the pack header (12 bytes) in front of data. */
Bool SFHDS_SetHdr(SFD sfd, Sint32 type, Uint8 *data, Sint32 size, Sint32 *result) {
    *result = 0;
    if (type != SFHDS_STMTYPE_PRVATE2) {
        return FALSE;
    }
    data -= SFHDS_PKETHD_LEN;
    size += SFHDS_PKETHD_LEN;
    if (!sfhds_IsPrvate2PketStart(data)) {
        data -= SFHDS_PKETHD_EXTRA_LEN;
        size += SFHDS_PKETHD_EXTRA_LEN;
        if (!sfhds_IsPrvate2PketStart(data)) {
            return FALSE;
        }
    }
    data -= SFHDS_PACKHD_LEN;
    size += SFHDS_PACKHD_LEN;
    if (!SFHDS_IsSfdHeader(data, size)) {
        return FALSE;
    }
    *result = sfhds_SetHdrRaw(sfd, data, size);
    return TRUE;
}

/* Whether a private stream 2 packet starts at p. (PS2 0x1A9048) */
static Bool sfhds_IsPrvate2PketStart(const Uint8 *p) {
    return sfhds_ReadLong(p) == SFHDS_PRVATE2_STARTCODE;
}

/* Reads four bytes, the most significant one first. (PS2 0x1A9070) */
static Sint32 sfhds_ReadLong(const Uint8 *p) {
    Uint32 code;

    code = *p++;
    code <<= 8;
    code |= *p++;
    code <<= 8;
    code |= *p++;
    code <<= 8;
    code |= *p;
    return (Sint32)code;
}

/* Whether the bytes are a Sofdec header packet. (PS2 0x1A90A0) */
Bool SFHDS_IsSfdHeader(void *data, Sint32 size) {
    SFH sfh;
    Bool flag;

    sfh = SFH_Create(data, size);
    if (sfh == NULL) {
        return FALSE;
    }
    if (!SFH_IsSfdHeader(sfh, &flag)) {
        flag = FALSE;
    }
    SFH_Destroy(sfh);
    return flag;
}

/* Gives a Sofdec header packet to the user's callback (conditions 0x4B and 0x4C; the movie player's
 * mwsffrm_AnalySofdecHeader). The first header is also kept and analysed. Returns 1 when the header
 * is newly stored. */
static Sint32 sfhds_SetHdrRaw(SFD sfd, Uint8 *data, Sint32 size) {
    SFHDS_HDRCB cbfn;
    void *cbobj;
    Sint32 rawsiz;

    cbfn = (SFHDS_HDRCB)SFSET_GetCond(sfd, SFD_COND_HDRCB_FN);
    cbobj = (void *)SFSET_GetCond(sfd, SFD_COND_HDRCB_OBJ);
    if (cbfn != NULL) {
        cbfn(cbobj, data, size);
    }
    if (sfd->fhd.valid) {
        return 0;
    }
    rawsiz = (size < SFHDS_RAW_SIZE) ? size : SFHDS_RAW_SIZE;
    MEM_Copy(sfd->fhd.raw, data, rawsiz);
    sfd->fhd.rawsiz = rawsiz;
    SFHDS_ProcessHdr(&sfd->fhd);
    sfhds_SetMvInf(sfd);
    sfhds_SetHdrSeek(sfd);
    return 1;
}

/* Keeps a copy of the header analysis for the seek function. (PS2 0x1A91C0) */
static void sfhds_SetHdrSeek(SFD sfd) {
    SFHDS_FHD *seekhd;

    seekhd = sfhds_GetHd(sfd);
    if (seekhd != NULL) {
        sfhds_CopyFhd(seekhd, &sfd->fhd);
    }
}

/* Copies a header analysis. (PS2 0x1A9200) */
static void sfhds_CopyFhd(SFHDS_FHD *dst, const SFHDS_FHD *src) {
    *dst = *src;
}

/* After a reset: takes the header back from the seek function's copy and analyses it again. */
void SFHDS_ReprocessHdr(SFD sfd) {
    SFHDS_FHD *seekhd;

    seekhd = sfhds_GetHd(sfd);
    if (seekhd != NULL) {
        sfhds_CopyFhd(&sfd->fhd, seekhd);
        SFHDS_ProcessHdr(&sfd->fhd);
        sfhds_SetMvInf(sfd);
    }
}

/* Returns the seek function's copy of the header analysis, NULL when seeking is not set up or when
 * concatenated files are played. (PS2 0x1A9338) */
static SFHDS_FHD *sfhds_GetHd(SFD sfd) {
    if (sfd->see.wk == NULL) {
        return NULL;
    }
    if (SFMPS_GetConcatCnt(sfd) > 0) {
        return NULL;
    }
    return &sfd->see.wk->fhd;
}

/* Analyses the header packet that fhd holds. */
void SFHDS_ProcessHdr(SFHDS_FHD *fhd) {
    SFH sfh;

    sfh = SFH_Create(fhd->raw, fhd->rawsiz);
    if (sfh != NULL) {
        sfhds_DoProcessHdr(sfh, fhd);
        SFH_Destroy(sfh);
    }
}

/* Reads everything the player needs from the header. */
static void sfhds_DoProcessHdr(SFH sfh, SFHDS_FHD *fhd) {
    Bool is_sfd;
    Sint32 rate;
    Sint32 major;
    Sint32 minor;
    Sint32 ver;

    if (!SFH_IsSfdHeader(sfh, &is_sfd)) {
        is_sfd = FALSE;
    }
    if (!is_sfd) {
        return;
    }

    if (!SFH_AnlyHdrToolVer(sfh, &major, &minor)) {
        major = 0;
        minor = 0;
    }
    fhd->ver_major = major;
    fhd->ver_minor = minor;
    ver = fhd->ver_major * 100 + fhd->ver_minor;

    if (!SFH_AnlyByteRate(sfh, &rate)) {
        rate = 0;
    }
    if (ver < 110) {
        rate = -rate;
    }
    fhd->byterate = rate;

    sfhds_AnlyHead(sfh, fhd);
    sfhds_AnlySys(sfh, &fhd->sys);

    fhd->stmid_prv1 = sfhds_AnlyUsedStmid(sfh, SFHDS_STMID_PRVATE1, SFHDS_STMID_PRVATE1);
    fhd->stmid_prv2 = sfhds_AnlyUsedStmid(sfh, SFHDS_STMID_PRVATE2, SFHDS_STMID_PRVATE2);
    fhd->stmid_aud = sfhds_AnlyUsedStmid(sfh, SFHDS_STMID_AUDIO_MIN, SFHDS_STMID_AUDIO_MAX);
    fhd->stmid_vid = sfhds_AnlyUsedStmid(sfh, SFHDS_STMID_VIDEO_MIN, SFHDS_STMID_VIDEO_MAX);

    sfhds_AnlyAudio(sfh, fhd->stmid_aud, &fhd->aud);
    sfhds_AnlyVideo(sfh, fhd->stmid_vid, &fhd->vid);
    fhd->valid = TRUE;
}

/* Reads the sizes of the header and of the packs. (PS2 0x1A9548) */
static void sfhds_AnlyHead(SFH sfh, SFHDS_FHD *fhd) {
    fhd->hdrsiz = sfhds_CallN(sfh, SFH_AnlyHdrSiz);
    fhd->packtype = sfhds_CallN(sfh, SFH_AnlyPackType);
    fhd->pketsizlen = sfhds_CallN(sfh, SFH_AnlyPketSizLen);
    if (fhd->pketsizlen == -1) {
        fhd->pketsizlen = 2;
    }
    fhd->packsiz = sfhds_CallN(sfh, SFH_AnlyPackSiz);
}

/* Reads the numbers and maximum lengths of the streams. (PS2 0x1A95D8) */
static void sfhds_AnlySys(SFH sfh, SFHDS_SYS *sys) {
    sys->numelem_tot = sfhds_CallN(sfh, SFH_AnlyNumElemTot);
    sys->numelem_aud = sfhds_CallN(sfh, SFH_AnlyNumElemAud);
    sys->numelem_vid = sfhds_CallN(sfh, SFH_AnlyNumElemVid);
    sys->numelem_prv = sfhds_CallN(sfh, SFH_AnlyNumElemPrv);
    sys->maxplylen_aud = sfhds_CallN(sfh, SFH_AnlyMaxPlyLenAud);
    sys->maxplylen_vid = sfhds_CallN(sfh, SFH_AnlyMaxPlyLenVid);
    sys->maxfrmnum = sfhds_CallN(sfh, SFH_AnlyMaxFrmNum);
}

/* Returns the first stream id between first and last that the header lists, 0 when there is none.
 * (PS2 0x1A9690) */
static Sint32 sfhds_AnlyUsedStmid(SFH sfh, Sint32 first, Sint32 last) {
    Sint32 stmid;
    Bool exist;

    for (stmid = first; stmid <= last; stmid++) {
        if (SFH_IsExistStmId(sfh, stmid, &exist) && exist) {
            return stmid;
        }
    }
    return 0;
}

/* Reads the format of an audio stream. (PS2 0x1A9708) */
static void sfhds_AnlyAudio(SFH sfh, Sint32 stmid, SFHDS_AUD *aud) {
    if (stmid == 0) {
        return;
    }
    aud->codec = sfhds_CallS(sfh, stmid, SFH_AnlyElemCodecAud);
    aud->layer = sfhds_CallS(sfh, stmid, SFH_AnlyElemLayer);
    aud->chnum = sfhds_CallS(sfh, stmid, SFH_AnlyElemChNum);
    aud->smphz = sfhds_CallS(sfh, stmid, SFH_AnlyElemSmpHz);
}

/* Reads the format of a video stream and, if there is one, its block of features.
 * (PS2 0x1A97A0) */
static void sfhds_AnlyVideo(SFH sfh, Sint32 stmid, SFHDS_VID *vid) {
    Bool eff;

    vid->codec = sfhds_CallS(sfh, stmid, SFH_AnlyElemCodecVid);
    vid->bitrate = sfhds_CallS(sfh, stmid, SFH_AnlyElemBitRate);
    if (!SFH_AnlyElemPicSz(sfh, stmid, &vid->picw, &vid->pich)) {
        vid->picw = -1;
        vid->pich = -1;
    }
    vid->picrate = sfhds_CallS(sfh, stmid, SFH_AnlyElemPicRate);

    if (!SFH_IsEffFtrInf(sfh, stmid, &eff)) {
        eff = FALSE;
    }
    vid->ftr_eff = (eff != FALSE);
    if (eff) {
        vid->ftr_coltype = sfhds_CallS(sfh, stmid, SFH_AnlyFtrColType);
        vid->ftr_pictype = sfhds_CallS(sfh, stmid, SFH_AnlyFtrPicType);
        vid->ftr_fixflg = sfhds_CallS(sfh, stmid, SFH_AnlyFtrFixFlg);
        vid->ftr_shcfixflg = sfhds_CallS(sfh, stmid, SFH_AnlyFtrShcFixFlg);
        vid->ftr_expand = sfhds_CallS(sfh, stmid, SFH_AnlyFtrExpand);
        vid->ftr_gopn = sfhds_CallS(sfh, stmid, SFH_AnlyFtrGopN);
        vid->ftr_gopm = sfhds_CallS(sfh, stmid, SFH_AnlyFtrGopM);
    }
}

/* Makes a query about the file; -1 when the header does not tell. (PS2 0x1A9938) */
static Sint32 sfhds_CallN(SFH sfh, SFHDS_NFUNC func) {
    Sint32 val;

    return (func(sfh, &val) == FALSE) ? -1 : val;
}

/* Makes a query about a stream; -1 when the header does not tell. (PS2 0x1A9970) */
static Sint32 sfhds_CallS(SFH sfh, Sint32 stmid, SFHDS_SFUNC func) {
    Sint32 val;

    return (func(sfh, stmid, &val) == FALSE) ? -1 : val;
}

/* Publishes the numbers of streams. (PS2 0x1A99A8) */
static void sfhds_SetMvInf(SFD sfd) {
    SFHDS_SYS *sys = &sfd->fhd.sys;
    SFD_MVINF *mvinf = &sfd->mvinf;

    mvinf->numelem_aud = sys->numelem_aud;
    mvinf->numelem_vid = sys->numelem_vid;
    mvinf->numelem_prv = sys->numelem_prv;
}

/* Returns the version of the tool that made the file as one number (1.10: 110), 0 without a
 * header. */
Sint32 SFHDS_GetMuxVerNum(SFD sfd) {
    SFHDS_FHD *fhd = &sfd->fhd;

    if (!fhd->valid) {
        return 0;
    }
    return fhd->ver_major * 100 + fhd->ver_minor;
}

/* Returns the colour type of the video stream (3: needs a conversion of the colour space), -1 when
 * the header does not tell. */
Sint32 SFHDS_GetColType(SFD sfd) {
    SFHDS_FHD *fhd = &sfd->fhd;
    SFHDS_VID *vid = &fhd->vid;

    if (!fhd->valid) {
        return -1;
    }
    if (!vid->ftr_eff) {
        return -1;
    }
    return vid->ftr_coltype;
}
