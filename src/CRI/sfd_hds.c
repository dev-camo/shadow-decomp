/* CRI Sofdec: file header (SFD header packet) analysis and storage (sfd_hds.c). The 0x800-byte raw
 * header handed in by the input driver is parsed through the SFH analyser into SFHDS_FHD.
 *
 * The static functions exist only as inline expansions here. The PlayStation 2 release (SLUS-21261)
 * has the same Sofdec version compiled without automatic inlining and keeps sfhds_AnlyUsedStmid and
 * sfhds_ReadLong as functions of their own; "PS2" at the end of a comment gives the address there.
 * Their names and that of SFHDS_Finish are from an unstripped PS2 binary of Sonic Heroes. That game
 * has an older version of this file with its functions in the same order. sfhds_GetVerNum and
 * sfhds_SetHdrPkt have no counterpart there; their names are inferred. */
#include "CRI/sfd.h"
#include "CRI/sfh.h"

#define SFHDS_SFH_NUM 0x20
#define SFHDS_SFH_WORK_SIZE 0x204

typedef void (*SFHDS_HDRCB)(void *obj, Uint8 *data, Sint32 size);

static Uint8 sfhds_sfhlib_work[SFHDS_SFH_WORK_SIZE];

/* Matching workaround: a macro instead of a static helper (sfhds_GetHd in the PlayStation 2
 * release, 0x1A9338). The seek work's copy of the file header (0 unless the seek work is attached
 * and no concatenation is going on); the original has no out-of-line copy and a static helper
 * would be kept out of line by the dont_inline regions below. Written as the nested conditional
 * because `a || b ? 0 : x` changes the code (SFHDS_ReprocessHdr 188 bytes instead of 172). Revisit
 * when the original unit's inline settings are known. */
#define SFHDS_GET_SEE_FHD(sfd)                                                                     \
    ((sfd)->see.wk == 0 ? 0 : SFMPS_GetConcatCnt(sfd) > 0 ? 0 : &(sfd)->see.wk->fhd)

/* Colour type from the Sofdec header's video feature block (3 = needs colour-space conversion), -1
 * when no header / no features. */
Sint32 SFHDS_GetColType(SFD sfd) {
    SFHDS_FHD *fhd = &sfd->fhd;
    SFHDS_VID *vid = &fhd->vid;

    if (fhd->valid == 0) {
        return -1;
    }
    if (vid->ftr_eff != 0) {
        return vid->ftr_coltype;
    }
    return -1;
}

/* muxer tool version as one number (1.10 -> 110) */
static Sint32 sfhds_GetVerNum(SFHDS_FHD *fhd) {
    return fhd->ver_major * 100 + fhd->ver_minor;
}

/* Muxer tool version of the analysed header as major*100+minor, 0 when unknown. */
Sint32 SFHDS_GetMuxVerNum(SFD sfd) {
    if (sfd->fhd.valid != 0) {
        return sfhds_GetVerNum(&sfd->fhd);
    }
    return 0;
}

/* first stream id in [first, last] present in the header, 0 when none (PS2 0x1A9690) */
static Sint32 sfhds_AnlyUsedStmid(SFH sfh, Sint32 first, Sint32 last, Sint32 *exist) {
    Sint32 id;

    for (id = first; id <= last; id++) {
        if (SFH_IsExistStmId(sfh, id, exist) && *exist != 0) {
            return id;
        }
    }
    return 0;
}

