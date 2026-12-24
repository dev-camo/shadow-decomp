/* CRI MPV (mpv_hdec.c): decodes the headers (sequence, GOP, picture, slice) and the user data from
 * a joint; extensions are skipped. After a header its bytes go back to the joint as free room and
 * the rest of the chunk as data. */
#include <stdlib.h>
#include <string.h>

#include "CRI/cri_xpt.h"
#include "CRI/mpv.h"
#include "CRI/mpv_bit.h"
#include "CRI/sj.h"
#include "CRI/uty.h"

/* header types (MPV_OBJ.hdrtype, the MPV_SetUsrSj id) */
#define MPVHDEC_HDR_SEQ 1
#define MPVHDEC_HDR_GOP 2
#define MPVHDEC_HDR_PIC 3

typedef void (*MPVHDEC_MCFUNC)(MPV_OBJ *mpv);

typedef void (*MPVHDEC_SKIPFUNC)(MPV_OBJ *mpv, Sint32 n);

/* slice macroblock decoders by picture type */
static Sint32 (*const dec_mbs_func[5])(MPV_OBJ *mpv, SJ sj) = {
    NULL, MPVDEC_DecIpicMb, MPVDEC_DecPpicMb, MPVDEC_DecBpicMb, MPVDEC_DecDpicMb,
};

static MPVHDEC_SKIPFUNC skip_func[2][5];
static MPVHDEC_MCFUNC mc_intra_func[2][2][5];
static MPVHDEC_MCFUNC mc_forward_func[2][5];
static MPVHDEC_MCFUNC mc_backward_func[2][5];

/* motion compensation functions by [MPV_COND_BUFFMT != MPV_BUFFMT_PLN_YCC420][picture type],
 * the intra ones also by MPV_COND_IPIC_ONLY (MPVHDEC_Init) */
static MPVHDEC_MCFUNC mc_bidirect_func[2][5];

/* Byte position of the first bit not yet read after `nbit` bits of the window (rounded up to a
 * whole byte); the window words were loaded from the two words before ptr. MPVBIT_BYTEPTR
 * (mpv_bit.h) computes the same address from the current bit position. */
#define MPVHDEC_BYTEPOS(q, nbit) (q) = (Sint8 *)(ptr - 2) + (((nbit) + 7) >> 3)

/* Consumes the header bytes up to the reader position; uses the caller's reader locals `ptr` and
 * `bitpos` and its byte pointer `q`. */
#define MPVHDEC_FLUSH(mpv, sj)                                                                     \
    {                                                                                              \
        SJCK rest;                                                                                 \
        MPVHDEC_BYTEPOS(q, bitpos);                                                                \
        SJ_SplitChunk(&(mpv)->ck, q - (mpv)->ck.data, &(mpv)->ck, &rest);                          \
        SJ_PutChunk(sj, SJ_LIN_FREE, &(mpv)->ck);                                                  \
        SJ_UngetChunk(sj, SJ_LIN_DATA, &rest);                                                     \
    }

static Sint32 mpvhdec_GetCurDelim(SJ sj);
static Sint32 mpvhdec_GetCodec(MPV_OBJ *mpv, SJCK *ck);
static Sint32 mpvhdec_DecShcSj(MPV_OBJ *mpv, SJ sj);
static Sint32 mpvhdec_DecGscSj(MPV_OBJ *mpv, SJ sj);
static Sint32 mpvhdec_DecPscSj(MPV_OBJ *mpv, SJ sj);
static Sint32 mpvhdec_DecEscSj(MPV_OBJ *mpv, SJ sj, Sint32 hdr);
static Sint32 mpvhdec_DecUdscSj(MPV_OBJ *mpv, SJ sj, Sint32 hdr);
static Sint32 mpvhdec_AnalyUd(MPV_OBJ *mpv, Sint8 *buf, Sint32 len);
static Sint32 mpvhdec_DecSeqUdsc(MPV_OBJ *mpv, Char8 *buf, Sint32 len);
static Sint32 mpvhdec_RecoverSj(MPV_OBJ *mpv, Sint32 mask, SJ sj);
static void mpvhdec_DecSlice(MPV_OBJ *mpv, SJ sj);

/* Library init: the skip, intra, forward, backward and bidirectional motion compensation function
 * tables by picture type (only the mpv_umc.c functions are installed).
 */
