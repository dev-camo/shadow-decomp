/* CRI Sofdec file header analyser (sfh_main.c): validates the 0x800-byte SofdecStream header and
 * reads the pack/element/feature fields out of it.
 *
 * The static functions exist only as inline expansions here. The PlayStation 2 release (SLUS-21261)
 * has the same Sofdec version compiled without automatic inlining and keeps them as functions of
 * their own; "PS2" at the end of a comment gives the address there. Their names and that of
 * SFH_Finish are from an unstripped PS2 binary of Sonic Heroes. That game has an older version of
 * this file with these functions in the same order.
 *
 * Five have no such counterpart; their names are inferred. sfh_IsVerOk and sfh_IsDigit are tests
 * that isEffectiveVer and convAsciiToDigit contain there. sfh_IsEffFtr does the work of two
 * functions, isEnableAudFtr and isEnableVidFtr (PS2 0x1BC508 and 0x1BC548). sfh_SwapU16 and
 * sfh_SwapU32 are not needed there: the PlayStation 2 is little-endian like the header.
 */
#include <string.h>

#include "CRI/cri_xpt.h"
#include "CRI/sfh.h"
#include "layout_check.h"

const Char8 SFH_sbver_str[] = "\nCRI SFH/GC Ver.1.19 Build:Feb 28 2005 19:36:31\n";

/* handle states */
#define SFH_STAT_INVALID (-1)
#define SFH_STAT_FREE 0
#define SFH_STAT_CREATED 1
#define SFH_STAT_VALID 2

#define SFH_HDR_MIN_SIZE 0x800
#define SFH_HDR_ID_OFS 0x20
#define SFH_HDR_ID_LEN 0x18
#define SFH_HDR_VER_MAJOR_OFS 0x38
#define SFH_HDR_VER_MINOR_OFS 0x39
#define SFH_HDR_TOOLSTR_OFS 0x60
#define SFH_HDR_TOOLSTR_LEN 0x20

#define SFH_HDR_PACKINF_OFS 0x80
#define SFH_HDR_STMINF_OFS 0xB0
#define SFH_HDR_ELEM_OFS 0x180
#define SFH_HDR_ELEM_NUM 26
#define SFH_ELEM_SIZE 0x40

/* stream types */
#define SFH_STM_AUD 0xC0
#define SFH_STM_VID 0xE0
#define SFH_STM_PRV 0xBD

/* header tool versions (major * 100 + minor) */
#define SFH_VER_107 107
#define SFH_VER_110 110
#define SFH_VER_210 210

typedef struct SFH_OBJ {
    Sint32 stat; /* 0x00 */
    Uint8 *hdr;  /* 0x04 */
    Sint32 size; /* 0x08 */
    Sint32 ver;  /* 0x0C */
} SFH_OBJ;
CHECK_SIZEOF(SFH_OBJ, 0x10);

/* pack layout record of the header (offset 0x80, record name inferred); the numbers are
 * little-endian */
typedef struct {
    Uint32 hdrsiz;     /* 0x00 */
    Uint8 packtype;    /* 0x04 */
    Uint8 unk05[3];    /* 0x05 */
    Sint16 pketsizlen; /* 0x08 */
    Uint8 unk0A[2];    /* 0x0A */
    Uint32 packsiz;    /* 0x0C */
} SFH_PACKINF;
CHECK_SIZEOF(SFH_PACKINF, 0x10);

/* stream totals record of the header (offset 0xB0, record name inferred); the numbers are
 * little-endian. Only the fields that the GameCube build has a reader for: the PlayStation 2
 * release (SLUS-21261) has two more readers, for the words at 0x14 and 0x18 (0x1BBB30 and
 * 0x1BBB68), and calls neither. */
typedef struct {
    Uint8 numelem_tot;    /* 0x00 */
    Uint8 numelem_aud;    /* 0x01 */
    Uint8 numelem_vid;    /* 0x02 */
    Uint8 numelem_prv;    /* 0x03 */
    Uint32 byterate;      /* 0x04 */
    Uint32 maxplylen_aud; /* 0x08 */
    Uint32 maxplylen_vid; /* 0x0C */
    Uint32 maxfrmnum;     /* 0x10 */
} SFH_STMINF;
CHECK_SIZEOF(SFH_STMINF, 0x14);

/* one stream element record (0x40 bytes); bytes 0x1A..0x1F are read as audio or video fields
 * depending on the stream type: the 16-bit bit rate and the 32-bit sampling rate are
 * little-endian, the picture size packs two 12-bit values high nibble first */