void sfhds_DoProcessHdr(SFH sfh, SFHDS_FHD *fhd) {
    Sint32 ver;
    Sint32 is_sfd;
    Sint32 rate;
    Sint32 major;
    Sint32 minor;
    Sint32 ex_prv1;
    Sint32 ex_prv2;
    Sint32 ex_aud;
    Sint32 ex_vid;
    Sint32 eff;
    Sint32 hdrsiz;
    Sint32 packtype;
    Sint32 pketsizlen;
    Sint32 packsiz;
    Sint32 numtot;
    Sint32 numaud;
    Sint32 numvid;
    Sint32 numprv;
    Sint32 maxplyaud;
    Sint32 maxplyvid;
    Sint32 maxfrm;
    Sint32 acodec;
    Sint32 layer;
    Sint32 chnum;
    Sint32 smphz;
    Sint32 vcodec;
    Sint32 bitrate;
    Sint32 picrate;
    Sint32 coltype;
    Sint32 pictype;
    Sint32 fixflg;
    Sint32 shcfixflg;
    Sint32 expand;
    Sint32 gopn;
    Sint32 gopm;
    Sint32 id;
    Sint32 v_vcodec;
    Sint32 v_bitrate;
    Sint32 v_picrate;
    Sint32 v_coltype;
    Sint32 v_pictype;
    Sint32 v_fixflg;
    Sint32 v_shcfixflg;
    Sint32 v_expand;
    Sint32 v_gopn;
    Sint32 v_gopm;

    if (SFH_IsSfdHeader(sfh, &is_sfd) == 0) {
        is_sfd = 0;
    }
    if (is_sfd == 0) {
        return;
    }

    if (SFH_AnlyHdrToolVer(sfh, &major, &minor) == 0) {
        major = 0;
        minor = 0;
    }
    fhd->ver_major = major;
    fhd->ver_minor = minor;
    ver = sfhds_GetVerNum(fhd);

    if (SFH_AnlyByteRate(sfh, &rate) == 0) {
        rate = 0;
    }
    if (ver < 110) {
        rate = -rate;
    }
    fhd->byterate = rate;

    fhd->hdrsiz = (SFH_AnlyHdrSiz(sfh, &hdrsiz) == 0) ? -1 : hdrsiz;
    fhd->packtype = (SFH_AnlyPackType(sfh, &packtype) == 0) ? -1 : packtype;
    fhd->pketsizlen = (SFH_AnlyPketSizLen(sfh, &pketsizlen) == 0) ? -1 : pketsizlen;
    if (fhd->pketsizlen == -1) {
        fhd->pketsizlen = 2;
    }
    fhd->packsiz = (SFH_AnlyPackSiz(sfh, &packsiz) == 0) ? -1 : packsiz;
    fhd->numelem_tot = (SFH_AnlyNumElemTot(sfh, &numtot) == 0) ? -1 : numtot;
    fhd->numelem_aud = (SFH_AnlyNumElemAud(sfh, &numaud) == 0) ? -1 : numaud;
    fhd->numelem_vid = (SFH_AnlyNumElemVid(sfh, &numvid) == 0) ? -1 : numvid;
    fhd->numelem_prv = (SFH_AnlyNumElemPrv(sfh, &numprv) == 0) ? -1 : numprv;
    fhd->maxplylen_aud = (SFH_AnlyMaxPlyLenAud(sfh, &maxplyaud) == 0) ? -1 : maxplyaud;
    fhd->maxplylen_vid = (SFH_AnlyMaxPlyLenVid(sfh, &maxplyvid) == 0) ? -1 : maxplyvid;
    fhd->maxfrmnum = (SFH_AnlyMaxFrmNum(sfh, &maxfrm) == 0) ? -1 : maxfrm;

    if (SFH_IsExistStmId(sfh, 0xBD, &ex_prv1) && ex_prv1 != 0) {
        id = 0xBD;
    } else {
        id = 0;
    }
    fhd->stmid_prv1 = id;
    if (SFH_IsExistStmId(sfh, 0xBF, &ex_prv2) && ex_prv2 != 0) {
        id = 0xBF;
    } else {
        id = 0;
    }
    fhd->stmid_prv2 = id;
    fhd->stmid_aud = sfhds_AnlyUsedStmid(sfh, 0xC0, 0xDF, &ex_aud);
    fhd->stmid_vid = sfhds_AnlyUsedStmid(sfh, 0xE0, 0xEF, &ex_vid);

    id = fhd->stmid_aud;
    if (id != 0) {
        fhd->aud.codec = (SFH_AnlyElemCodecAud(sfh, id, &acodec) == 0) ? -1 : acodec;
        fhd->aud.layer = (SFH_AnlyElemLayer(sfh, id, &layer) == 0) ? -1 : layer;
        fhd->aud.chnum = (SFH_AnlyElemChNum(sfh, id, &chnum) == 0) ? -1 : chnum;
        fhd->aud.smphz = (SFH_AnlyElemSmpHz(sfh, id, &smphz) == 0) ? -1 : smphz;
    }

    id = fhd->stmid_vid;
    if (SFH_AnlyElemCodecVid(sfh, id, &vcodec) == 0) {
        v_vcodec = -1;
    } else {
        v_vcodec = vcodec;
    }
    fhd->vid.codec = v_vcodec;
    if (SFH_AnlyElemBitRate(sfh, id, &bitrate) == 0) {
        v_bitrate = -1;
    } else {
        v_bitrate = bitrate;
    }
    fhd->vid.bitrate = v_bitrate;
    if (SFH_AnlyElemPicSz(sfh, id, &fhd->vid.picw, &fhd->vid.pich) == 0) {
        fhd->vid.picw = -1;
        fhd->vid.pich = -1;
    }
    if (SFH_AnlyElemPicRate(sfh, id, &picrate) == 0) {
        v_picrate = -1;
    } else {
        v_picrate = picrate;
    }
    fhd->vid.picrate = v_picrate;
    if (SFH_IsEffFtrInf(sfh, id, &eff) == 0) {
        eff = 0;
    }
    fhd->vid.ftr_eff = (eff != 0);
    if (eff != 0) {
        /* each feature value goes through a v_ temporary in if/else form: conditional expressions
         * change sfhds_DoProcessHdr by 111 words */
        if (SFH_AnlyFtrColType(sfh, id, &coltype) == 0) {
            v_coltype = -1;
        } else {
            v_coltype = coltype;
        }
        fhd->vid.ftr_coltype = v_coltype;
        if (SFH_AnlyFtrPicType(sfh, id, &pictype) == 0) {
            v_pictype = -1;
        } else {
            v_pictype = pictype;
        }
        fhd->vid.ftr_pictype = v_pictype;
        if (SFH_AnlyFtrFixFlg(sfh, id, &fixflg) == 0) {
            v_fixflg = -1;
        } else {
            v_fixflg = fixflg;
        }
        fhd->vid.ftr_fixflg = v_fixflg;
        if (SFH_AnlyFtrShcFixFlg(sfh, id, &shcfixflg) == 0) {
            v_shcfixflg = -1;
        } else {
            v_shcfixflg = shcfixflg;
        }
        fhd->vid.ftr_shcfixflg = v_shcfixflg;
        if (SFH_AnlyFtrExpand(sfh, id, &expand) == 0) {
            v_expand = -1;
        } else {
            v_expand = expand;
        }
        fhd->vid.ftr_expand = v_expand;
        if (SFH_AnlyFtrGopN(sfh, id, &gopn) == 0) {
            v_gopn = -1;
        } else {
            v_gopn = gopn;
        }
        fhd->vid.ftr_gopn = v_gopn;
        if (SFH_AnlyFtrGopM(sfh, id, &gopm) == 0) {
            v_gopm = -1;
        } else {
            v_gopm = gopm;
        }
        fhd->vid.ftr_gopm = v_gopm;
    }
    fhd->valid = 1;
}