void MPVHDEC_Init(void) {
    memset(skip_func, 0, sizeof(skip_func));
    memset(mc_intra_func, 0, sizeof(mc_intra_func));
    memset(mc_forward_func, 0, sizeof(mc_forward_func));
    memset(mc_backward_func, 0, sizeof(mc_backward_func));
    memset(mc_bidirect_func, 0, sizeof(mc_bidirect_func));
    skip_func[0][1] = MPVUMC_PpicSkipped;
    skip_func[0][2] = MPVUMC_PpicSkipped;
    skip_func[0][3] = MPVUMC_BpicSkipped;
    mc_intra_func[0][0][1] = MPVUMC_Intra;
    mc_intra_func[0][0][2] = MPVUMC_Intra;
    mc_intra_func[0][0][3] = MPVUMC_Intra;
    mc_intra_func[0][0][4] = MPVUMC_Intra;
    mc_intra_func[1][0][1] = MPVUMC_Intra;
    mc_intra_func[1][0][2] = MPVUMC_Intra;
    mc_intra_func[1][0][3] = MPVUMC_Intra;
    mc_intra_func[1][0][4] = MPVUMC_Intra;
    mc_forward_func[0][2] = MPVUMC_Forward;
    mc_forward_func[0][3] = MPVUMC_Forward;
    mc_backward_func[0][3] = MPVUMC_Backward;
    mc_bidirect_func[0][3] = MPVUMC_BiDirect;
}

/* Stream joint and notification callback that receive the user data of header type `id`. */
void MPV_SetUsrSj(MPV hn, Sint32 id, SJ sj, void (*func)(void *obj, Sint32 id), void *obj) {
    MPV_OBJ *mpv = hn;
    MPV_USRSJ *usr = &mpv->usr[id];

    usr->sj = sj;
    usr->func = func;
    usr->obj = obj;
}

/* Buffer that receives the user data of each picture header. */
void MPV_SetPicUsrBuf(MPV hn, Uint8 *buf, Sint32 bufsiz) {
    MPV_OBJ *mpv = hn;
    MPV_PICUSR *picusr = &mpv->picusr;

    picusr->buf = buf;
    picusr->bufsiz = bufsiz;
    picusr->len = 0;
}

/* The user data of the last picture header (buffer and length). */
void MPV_GetPicUsr(MPV hn, Uint8 **buf, Sint32 *len) {
    MPV_OBJ *mpv = hn;
    MPV_PICUSR *picusr = &mpv->picusr;

    if (buf != NULL) {
        *buf = picusr->buf;
    }
    if (len != NULL) {
        *len = picusr->len;
    }
}

/* Header pass of one picture: reads sequence, GOP and picture headers and user data and skips
 * extensions until the first slice, filling the picture attributes. A sequence end code ends it
 * with -2. mpvhdec_DecEscSj and mpvhdec_DecUdscSj get the kind of the last header as a third
 * argument. They do not use it here nor in the PlayStation 2 release.
 */
Sint32 MPV_DecodePicAtrSj(MPV hn, SJ sj) {
    MPV_OBJ *mpv = hn;
    SJCK ck;
    SJCK cur;
    Sint32 delim;
    Sint32 hdr;
    Sint32 ret;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, 0xFF03020C);
    }
    mpv->picusr.len = 0;
    hdr = 0;
    SJ_GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &ck);
    SJ_UngetChunk(sj, SJ_LIN_DATA, &ck);
    cur.data = ck.data;
    cur.len = ck.len;
    if (mpvhdec_GetCodec(mpv, &cur) == 2) {
        return MPVM2V_DecodePicAtr(mpv, sj);
    }
    for (;;) {
        ret = mpvhdec_RecoverSj(mpv, -1, sj);
        if (ret != 0) {
            return MPVERR_SetCode(mpv, ret);
        }
        delim = mpvhdec_GetCurDelim(sj);
        if (delim == 0 || (delim & (MPV_DLM_SLICE | MPV_DLM_SLICE1))) {
            break;
        }
        if (delim & MPV_DLM_END) {
            ret = -2;
            break;
        }
        switch (delim) {
        case MPV_DLM_SEQ:
            hdr = MPV_DLM_SEQ;
            mpvhdec_DecShcSj(mpv, sj);
            break;
        case MPV_DLM_GOP:
            hdr = MPV_DLM_GOP;
            mpvhdec_DecGscSj(mpv, sj);
            break;
        case MPV_DLM_PIC:
            hdr = MPV_DLM_PIC;
            mpvhdec_DecPscSj(mpv, sj);
            break;
        case MPV_DLM_EXT:
            mpvhdec_DecEscSj(mpv, sj, hdr);
            break;
        case MPV_DLM_UD:
            mpvhdec_DecUdscSj(mpv, sj, hdr);
            break;
        }
    }
    return ret;
}