typedef struct {
    Uint8 unk00[0x18]; /* 0x00 */
    Uint8 id;          /* 0x18 */
    Uint8 codec;       /* 0x19 */
    union {
        struct {
            Uint8 layer; /* 0x1A */
            Uint8 chnum; /* 0x1B */
        } aud;
        struct {
            Uint16 bitrate; /* 0x1A */
        } vid;
    } fld1A;
    union {
        struct {
            Uint32 smphz; /* 0x1C */
        } aud;
        struct {
            Uint8 picsz[3]; /* 0x1C */
            Uint8 picrate;  /* 0x1F */
        } vid;
    } fld1C;
    Uint8 ftr_flag;    /* 0x20 */
    Uint8 ftr_coltype; /* 0x21 */
    Uint8 ftr_pictype; /* 0x22 */
    Uint8 ftr_fixflg;  /* 0x23 */
    Uint8 ftr_expand;  /* 0x24 */
    Uint8 ftr_gopn;    /* 0x25 */
    Uint8 ftr_gopm;    /* 0x26 */
    Uint8 ftr_fxtype;  /* 0x27 */
    Uint8 unk28[0x18]; /* 0x28 */
} SFH_ELEM;
CHECK_SIZEOF(SFH_ELEM, 0x40);

typedef struct {
    Sint32 num;  /* 0x00 */
    Sint32 used; /* 0x04 */
    SFH_OBJ *hn; /* 0x08 */
} SFH_OBJINF;
CHECK_SIZEOF(SFH_OBJINF, 0xC);

static Sint32 sfh_init_cont = 0;
static SFH_OBJINF sfh_objinf;
static const Char8 *sfhlib_version_dummy;

/* The header is little-endian. The two conversions below split a value into its bytes and join them
 * in the opposite order; their names are inferred. As a single expression of shifts and masks the
 * 32-bit one would become a `stwbrx` at its readers, where the original keeps the four rotates and
 * a plain `stw`. */
static Uint16 sfh_SwapU16(Uint16 val) {
    Uint8 b0 = val & 0xFF;
    Uint8 b1 = val >> 8;

    return (b0 << 8) | b1;
}