/* Matching workaround: #pragma dont_inline around SFHDS_ProcessHdr and sfhds_SetHdrRaw. Without it
 * they are inlined into their callers (with both regions removed SFHDS_ReprocessHdr is 208 bytes
 * instead of 172, sfhds_SetHdrRaw 352 instead of 324, SFHDS_SetHdr 548 instead of 280). Revisit
 * when the original unit's inline settings are known. */
#pragma dont_inline on
/* Parses the raw 0x800-byte header packet through the SFH analyser into the SFHDS_FHD fields
 * (stream counts and ids, audio codec/rate/channels, video size/rate/bitrate, feature block). */
void SFHDS_ProcessHdr(SFHDS_FHD *fhd) {
    SFH sfh;

    sfh = SFH_Create(fhd->raw, fhd->rawsiz);
    if (sfh != 0) {
        sfhds_DoProcessHdr(sfh, fhd);
        SFH_Destroy(sfh);
    }
}
#pragma dont_inline off

/* Re-parses the header kept in the seek work (after a reset) into the handle and refreshes the
 * element counts. */
void SFHDS_ReprocessHdr(SFD sfd) {
    SFHDS_FHD *src;

    src = SFHDS_GET_SEE_FHD(sfd);
    if (src != 0) {
        sfd->fhd = *src;
        SFHDS_ProcessHdr(&sfd->fhd);
        sfd->numelem_aud = sfd->fhd.numelem_aud;
        sfd->numelem_vid = sfd->fhd.numelem_vid;
        sfd->numelem_prv = sfd->fhd.numelem_prv;
    }
}

/* Matching workaround: as above (dont_inline). */
#pragma dont_inline on
/* A Sofdec header packet arrived from the demuxer: calls the header callback (cond 0x4B/0x4C:
 * the MW player's mwsffrm_AnalySofdecHeader), and on the first header copies up to 0x800 bytes
 * into the handle, parses it, publishes the element counts and mirrors it into the seek work. 1
 * = consumed. */