/* The class of the start code at the reader position, 0 when fewer than four bytes are left.
 * (PS2 0x1971C8) */
static Sint32 mpvhdec_GetCurDelim(SJ sj) {
    SJCK ck;

    SJ_GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &ck);
    SJ_UngetChunk(sj, SJ_LIN_DATA, &ck);
    if (ck.len < 4) {
        return 0;
    }
    return MPV_CheckDelim(ck.data);
}

/* Decodes the headers in a memory chunk up to the first slice; *used receives the number of bytes
 * read. */
Sint32 MPV_DecodePicAtr(MPV hn, SJCK *ck, Sint32 *used) {
    Sint32 ret;
    SJ sj;

    sj = SJMEM_Create(ck->data, ck->len);
    if (sj == NULL) {
        return -1;
    }
    ret = MPV_DecodePicAtrSj(hn, sj);
    *used = ck->len - SJ_GetNumData(sj, SJ_LIN_DATA);
    SJ_Destroy(sj);
    return ret;
}

/* MPEG-1 (1) or MPEG-2 (2), decided once from the start code after the first sequence header.
 * (PS2 0x1972D8) */
static Sint32 mpvhdec_GetCodec(MPV_OBJ *mpv, SJCK *ck) {
    Sint8 *p;
    Sint32 delim;

    if (mpv->m2v_mode != 0) {
        return mpv->m2v_mode;
    }
    p = MPV_SearchDelim(ck->data, ck->len, MPV_DLM_SEQ);
    if (p == NULL) {
        return mpv->m2v_mode;
    }
    p += 4;
    p = MPV_SearchDelim(p, ck->len - (p - ck->data), -1);
    if (p == NULL) {
        return mpv->m2v_mode;
    }
    delim = MPV_CheckDelim(p);
    if (delim & MPV_DLM_EXT) {
        mpv->m2v_mode = 2;
    } else if (delim != 0) {
        mpv->m2v_mode = 1;
    }
    return mpv->m2v_mode;
}

/* Sequence header: picture size and macroblock counts, aspect ratio, picture rate, bit rate, vbv
 * buffer size, constrained flag and the intra / non-intra quantiser matrices. The defaults of the
 * standard, when they are absent, are a table for intra blocks and 16 for the others.
 */
static Sint32 mpvhdec_DecShcSj(MPV_OBJ *mpv, SJ sj) {
    MPV_PICATR *picatr = &mpv->picatr;
    Sint32 bitpos;
    Uint32 bbuf;
    Uint32 *ptr;
    Uint32 nbuf;
    Uint32 val;
    Sint32 i;
    Sint8 *q;

    mpv->hdrtype = MPVHDEC_HDR_SEQ;
    picatr->nseq++;
    mpv->refcnt = 0;
    mpv->bcnt = 0;
    picatr->disp_order = 0;
    SJ_GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &mpv->ck);
    MPVBIT_INIT(mpv->ck.data);
    MPVBIT_GET32(val);
    MPVBIT_GET(picatr->width, 12);
    MPVBIT_GET(picatr->height, 12);
    MPVBIT_GET(mpv->aspect, 4);
    MPVBIT_GET(val, 4);
    picatr->frame_rate = val;
    MPVBIT_GET(mpv->bitrate, 18);
    MPVBIT_SKIP(1);
    MPVBIT_GET(mpv->vbv_size, 10);
    MPVBIT_GET1(mpv->constrained);
    MPVBIT_GET1(val);
    if (val != 0) {
        for (i = 0; i < 64; i++) {
            MPVBIT_GET(val, 8);
            mpv->intra_iqm[mpvbdec_zigzag[i]] = val;
        }
    } else {
        UTY_MemcpyDword((Uint32 *)mpv->intra_iqm, (Uint32 *)mpvbdec_dfl_iqm, 16);
    }
    MPVBIT_GET1(val);
    if (val != 0) {
        for (i = 0; i < 64; i++) {
            MPVBIT_GET(val, 8);
            mpv->nintra_iqm[mpvbdec_zigzag[i]] = val;
        }
    } else {
        UTY_MemsetDword(mpv->nintra_iqm, 0x10101010, 16);
    }
    picatr->mb_width = (picatr->width + 15) >> 4;
    picatr->mb_height = (picatr->height + 15) >> 4;
    mpv->mb_last = picatr->mb_height * picatr->mb_width - 1;
    picatr->bit_rate = mpv->bitrate;
    picatr->vbv_buffer_size = mpv->vbv_size;
    picatr->aspect_ratio_information = mpv->aspect;
    picatr->constrained_parameters_flag = mpv->constrained;
    MPVHDEC_FLUSH(mpv, sj);
    return 0;
}