static Uint32 sfh_SwapU32(Uint32 val) {
    Uint8 b0 = val & 0xFF;
    Uint8 b1 = (val >> 8) & 0xFF;
    Uint8 b2 = (val >> 16) & 0xFF;
    Uint8 b3 = val >> 24;

    return (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
}

/* Picture rate code (1..8) -> frame rate x1000 (23976 .. 60000); 0 for unknown. (PS2 0x1BC498) */
static inline Sint32 getPicRate(Uint32 code) {
    switch (code) {
    case 1:
        return 23976;
    case 2:
        return 24000;
    case 3:
        return 25000;
    case 4:
        return 29970;
    case 5:
        return 30000;
    case 6:
        return 50000;
    case 7:
        return 59940;
    case 8:
        return 60000;
    default:
        return 0;
    }
}

/* The handle has a validated header (SFH_IsSfdHeader succeeded). (PS2 0x1BB0B0) */
static Bool isEffectiveObj(SFH sfh) {
    Bool ret;

    switch (sfh->stat) {
    case SFH_STAT_INVALID:
    case SFH_STAT_FREE:
    case SFH_STAT_CREATED:
        ret = FALSE;
        break;
    default:
        ret = TRUE;
        break;
    }
    return ret;
}

/* The handle slot is unused. (PS2 0x1BB058) */
static Bool isFreeObj(SFH sfh) {
    return (sfh->stat == SFH_STAT_FREE);
}

/* Header tool version 1.07 or >= 1.10 can be analysed. */
static Bool sfh_IsVerOk(SFH sfh) {
    return (sfh->ver == SFH_VER_107 || sfh->ver >= SFH_VER_110);
}

/* Valid handle with an analysable version. (PS2 0x1BB068) */
static Bool isEffectiveVer(SFH sfh) {
    if (!isEffectiveObj(sfh)) {
        return FALSE;
    }
    if (!sfh_IsVerOk(sfh)) {
        return FALSE;
    }
    return TRUE;
}

/* The 0x40-byte element record of stream `id` among the 26 at offset 0x180, 0 if absent.
 * (PS2 0x1BB308) */
static SFH_ELEM *searchStmId(Uint8 *hdr, Uint32 id) {
    Sint32 i;
    SFH_ELEM *p;
    SFH_ELEM *elem = 0;

    for (i = 0; i < SFH_HDR_ELEM_NUM; i++) {
        p = (SFH_ELEM *)(hdr + SFH_HDR_ELEM_OFS + i * SFH_ELEM_SIZE);
        if (p->id == id) {
            elem = p;
            break;
        }
    }
    return elem;
}

/* Element record of stream `id` after the handle checks. (PS2 0x1BBC90) */
static SFH_ELEM *getElemInfPtr(SFH sfh, Uint32 id) {
    Uint8 *hdr = sfh->hdr;

    if (!isEffectiveVer(sfh)) {
        return 0;
    }
    return searchStmId(hdr, id);
}

/* Stream id class: 0xC0..0xDF audio, 0xE0..0xEF video, 0xBD/0xBF private, else 0. (PS2 0x1BC588) */
static Uint32 chkStmId(Uint8 id) {
    Uint32 type = id;

    if (type >= 0xC0 && type <= 0xDF) {
        type = SFH_STM_AUD;
    } else if (type >= 0xE0 && type <= 0xEF) {
        type = SFH_STM_VID;
    } else if (type == 0xBD || type == 0xBF) {
        type = SFH_STM_PRV;
    } else {
        type = 0;
    }
    return type;
}

/* The element is of the expected class and its feature block is present (flag == 1). */
static Bool sfh_IsEffFtr(SFH_ELEM *elem, Uint8 id, Uint32 type) {
    Uint32 flg;

    if (chkStmId(id) != type) {
        return FALSE;
    }
    flg = elem->ftr_flag;
    if (flg > 1) {
        return FALSE;
    } else if (flg == 0) {
        return FALSE;
    }
    return TRUE;
}

/* ASCII digit test. */
static Bool sfh_IsDigit(Sint32 c) {
    return (c >= '0' && c <= '9');
}

/* Copies the 32-character muxer tool string (offset 0x60) into a NUL-terminated buffer. str is the
 * string's address, which the PlayStation 2 release derives from sfh itself. (PS2 0x1BB430) */
static Bool SFH_AnlyHdrToolInf(SFH sfh, Uint8 *str, Char8 *buf) {
    if (!isEffectiveObj(sfh)) {
        return FALSE;
    }
    memset(buf, 0, SFH_HDR_TOOLSTR_LEN + 1);
    memcpy(buf, str, SFH_HDR_TOOLSTR_LEN);
    return TRUE;
}

/* Parses a decimal number up to '.', ' ' or NUL, advancing the pointer. The PlayStation 2 release
 * returns the advanced pointer and stores the number. (PS2 0x1BB810) */
static Sint32 convAsciiToDigit(const Char8 **pp) {
    const Char8 *p = *pp;
    Sint32 c;
    Sint32 num = 0;

    for (;;) {
        c = *p;
        if (c == '.' || c == ' ' || c == '\0') {
            break;
        }
        if (!sfh_IsDigit(c)) {
            break;
        }
        num = num * 10 + (c - '0');
        p++;
    }
    *pp = p;
    return num;
}

/* "Ver.M.m" out of the tool string. (PS2 0x1BB7B0) */
static Bool getToolVer(const Char8 *buf, Sint32 *major, Sint32 *minor) {
    const Char8 *p;

    p = strstr(buf, "Ver.");
    if (p == 0) {
        return FALSE;
    }
    p += 4;
    *major = convAsciiToDigit(&p);
    p++;
    *minor = convAsciiToDigit(&p);
    return TRUE;
}

/* feature (ftr) fields of a video element */

Bool SFH_AnlyFtrFxType(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (!sfh_IsEffFtr(elem, id, SFH_STM_VID)) {
        return FALSE;
    }
    if (sfh->ver < SFH_VER_210) {
        return FALSE;
    }
    *val = elem->ftr_fxtype;
    return TRUE;
}

/* Video feature: GOP M (P-picture spacing). */
Bool SFH_AnlyFtrGopM(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (!sfh_IsEffFtr(elem, id, SFH_STM_VID)) {
        return FALSE;
    }
    *val = elem->ftr_gopm;
    if (*val > 0x3F) {
        *val = -1;
    }
    return TRUE;
}

/* Video feature: GOP N (GOP length). */
Bool SFH_AnlyFtrGopN(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (!sfh_IsEffFtr(elem, id, SFH_STM_VID)) {
        return FALSE;
    }
    *val = elem->ftr_gopn;
    if (*val > 0x3F) {
        *val = -1;
    }
    return TRUE;
}

/* Video feature: expand flag. */
Bool SFH_AnlyFtrExpand(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (!sfh_IsEffFtr(elem, id, SFH_STM_VID)) {
        return FALSE;
    }
    *val = elem->ftr_expand;
    return TRUE;
}

/* Video feature: sequence-header-code fixed flag. */
Bool SFH_AnlyFtrShcFixFlg(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (!sfh_IsEffFtr(elem, id, SFH_STM_VID)) {
        return FALSE;
    }
    *val = (elem->ftr_fixflg >> 4) & 1;
    return TRUE;
}

/* Video feature: fixed flag. */
Bool SFH_AnlyFtrFixFlg(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (!sfh_IsEffFtr(elem, id, SFH_STM_VID)) {
        return FALSE;
    }
    *val = elem->ftr_fixflg & 1;
    return TRUE;
}

/* Video feature: picture type restriction. */
Bool SFH_AnlyFtrPicType(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (!sfh_IsEffFtr(elem, id, SFH_STM_VID)) {
        return FALSE;
    }
    *val = elem->ftr_pictype;
    return TRUE;
}

/* Video feature: colour type (3 = colour-space conversion needed; drives the SFX colour
 * adjustment). */
Bool SFH_AnlyFtrColType(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (!sfh_IsEffFtr(elem, id, SFH_STM_VID)) {
        return FALSE;
    }
    *val = elem->ftr_coltype;
    return TRUE;
}

/* element fields */

Bool SFH_AnlyElemPicRate(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_VID) {
        return FALSE;
    }
    *val = getPicRate(elem->fld1C.vid.picrate);
    return TRUE;
}