Sint32 sfhds_SetHdrRaw(SFD sfd, Uint8 *data, Sint32 size) {
    SFHDS_HDRCB cbfn;
    void *cbobj;
    Sint32 n;
    SFHDS_FHD *dst;

    cbfn = (SFHDS_HDRCB)SFSET_GetCond(sfd, SFD_COND_HDRCB_FN);
    cbobj = (void *)SFSET_GetCond(sfd, SFD_COND_HDRCB_OBJ);
    if (cbfn != 0) {
        cbfn(cbobj, data, size);
    }
    if (sfd->fhd.valid != 0) {
        return 0;
    }
    n = SFHDS_RAW_SIZE;
    if (size < SFHDS_RAW_SIZE) {
        n = size;
    }
    MEM_Copy(sfd->fhd.raw, data, n);
    sfd->fhd.rawsiz = n;
    SFHDS_ProcessHdr(&sfd->fhd);
    sfd->numelem_aud = sfd->fhd.numelem_aud;
    sfd->numelem_vid = sfd->fhd.numelem_vid;
    sfd->numelem_prv = sfd->fhd.numelem_prv;
    dst = SFHDS_GET_SEE_FHD(sfd);
    if (dst != 0) {
        *dst = sfd->fhd;
    }
    return 1;
}
#pragma dont_inline off

/* Whether the bytes are a Sofdec header packet (SFH_IsSfdHeader on a temporary analyser). Stripped
 * from the game; its copy inlined into SFHDS_SetHdr verifies the body. */
Bool SFHDS_IsSfdHeader(void *data, Sint32 size) {
    SFH sfh;
    Sint32 flag;

    sfh = SFH_Create(data, size);
    if (sfh == 0) {
        return 0;
    }
    if (SFH_IsSfdHeader(sfh, &flag) == 0) {
        flag = 0;
    }
    SFH_Destroy(sfh);
    return flag;
}

#define SFHDS_STARTCODE_PRV2 0x1BF

/* Read four bytes in stream order. Accumulate in an unsigned word so the high bit can be set.
 * (PS2 0x1A9070) */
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

/* Include the 12-byte pack header before the private stream 2 start code. */
static Bool sfhds_SetHdrPkt(SFD sfd, Uint8 *p, Sint32 len, Sint32 *result) {
    if (SFHDS_IsSfdHeader(p - 12, len + 12) == 0) {
        return 0;
    }
    *result = sfhds_SetHdrRaw(sfd, p - 12, len + 12);
    return 1;
}

/* Returns true for a Sofdec header. The caller supplies a writable result, set to 1 only when
 * the header is newly stored. For private stream 2, data starts at the payload and the same
 * buffer must contain the preceding 6- or 8-byte packet header and 12-byte pack header. The
 * full length including both headers must fit in Sint32. */
Bool SFHDS_SetHdr(SFD sfd, Sint32 type, Uint8 *data, Sint32 size, Sint32 *result) {
    *result = 0;
    if (type != 2) {
        return 0;
    }
    /* Try the short packet header first, then the one with two extra length bytes. */
    data -= 6;
    size += 6;
    if (sfhds_ReadLong(data) != SFHDS_STARTCODE_PRV2) {
        data -= 2;
        size += 2;
        if (sfhds_ReadLong(data) != SFHDS_STARTCODE_PRV2) {
            return 0;
        }
    }
    return sfhds_SetHdrPkt(sfd, data, size, result);
}

/* Invalidates the header analysis (handle reset). */
void SFHDS_FinishFhd(SFHDS_FHD *fhd) {
    fhd->valid = 0;
    fhd->byterate = 0;
    fhd->rawsiz = 0;
}

/* Clears the header analysis (handle creation). */
void SFHDS_InitFhd(SFHDS_FHD *fhd) {
    fhd->valid = 0;
    fhd->ver_major = 0;
    fhd->ver_minor = 0;
    fhd->byterate = 0;
    fhd->rawsiz = 0;
}

/* Library finish: finishes the SFH analyser. */
void SFHDS_Finish(void) {
    SFH_Finish();
}

/* Library init: gives the SFH analyser its 32 objects' work. */
void SFHDS_Init(void) {
    SFH_Init(SFHDS_SFH_NUM, sfhds_sfhlib_work);
}