/* GOP header: the time code (drop flag, hours, minutes, seconds, pictures), closed_gop and
 * broken_link.
 */
static Sint32 mpvhdec_DecGscSj(MPV_OBJ *mpv, SJ sj) {
    MPV_PICATR *picatr = &mpv->picatr;
    Sint32 bitpos;
    Uint32 bbuf;
    Uint32 *ptr;
    Uint32 nbuf;
    Uint32 val;
    Uint32 tc;
    Sint8 *q;

    mpv->hdrtype = MPVHDEC_HDR_GOP;
    picatr->ngop++;
    mpv->refcnt = 0;
    mpv->bcnt = 0;
    picatr->disp_order = 0;
    SJ_GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &mpv->ck);
    MPVBIT_INIT(mpv->ck.data);
    MPVBIT_GET32(val);
    MPVBIT_GET(tc, 25);
    picatr->tc_pic = tc & 0x3F;
    picatr->tc_sec = (tc >> 6) & 0x3F;
    picatr->tc_min = (tc >> 13) & 0x3F;
    picatr->tc_hour = (tc >> 19) & 0x1F;
    picatr->tc_drop = tc >> 24;
    MPVBIT_GET1(mpv->linkflg1);
    MPVBIT_GET1(mpv->linkflg2);
    MPVHDEC_FLUSH(mpv, sj);
    return 0;
}

/* Picture header: temporal reference, picture type, vbv_delay and the forward/backward f_codes;
 * selects the macroblock decoder, skip and motion compensation functions for the picture type,
 * then skips the extra information bytes.
 */
static Sint32 mpvhdec_DecPscSj(MPV_OBJ *mpv, SJ sj) {
    MPV_PICATR *picatr = &mpv->picatr;
    MPV_MV *fwd = &mpv->fwd;
    MPV_MV *bwd = &mpv->bwd;
    Sint32 bitpos;
    Uint32 bbuf;
    Uint32 *ptr;
    Uint32 nbuf;
    Uint32 val;
    Sint32 type;
    Sint32 mb_fmt; /* the buffer has one macroblock after the other, not three planes */
    Sint32 ipic_only;
    Sint32 r_size;
    Sint8 *q;

    mpv->hdrtype = MPVHDEC_HDR_PIC;
    SJ_GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &mpv->ck);
    MPVBIT_INIT(mpv->ck.data);
    MPVBIT_GET32(val);
    MPVBIT_GET(picatr->temp_ref, 10);
    MPVBIT_GET(val, 3);
    picatr->pic_type = val;
    MPVBIT_GET(mpv->vbv_delay, 16);
    type = picatr->pic_type;
    if (type == MPV_PTYPE_I || type == MPV_PTYPE_P) {
        mpv->refcnt++;
        mpv->bcnt = 0;
        picatr->disp_order = mpv->refcnt << 16;
    } else {
        mpv->bcnt++;
        picatr->disp_order = ((mpv->refcnt - 1) << 16) | mpv->bcnt;
    }
    if (type == MPV_PTYPE_P || type == MPV_PTYPE_B) {
        MPVBIT_GET1(fwd->full_pel);
        MPVBIT_GET(r_size, 3);
        fwd->r_size = --r_size;
        fwd->shift = 27 - r_size;
        fwd->f = 1 << r_size;
    }
    if (type == MPV_PTYPE_B) {
        MPVBIT_GET1(bwd->full_pel);
        MPVBIT_GET(r_size, 3);
        bwd->r_size = --r_size;
        bwd->shift = 27 - r_size;
        bwd->f = 1 << r_size;
    }
    mb_fmt = (mpv->cond[MPV_COND_BUFFMT] == MPV_BUFFMT_PLN_YCC420) ? 0 : 1;
    ipic_only = mpv->cond[MPV_COND_IPIC_ONLY];
    mpv->intra_blocks = MPVCDEC_IntraBlocks;
    mpv->nintra_blocks = MPVCDEC_NintraBlocks;
    mpv->dec_mbs_func = dec_mbs_func[type];
    mpv->skip_func = skip_func[mb_fmt][type];
    mpv->mc_intra_func = mc_intra_func[ipic_only][mb_fmt][type];
    mpv->mc_func[1] = mc_backward_func[mb_fmt][type];
    mpv->mc_func[2] = mc_forward_func[mb_fmt][type];
    mpv->mc_func[3] = mc_bidirect_func[mb_fmt][type];
    mpv->mc_func[0] = mpv->mc_func[2];
    for (;;) {
        val = bbuf >> 31;
        if (val == 0) {
            MPVBIT_SKIP(1);
            break;
        }
        MPVBIT_SKIP(9);
        MPVHDEC_BYTEPOS(q, bitpos);
        if (mpv->ck.len <= q - mpv->ck.data) {
            return -3;
        }
    }
    MPVHDEC_FLUSH(mpv, sj);
    return 0;
}