/* Video element: picture width and height (two 12-bit fields packed in three bytes). */
Bool SFH_AnlyElemPicSz(SFH sfh, Uint8 id, Sint32 *width, Sint32 *height) {
    SFH_ELEM *elem;

    *width = 0;
    *height = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_VID) {
        return FALSE;
    }
    *width = elem->fld1C.vid.picsz[0];
    *width = (*width << 4) | ((elem->fld1C.vid.picsz[1] >> 4) & 0x0F);
    *width &= 0xFFF;
    *height = elem->fld1C.vid.picsz[1];
    *height = (*height << 8) | elem->fld1C.vid.picsz[2];
    *height &= 0xFFF;
    return TRUE;
}

/* Video element: bit rate (little-endian 16-bit). */
Bool SFH_AnlyElemBitRate(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;
    Sint32 rate;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_VID) {
        return FALSE;
    }
    /* The swapped value is converted to Sint16 before widening, so it is sign-extended and the
     * "unknown" test against 0xFFFF below can never succeed. The original compiles the same dead
     * test (extsh, then cmplwi against 0xFFFF). */
    rate = (Sint16)sfh_SwapU16(elem->fld1A.vid.bitrate);
    if (rate == 0xFFFF) {
        rate = 0;
    }
    *val = rate;
    return TRUE;
}

/* Video element: codec id. */
Bool SFH_AnlyElemCodecVid(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_VID) {
        return FALSE;
    }
    *val = elem->codec;
    return TRUE;
}

/* Audio element: sampling rate (little-endian 32-bit). */
Bool SFH_AnlyElemSmpHz(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_AUD) {
        return FALSE;
    }
    *val = sfh_SwapU32(elem->fld1C.aud.smphz);
    return TRUE;
}

/* Audio element: channel count. */
Bool SFH_AnlyElemChNum(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_AUD) {
        return FALSE;
    }
    *val = elem->fld1A.aud.chnum;
    return TRUE;
}

/* Audio element: layer. */
Bool SFH_AnlyElemLayer(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_AUD) {
        return FALSE;
    }
    if (elem->codec != 1) {
        return FALSE;
    }
    *val = elem->fld1A.aud.layer;
    return TRUE;
}

/* Audio element: codec id. */
Bool SFH_AnlyElemCodecAud(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == 0) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_AUD) {
        return FALSE;
    }
    *val = elem->codec;
    return TRUE;
}

/* Total video frame count (offset 0xC0; what mwPlyGetHdrInf reports as maxfrm). */
Bool SFH_AnlyMaxFrmNum(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = (SFH_STMINF *)(sfh->hdr + SFH_HDR_STMINF_OFS);
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = sfh_SwapU32(stm->maxfrmnum);
    return TRUE;
}

/* Maximum video packet payload length (0xBC). */
Bool SFH_AnlyMaxPlyLenVid(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = (SFH_STMINF *)(sfh->hdr + SFH_HDR_STMINF_OFS);
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = sfh_SwapU32(stm->maxplylen_vid);
    return TRUE;
}