/* Skips an extension start code and its data up to the next start code. (PS2 0x1982A8) */
static Sint32 mpvhdec_DecEscSj(MPV_OBJ *mpv, SJ sj, Sint32 hdr) {
    Sint32 bitpos;
    Uint32 bbuf;
    Uint32 *ptr;
    Uint32 nbuf;
    Uint32 val;
    Sint8 *q;

    SJ_GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &mpv->ck);
    MPVBIT_INIT(mpv->ck.data);
    MPVBIT_GET32(val);
    MPVHDEC_FLUSH(mpv, sj);
    MPV_GoNextDelimSj(sj);
    return 0;
}

/* Analyses a user data block and skips it. Returns the status of mpvhdec_AnalyUd. (PS2 0x198368) */
static Sint32 mpvhdec_DecUdscSj(MPV_OBJ *mpv, SJ sj, Sint32 hdr) {
    Sint32 bitpos;
    Uint32 bbuf;
    Uint32 *ptr;
    Uint32 nbuf;
    Uint32 val;
    Sint8 *q;
    Sint32 ret;

    SJ_GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &mpv->ck);
    MPVBIT_INIT(mpv->ck.data);
    ret = mpvhdec_AnalyUd(mpv, mpv->ck.data, mpv->ck.len);
    MPVBIT_GET32(val);
    MPVHDEC_FLUSH(mpv, sj);
    MPV_GoNextDelimSj(sj);
    return ret;
}

/* A user data block up to the next start code: parsed as encoder data after a sequence header,
 * copied into the user data stream joint of the current header type (MPV_SetUsrSj), and after a
 * picture header also into the picture user data buffer (MPV_SetPicUsrBuf).
 */
static Sint32 mpvhdec_AnalyUd(MPV_OBJ *mpv, Sint8 *buf, Sint32 len) {
    SJCK ck;
    SJCK ck2;
    Sint32 ret;
    Sint32 ret2;
    Sint32 type;
    Sint32 n;
    SJ sj;
    Sint32 siz;
    int i; /* or n: they have two registers in the original, so their types differ */

    ret2 = 0;
    ret = 0;
    type = mpv->hdrtype;
    for (i = 4; i < len - 3; i++) {
        if (MPV_CheckDelim(buf + i) != 0) {
            break;
        }
    }
    if (i == len - 3) {
        ret = -1;
    }
    n = i;
    if (type == MPVHDEC_HDR_SEQ) {
        ret2 = mpvhdec_DecSeqUdsc(mpv, (Char8 *)buf, i);
    }
    sj = mpv->usr[type].sj;
    if (sj != NULL) {
        SJ_GetChunk(sj, SJ_LIN_FREE, n, &ck);
        memcpy(ck.data, buf, ck.len);
        SJ_PutChunk(sj, SJ_LIN_DATA, &ck);
        if (ck.len < n) {
            SJ_GetChunk(sj, SJ_LIN_FREE, n - ck.len, &ck2);
            memcpy(ck2.data, buf + ck.len, ck2.len);
            SJ_PutChunk(sj, SJ_LIN_DATA, &ck2);
        }
        if (mpv->usr[type].func != NULL) {
            mpv->usr[type].func(mpv->usr[type].obj, type);
        }
    }
    if (type == MPVHDEC_HDR_PIC && mpv->picusr.buf != NULL) {
        siz = mpv->picusr.bufsiz;
        if (n < siz) {
            siz = n;
        }
        mpv->picusr.len = siz;
        memcpy(mpv->picusr.buf, buf, mpv->picusr.len);
    }
    if (ret2 != 0) {
        return ret2;
    }
    return ret;
}

/* Sequence user data of the Sofdec encoder: "IDCPREC n" selects 8 or 11 bit intra DC precision
 * (the DC size tables and the intra block decoder). "STCCODE a b c" records three codes.
 * Returns -1 if stc[0] is 8 after the scan. Requires a live decoder and a buffer starting
 * with the four-byte user data start code. Reads can extend past len. At each scan position
 * p, strncmp compares up to seven bytes and MPV_CheckDelim reads four. IDCPREC needs a
 * numeric string at p + 16. STCCODE needs one each at p + 16, p + 24 and p + 32.
 */
static Sint32 mpvhdec_DecSeqUdsc(MPV_OBJ *mpv, Char8 *buf, Sint32 len) {
    Sint32 ret;
    Char8 *p;
    Sint32 i;

    ret = 0;
    buf += 4;
    for (i = 0; i < len - 4; i++) {
        p = &buf[i];
        if (strncmp(p, "IDCPREC", 7) == 0) {
            if (atoi(p + 16) == 0) {
                mpv->dcprec = 0;
            } else {
                mpv->dcprec = 3;
            }
        }
        if (strncmp(p, "STCCODE", 7) == 0) {
            mpv->stc[0] = atoi(p + 16);
            mpv->stc[1] = atoi(p + 24);
            mpv->stc[2] = atoi(p + 32);
        }
        if (MPV_CheckDelim(p) != 0) {
            break;
        }
    }
    if (mpv->dcprec == 0) {
        mpv->intra_func = MPVABDEC_IntraBlock;
        mpv->dctbl_y = mpvvlc_y_dcsiz;
        mpv->dctbl_c = mpvvlc_c_dcsiz;
    } else {
        mpv->intra_func = MPVABDEC_IntraBlockDc11;
        mpv->dctbl_y = mpvvlc2_y_dcsiz;
        mpv->dctbl_c = mpvvlc2_c_dcsiz;
    }
    if (mpv->stc[0] == 8) {
        ret = -1;
    } else {
        if (mpv->dcprec == 0) {
            mpv->intra_func = MPVABDEC_IntraBlock;
        } else {
            mpv->intra_func = MPVABDEC_IntraBlockDc11;
        }
        mpv->nintra_func = MPVABDEC_NintraBlock;
    }
    return ret;
}

/* Discards data up to the next start code; returns its class, 0 if the data ends first. */
Sint32 MPV_GoNextDelimSj(SJ sj) {
    SJCK ck;
    SJCK rest;
    Sint32 delim;
    Sint8 *p;

    for (;;) {
        SJ_GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &ck);
        if (ck.len < 4) {
            SJ_UngetChunk(sj, SJ_LIN_DATA, &ck);
            delim = 0;
            break;
        }
        p = MPV_SearchDelim(ck.data, ck.len, -1);
        if (p == NULL) {
            SJ_SplitChunk(&ck, ck.len - 3, &ck, &rest);
            SJ_PutChunk(sj, SJ_LIN_FREE, &ck);
            SJ_UngetChunk(sj, SJ_LIN_DATA, &rest);
            continue;
        }
        delim = MPV_CheckDelim(p);
        SJ_SplitChunk(&ck, p - ck.data, &ck, &rest);
        SJ_PutChunk(sj, SJ_LIN_FREE, &ck);
        SJ_UngetChunk(sj, SJ_LIN_DATA, &rest);
        break;
    }
    return delim;
}

/* Decodes the slices of the picture whose headers MPV_DecodePicAtrSj has read, until a start code
 * other than a slice or the last macroblock of the picture.
 */