/* Maximum audio packet payload length (0xB8). */
Bool SFH_AnlyMaxPlyLenAud(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = (SFH_STMINF *)(sfh->hdr + SFH_HDR_STMINF_OFS);
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = sfh_SwapU32(stm->maxplylen_aud);
    return TRUE;
}

/* Byte rate (0xB4); fails for tool versions before 1.10. */
Bool SFH_AnlyByteRate(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = (SFH_STMINF *)(sfh->hdr + SFH_HDR_STMINF_OFS);
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    if (sfh->ver < SFH_VER_110) {
        return FALSE;
    }
    *val = sfh_SwapU32(stm->byterate);
    return TRUE;
}

/* Number of private elements (0xB3). */
Bool SFH_AnlyNumElemPrv(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = (SFH_STMINF *)(sfh->hdr + SFH_HDR_STMINF_OFS);
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = stm->numelem_prv;
    return TRUE;
}

/* Number of video elements (0xB2). */
Bool SFH_AnlyNumElemVid(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = (SFH_STMINF *)(sfh->hdr + SFH_HDR_STMINF_OFS);
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = stm->numelem_vid;
    return TRUE;
}

/* Number of audio elements (0xB1). */
Bool SFH_AnlyNumElemAud(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = (SFH_STMINF *)(sfh->hdr + SFH_HDR_STMINF_OFS);
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = stm->numelem_aud;
    return TRUE;
}

/* Total element count (0xB0). */
Bool SFH_AnlyNumElemTot(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = (SFH_STMINF *)(sfh->hdr + SFH_HDR_STMINF_OFS);
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = stm->numelem_tot;
    return TRUE;
}

/* Pack size (0x8C; 0x800 for GameCube movies). */
Bool SFH_AnlyPackSiz(SFH sfh, Sint32 *val) {
    SFH_PACKINF *pack;

    *val = 0;
    pack = (SFH_PACKINF *)(sfh->hdr + SFH_HDR_PACKINF_OFS);
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = sfh_SwapU32(pack->packsiz);
    return TRUE;
}

/* Packet size field length (0x88). */
Bool SFH_AnlyPketSizLen(SFH sfh, Sint32 *val) {
    SFH_PACKINF *pack;

    *val = 0;
    pack = (SFH_PACKINF *)(sfh->hdr + SFH_HDR_PACKINF_OFS);
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = (Sint16)sfh_SwapU16(pack->pketsizlen);
    return TRUE;
}

/* Pack type (0x84). */
Bool SFH_AnlyPackType(SFH sfh, Sint32 *val) {
    SFH_PACKINF *pack;

    *val = -1;
    pack = (SFH_PACKINF *)(sfh->hdr + SFH_HDR_PACKINF_OFS);
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = pack->packtype;
    return TRUE;
}

/* Header size (0x80). */
Bool SFH_AnlyHdrSiz(SFH sfh, Sint32 *val) {
    SFH_PACKINF *pack;

    *val = 0;
    pack = (SFH_PACKINF *)(sfh->hdr + SFH_HDR_PACKINF_OFS);
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = sfh_SwapU32(pack->hdrsiz);
    return TRUE;
}

/* Muxer tool version: the larger of the binary version bytes (0x38/0x39) and the "Ver.M.m" parsed
 * from the tool string. */
Bool SFH_AnlyHdrToolVer(SFH sfh, Sint32 *major, Sint32 *minor) {
    Char8 buf[SFH_HDR_TOOLSTR_LEN + 1];
    Uint8 *hdr;
    Uint8 *str;
    Sint32 smajor, sminor;
    Sint32 hmajor, hminor;

    *major = 0;
    *minor = 0;
    hdr = sfh->hdr;
    str = hdr + SFH_HDR_TOOLSTR_OFS;
    buf[0] = '\0';
    if (!SFH_AnlyHdrToolInf(sfh, str, buf)) {
        return FALSE;
    }
    hmajor = hdr[SFH_HDR_VER_MAJOR_OFS];
    hminor = hdr[SFH_HDR_VER_MINOR_OFS];
    if (!getToolVer(buf, &smajor, &sminor)) {
        return FALSE;
    }
    if (hmajor * 100 + hminor >= smajor * 100 + sminor) {
        *major = hmajor;
        *minor = hminor;
    } else {
        *major = smajor;
        *minor = sminor;
    }
    return TRUE;
}

/* Whether stream `id` (audio or video) carries a feature block (tool version >= 1.10). */
Bool SFH_IsEffFtrInf(SFH sfh, Uint8 id, Sint32 *flag) {
    SFH_ELEM *elem;
    Sint32 ver = sfh->ver; /* a local copy: the inlined sfh_IsVerOk reloads sfh->ver */
    Uint32 sid;

    if (ver < SFH_VER_110) {
        return FALSE;
    }
    sid = id; /* one zero-extended copy for the switch, the search and the type check */
    switch (chkStmId(sid)) {
    case SFH_STM_AUD:
        elem = getElemInfPtr(sfh, sid);
        if (elem == 0) {
            return FALSE;
        }
        *flag = sfh_IsEffFtr(elem, sid, SFH_STM_AUD);
        break;
    case SFH_STM_VID:
        elem = getElemInfPtr(sfh, sid);
        if (elem == 0) {
            return FALSE;
        }
        *flag = sfh_IsEffFtr(elem, sid, SFH_STM_VID);
        break;
    default:
        return FALSE;
    }
    return TRUE;
}

/* Whether an element record for stream `id` exists. */
Bool SFH_IsExistStmId(SFH sfh, Uint8 id, Sint32 *flag) {
    Uint8 *hdr;

    *flag = 0;
    hdr = sfh->hdr;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    if (searchStmId(hdr, id) != 0) {
        *flag = 1;
    } else {
        *flag = 0;
    }
    return TRUE;
}

/* Validates the header: >= 0x800 bytes and the "SofdecStream" id at 0x20; records the tool
 * version. */
Bool SFH_IsSfdHeader(SFH sfh, Sint32 *flag) {
    Uint8 *idstr;
    Sint32 major, minor;

    *flag = 0;
    idstr = sfh->hdr + SFH_HDR_ID_OFS;
    if (isFreeObj(sfh) == TRUE) {
        return FALSE;
    }
    if ((Uint32)sfh->size < SFH_HDR_MIN_SIZE) {
        sfh->stat = SFH_STAT_INVALID;
        return FALSE;
    }
    if (memcmp(idstr, "SofdecStream            ", SFH_HDR_ID_LEN) != 0) {
        sfh->stat = SFH_STAT_INVALID;
        return FALSE;
    }
    sfh->stat = SFH_STAT_VALID;
    if (!SFH_AnlyHdrToolVer(sfh, &major, &minor)) {
        return FALSE;
    }
    sfh->ver = major * 100 + minor;
    *flag = 1;
    return TRUE;
}

/* Frees the analyser handle. */
void SFH_Destroy(SFH sfh) {
    sfh->stat = SFH_STAT_FREE;
    sfh->hdr = 0;
    sfh->size = 0;
    sfh->ver = 0;
    sfh_objinf.used--;
}

/* Takes a free analyser handle over the header bytes (state CREATED until validated). */
SFH SFH_Create(void *hdr, Sint32 size) {
    Sint32 num = sfh_objinf.num;
    SFH_OBJ *hn = sfh_objinf.hn;
    SFH sfh = 0;
    Sint32 i;

    if (sfh_objinf.used >= num) {
        return 0;
    }
    for (i = 0; i < num; i++) {
        sfh = &hn[i];
        if (sfh->stat == SFH_STAT_FREE) {
            break;
        }
    }
    sfh->stat = SFH_STAT_CREATED;
    sfh->hdr = hdr;
    sfh->size = size;
    sfh_objinf.used++;
    return sfh;
}

/* Clears the handle table. (PS2 0x1BB008) */
static void initLibWork(SFH_OBJ *hn, Sint32 num) {
    Sint32 i;

    for (i = 0; i < num; i++) {
        hn[i].stat = 0;
        hn[i].hdr = 0;
        hn[i].size = 0;
        hn[i].ver = 0;
    }
}

/* Library finish: drops an init reference and clears the handle table at the last one. */
void SFH_Finish(void) {
    if (--sfh_init_cont > 0) {
        return;
    }
    sfh_objinf.num = 0;
    sfh_objinf.used = 0;
    sfh_objinf.hn = 0;
}

/* Library init (once): handle table in the caller's work. */
void SFH_Init(Sint32 num, void *work) {
    if (sfh_init_cont > 0) {
        return;
    }
    sfh_init_cont++;
    sfhlib_version_dummy = SFH_sbver_str;
    initLibWork(work, num);
    sfh_objinf.num = num;
    sfh_objinf.used = 0;
    sfh_objinf.hn = work;
}