Sint32 MPVHDEC_DecPicture(MPV_OBJ *mpv, SJ sj) {
    SJCK ck;
    Sint32 ret;

    mpv->mbcb_cnt = mpv->cond[MPV_COND_MBCB_INTERVAL];
    mpv->pic_errcnt = 0;
    do {
        ret = mpvhdec_RecoverSj(mpv, -1, sj);
        if (ret != 0) {
            return MPVERR_SetCode(mpv, ret);
        }
        SJ_GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &ck);
        SJ_UngetChunk(sj, SJ_LIN_DATA, &ck);
        if (ck.len < 4) {
            break;
        }
        if ((MPV_CheckDelim(ck.data) & MPV_DLM_SLICE) == 0) {
            break;
        }
        mpvhdec_DecSlice(mpv, sj);
    } while (mpv->mb_addr < mpv->mb_last);
    if (mpv->mb_addr != mpv->mb_last) {
        mpv->errinf.errcnt++;
    }
    if (mpv->pic_errcnt != 0) {
        mpv->errinf.errcnt += mpv->pic_errcnt;
    }
    return 0;
}

/* Goes on to the next start code of a class in `mask`. Returns 0 when there is one, otherwise -2,
 * or -3 with MPV_COND_ERR_RECOVER. An error that errflg shows is counted first, and without
 * MPV_COND_ERR_RECOVER it ends the search.
 * (PS2 0x198928) */
static Sint32 mpvhdec_RecoverSj(MPV_OBJ *mpv, Sint32 mask, SJ sj) {
    MPVERR_INF *errinf = &mpv->errinf;
    Sint32 ret;
    Sint32 delim;
    Sint32 recover;

    recover = mpv->cond[MPV_COND_ERR_RECOVER];
    if (mpv->errflg != 0) {
        mpv->errflg = 0;
        mpv->nerr++;
        errinf->errcnt++;
        if (recover == 0) {
            return -2;
        }
        errinf->rcvcnt++;
    }
    if (recover == 0) {
        ret = -2;
    } else {
        ret = -3;
    }
    for (;;) {
        delim = MPV_GoNextDelimSj(sj);
        if (delim == 0) {
            break;
        }
        if (delim & mask) {
            ret = 0;
            break;
        }
        if (MPV_MoveChunk(sj, SJ_LIN_DATA, 4) != 4) {
            break;
        }
    }
    return ret;
}

/* Moves `nbyte` bytes of a stream joint from side `id` to the other one; returns the bytes moved.
 */
Sint32 MPV_MoveChunk(SJ sj, Sint32 id, Sint32 nbyte) {
    SJCK ck;
    Sint32 dst;

    if (id == SJ_LIN_FREE) {
        dst = SJ_LIN_DATA;
    } else {
        dst = SJ_LIN_FREE;
    }
    SJ_GetChunk(sj, id, nbyte, &ck);
    SJ_PutChunk(sj, dst, &ck);
    return ck.len;
}

/* Slice header: quantiser scale and extra information bits, then the picture type's macroblock
 * decoder runs on the slice data, which starts at bit `bitofs` of its first byte.
 */
static void mpvhdec_DecSlice(MPV_OBJ *mpv, SJ sj) {
    Sint32 bitpos;
    Uint32 *ptr;
    Uint32 bbuf;
    Uint32 nbuf;
    Uint32 val;
    Sint32 row;
    Sint8 *q;
    SJCK rest;

    SJ_GetChunk(sj, SJ_LIN_DATA, SJCK_LEN_MAX, &mpv->ck);
    MPVBIT_INIT(mpv->ck.data);
    MPVBIT_GET32(val);
    row = (val & 0xFF) - 1;
    mpv->mb_addr = row * mpv->picatr.mb_width - 1;
    mpv->mb_y = row;
    mpv->mb_x = -1;
    MPVBIT_GET(mpv->qscale, 5);
    MPVDEC_ResetMv(&mpv->fwd);
    MPVDEC_ResetMv(&mpv->bwd);
    MPVDEC_ResetDc(mpv);
    for (;;) {
        val = bbuf >> 31;
        if (val == 0) {
            MPVBIT_SKIP(1);
            break;
        }
        MPVBIT_SKIP(9);
        MPVHDEC_BYTEPOS(q, bitpos);
        if (mpv->ck.len <= q - mpv->ck.data) {
            return;
        }
    }
    mpv->bitofs = bitpos & 7;
    MPVHDEC_BYTEPOS(q, bitpos - mpv->bitofs);
    SJ_SplitChunk(&mpv->ck, q - mpv->ck.data, &mpv->ck, &rest);
    SJ_PutChunk(sj, SJ_LIN_FREE, &mpv->ck);
    SJ_UngetChunk(sj, SJ_LIN_DATA, &rest);
    mpv->dec_mbs_func(mpv, sj);
}
