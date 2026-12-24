/* CRI SFH (sfh_main.c, SFH/GC Ver.1.19): checks the header of a Sofdec file (0x800 bytes,
 * "SofdecStream") and returns the values in it.
 *
 * The numbers in the header are little-endian. sfh_SwapU16 and sfh_SwapU32 turn them round; their
 * names are inferred, because the PlayStation 2 release does not need such functions. */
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

/* kinds of streams (chkStmId) */
#define SFH_STM_AUD 0xC0
#define SFH_STM_VID 0xE0
#define SFH_STM_PRV 0xBD

/* versions of the tool that wrote the header (major * 100 + minor) */
#define SFH_VER_107 107
#define SFH_VER_110 110
#define SFH_VER_210 210

#define SFH_ID_LEN 24
#define SFH_FNAME_LEN 12
#define SFH_TIMSTMP_LEN 12
#define SFH_TOOLINF_LEN 32
#define SFH_COMMENT_LEN 64
#define SFH_ELEM_MAX 26

/* The header of a Sofdec file. The names of its records and members are inferred, most of them from
 * the functions that read the values. The PlayStation 2 release has readers for some values that
 * nothing reads in this game: SFH_AnlySfdFname (0x1BB350), SFH_AnlySfdTimStmp (0x1BB3C0),
 * SFH_AnalyHdrComment (0x1BB598), SFH_AnlyElemFname (0x1BBBA0), SFH_AnlyElemTimStmp (0x1BBC18) and
 * two without a known name for unk14 of SFH_STMINF (0x1BBB30 and 0x1BBB68). */

typedef struct {
    Char8 id[SFH_ID_LEN]; /* 0x00 "SofdecStream" and spaces */
    Uint8 ver_major;      /* 0x18 version of the tool that wrote the file */
    Uint8 ver_minor;      /* 0x19 */
    Uint8 unk1A[6];       /* 0x1A */
} SFH_IDINF;
CHECK_SIZEOF(SFH_IDINF, 0x20);

/* the packs of the file */
typedef struct {
    Uint32 hdrsiz;     /* 0x00 */
    Uint8 packtype;    /* 0x04 */
    Uint8 unk05[3];    /* 0x05 */
    Sint16 pketsizlen; /* 0x08 */
    Uint8 unk0A[2];    /* 0x0A */
    Uint32 packsiz;    /* 0x0C */
} SFH_PACKINF;
CHECK_SIZEOF(SFH_PACKINF, 0x10);

/* the streams of the file together */
typedef struct {
    Uint8 numelem_tot;    /* 0x00 */
    Uint8 numelem_aud;    /* 0x01 */
    Uint8 numelem_vid;    /* 0x02 */
    Uint8 numelem_prv;    /* 0x03 */
    Uint32 byterate;      /* 0x04 */
    Uint32 maxplylen_aud; /* 0x08 */
    Uint32 maxplylen_vid; /* 0x0C */
    Uint32 maxfrmnum;     /* 0x10 */
    Uint32 unk14[2];      /* 0x14 from version 2.25 on */
    Uint8 unk1C[0x14];    /* 0x1C */
} SFH_STMINF;
CHECK_SIZEOF(SFH_STMINF, 0x30);

/* one stream */
typedef struct {
    Char8 fname[SFH_FNAME_LEN];     /* 0x00 */
    Char8 timstmp[SFH_TIMSTMP_LEN]; /* 0x0C */
    Uint8 id;                       /* 0x18 stream id */
    Uint8 codec;                    /* 0x19 */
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
            Uint8 picsz[3]; /* 0x1C width and height, 12 bits each, high bits first */
            Uint8 picrate;  /* 0x1F see getPicRate */
        } vid;
    } fld1C;
    Uint8 ftr_flag;    /* 0x20 1: the other ftr members are valid */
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
    Uint8 unk000[0x20];             /* 0x000 */
    SFH_IDINF idinf;                /* 0x020 */
    Char8 fname[SFH_FNAME_LEN];     /* 0x040 */
    Char8 timstmp[SFH_TIMSTMP_LEN]; /* 0x04C */
    Uint8 unk058[8];                /* 0x058 */
    Char8 toolinf[SFH_TOOLINF_LEN]; /* 0x060 name and version of the tool */
    SFH_PACKINF packinf;            /* 0x080 */
    Uint8 unk090[0x20];             /* 0x090 */
    SFH_STMINF stminf;              /* 0x0B0 */
    Char8 comment[SFH_COMMENT_LEN]; /* 0x0E0 */
    Uint8 unk120[0x60];             /* 0x120 */
    SFH_ELEM elem[SFH_ELEM_MAX];    /* 0x180 */
} SFH_HDR;
CHECK_SIZEOF(SFH_HDR, 0x800);

typedef struct SFH_OBJ {
    Sint32 stat;  /* 0x00 */
    SFH_HDR *hdr; /* 0x04 */
    Sint32 size;  /* 0x08 */
    Sint32 ver;   /* 0x0C version of the tool */
} SFH_OBJ;
CHECK_SIZEOF(SFH_OBJ, 0x10);

typedef struct {
    Sint32 num;  /* 0x00 */
    Sint32 used; /* 0x04 */
    SFH_OBJ *hn; /* 0x08 */
} SFH_OBJINF;
CHECK_SIZEOF(SFH_OBJINF, 0xC);

static const Char8 *sfhlib_version_dummy;
static SFH_OBJINF sfh_objinf;
static Sint32 sfh_init_cont = 0;

static void clearObjInf(SFH_OBJINF *inf);
static void initObjInf(SFH_OBJINF *inf, Sint32 num, SFH_OBJ *hn);
static void initSfhObj(SFH sfh);
static void setHnCreate(SFH sfh, void *hdr, Sint32 size);
static void initLibWork(Sint32 num, SFH_OBJ *hn);
static Bool isFreeObj(SFH sfh);
static Bool isEffectiveVer(SFH sfh);
static Bool isEffectiveObj(SFH sfh);
static SFH_ELEM *searchStmId(SFH_HDR *hdr, Uint32 id);
static Bool getToolVer(const Char8 *str, Sint32 *major, Sint32 *minor);
static const Char8 *convAsciiToDigit(const Char8 *str, Sint32 *num);
static SFH_ELEM *getElemInfPtr(SFH sfh, Uint32 id);
static Sint32 getPicRate(Uint32 code);
static Bool isEnableAudFtr(Uint32 id, SFH_ELEM *elem);
static Bool isEnableVidFtr(Uint32 id, SFH_ELEM *elem);
static Uint32 chkStmId(Uint32 id);
static Uint32 sfh_SwapU32(Uint32 val);
static Uint16 sfh_SwapU16(Uint16 val);

/* (PS2 0x1BADC8) */
const Char8 *SFH_GetSbverStr(void) {
    return SFH_sbver_str;
}

/* The caller provides the memory for num handles. */
void SFH_Init(Sint32 num, void *work) {
    if (sfh_init_cont > 0) {
        return;
    }
    sfh_init_cont++;
    sfhlib_version_dummy = SFH_GetSbverStr();
    initLibWork(num, work);
    initObjInf(&sfh_objinf, num, work);
}

void SFH_Finish(void) {
    if (--sfh_init_cont > 0) {
        return;
    }
    clearObjInf(&sfh_objinf);
}

/* A handle for the header at hdr, or NULL when all are in use. SFH_IsSfdHeader has to check it
 * before the other functions read it. */
SFH SFH_Create(void *hdr, Sint32 size) {
    SFH sfh = NULL;
    Sint32 num = sfh_objinf.num;
    SFH_OBJ *hn = sfh_objinf.hn;
    Sint32 i;

    if (sfh_objinf.used >= num) {
        return NULL;
    }
    for (i = 0; i < num; i++) {
        sfh = &hn[i];
        if (isFreeObj(sfh)) {
            break;
        }
    }
    setHnCreate(sfh, hdr, size);
    sfh_objinf.used++;
    return sfh;
}

void SFH_Destroy(SFH sfh) {
    initSfhObj(sfh);
    sfh_objinf.used--;
}

/* (PS2 0x1BAFB8) */
static void clearObjInf(SFH_OBJINF *inf) {
    inf->num = 0;
    inf->used = 0;
    inf->hn = NULL;
}

/* (PS2 0x1BAFC8) */
static void initObjInf(SFH_OBJINF *inf, Sint32 num, SFH_OBJ *hn) {
    inf->num = num;
    inf->used = 0;
    inf->hn = hn;
}

/* (PS2 0x1BAFD8) */
static void initSfhObj(SFH sfh) {
    sfh->stat = SFH_STAT_FREE;
    sfh->hdr = NULL;
    sfh->size = 0;
    sfh->ver = 0;
}

/* (PS2 0x1BAFF0) */
static void setHnCreate(SFH sfh, void *hdr, Sint32 size) {
    sfh->stat = SFH_STAT_CREATED;
    sfh->hdr = hdr;
    sfh->size = size;
}

/* (PS2 0x1BB008) */
static void initLibWork(Sint32 num, SFH_OBJ *hn) {
    Sint32 i;

    for (i = 0; i < num; i++) {
        initSfhObj(&hn[i]);
    }
}

/* (PS2 0x1BB058) */
static Bool isFreeObj(SFH sfh) {
    return (sfh->stat == SFH_STAT_FREE);
}

/* Whether SFH_IsSfdHeader has accepted the header and this library can read its version.
 * (PS2 0x1BB068) */
static Bool isEffectiveVer(SFH sfh) {
    Sint32 ver;

    if (!isEffectiveObj(sfh)) {
        return FALSE;
    }
    ver = sfh->ver;
    if ((ver == SFH_VER_107 || ver >= SFH_VER_110) == FALSE) {
        return FALSE;
    }
    return TRUE;
}

/* (PS2 0x1BB0B0) */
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

/* Checks the header and notes its version. *flag: whether it is the header of a Sofdec file. */
Bool SFH_IsSfdHeader(SFH sfh, Sint32 *flag) {
    SFH_IDINF *idinf;
    Sint32 major;
    Sint32 minor;

    *flag = 0;
    idinf = &sfh->hdr->idinf;
    if (isFreeObj(sfh) == TRUE) {
        return FALSE;
    }
    if (sfh->size < sizeof(SFH_HDR)) {
        sfh->stat = SFH_STAT_INVALID;
        return FALSE;
    }
    if (memcmp(idinf->id, "SofdecStream            ", SFH_ID_LEN) != 0) {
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

/* *flag: whether the file has a stream with this id. */
Bool SFH_IsExistStmId(SFH sfh, Uint8 id, Sint32 *flag) {
    SFH_HDR *hdr;

    *flag = 0;
    hdr = sfh->hdr;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    if (searchStmId(hdr, id) != NULL) {
        *flag = 1;
    } else {
        *flag = 0;
    }
    return TRUE;
}

/* *flag: whether the ftr members of the stream are valid. */
Bool SFH_IsEffFtrInf(SFH sfh, Uint8 id, Sint32 *flag) {
    SFH_ELEM *elem;

    if (sfh->ver < SFH_VER_110) {
        return FALSE;
    }
    switch (chkStmId(id)) {
    case SFH_STM_AUD:
        elem = getElemInfPtr(sfh, id);
        if (elem == NULL) {
            return FALSE;
        }
        *flag = isEnableAudFtr(id, elem);
        break;
    case SFH_STM_VID:
        elem = getElemInfPtr(sfh, id);
        if (elem == NULL) {
            return FALSE;
        }
        *flag = isEnableVidFtr(id, elem);
        break;
    default:
        return FALSE;
    }
    return TRUE;
}

/* The stream with this id, or NULL. (PS2 0x1BB308) */
static SFH_ELEM *searchStmId(SFH_HDR *hdr, Uint32 id) {
    Sint32 i;
    SFH_ELEM *elem;
    SFH_ELEM *ret;

    ret = NULL;
    for (i = 0; i < SFH_ELEM_MAX; i++) {
        elem = &hdr->elem[i];
        if (elem->id == id) {
            ret = elem;
            break;
        }
    }
    return ret;
}

/* Copies the name and the version of the tool into buf, which has room for SFH_TOOLINF_LEN + 1
 * characters. (PS2 0x1BB430) */
Bool SFH_AnlyHdrToolInf(SFH sfh, Char8 *buf) {
    Char8 *toolinf;

    buf[0] = '\0';
    toolinf = sfh->hdr->toolinf;
    if (!isEffectiveObj(sfh)) {
        return FALSE;
    }
    memset(buf, 0, SFH_TOOLINF_LEN + 1);
    memcpy(buf, toolinf, SFH_TOOLINF_LEN);
    return TRUE;
}

/* The version of the tool. The header has it as numbers and in the tool's name; the higher one
 * counts. */
Bool SFH_AnlyHdrToolVer(SFH sfh, Sint32 *major, Sint32 *minor) {
    Char8 buf[SFH_TOOLINF_LEN + 1];
    SFH_IDINF *idinf;
    Sint32 str_major;
    Sint32 str_minor;
    Sint32 hdr_major;
    Sint32 hdr_minor;

    *major = 0;
    *minor = 0;
    idinf = &sfh->hdr->idinf;
    if (!SFH_AnlyHdrToolInf(sfh, buf)) {
        return FALSE;
    }
    hdr_major = idinf->ver_major;
    hdr_minor = idinf->ver_minor;
    if (!getToolVer(buf, &str_major, &str_minor)) {
        return FALSE;
    }
    if (hdr_major * 100 + hdr_minor >= str_major * 100 + str_minor) {
        *major = hdr_major;
        *minor = hdr_minor;
    } else {
        *major = str_major;
        *minor = str_minor;
    }
    return TRUE;
}

/* Size of the header. */
Bool SFH_AnlyHdrSiz(SFH sfh, Sint32 *val) {
    SFH_PACKINF *pack;

    *val = 0;
    pack = &sfh->hdr->packinf;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = sfh_SwapU32(pack->hdrsiz);
    return TRUE;
}

Bool SFH_AnlyPackType(SFH sfh, Sint32 *val) {
    SFH_PACKINF *pack;

    *val = -1;
    pack = &sfh->hdr->packinf;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = pack->packtype;
    return TRUE;
}

/* Bytes of the field with a packet's length. */
Bool SFH_AnlyPketSizLen(SFH sfh, Sint32 *val) {
    SFH_PACKINF *pack;

    *val = 0;
    pack = &sfh->hdr->packinf;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = (Sint16)sfh_SwapU16(pack->pketsizlen);
    return TRUE;
}

Bool SFH_AnlyPackSiz(SFH sfh, Sint32 *val) {
    SFH_PACKINF *pack;

    *val = 0;
    pack = &sfh->hdr->packinf;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = sfh_SwapU32(pack->packsiz);
    return TRUE;
}

/* Finds "Ver.1.23" in the tool's name. (PS2 0x1BB7B0) */
static Bool getToolVer(const Char8 *str, Sint32 *major, Sint32 *minor) {
    const Char8 *p;

    p = strstr(str, "Ver.");
    if (p == NULL) {
        return FALSE;
    }
    p = convAsciiToDigit(p + 4, major);
    convAsciiToDigit(p + 1, minor);
    return TRUE;
}

/* Reads a number and returns the place behind it. (PS2 0x1BB810) */
static const Char8 *convAsciiToDigit(const Char8 *str, Sint32 *num) {
    Sint32 c;
    Sint32 n = 0;

    for (;;) {
        c = *str;
        if (c == '.' || c == ' ' || c == '\0') {
            break;
        }
        if ((c >= '0' && c <= '9') == FALSE) {
            break;
        }
        n = n * 10 + (c - '0');
        str++;
    }
    *num = n;
    return str;
}

/* Number of streams. */
Bool SFH_AnlyNumElemTot(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = &sfh->hdr->stminf;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = stm->numelem_tot;
    return TRUE;
}

Bool SFH_AnlyNumElemAud(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = &sfh->hdr->stminf;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = stm->numelem_aud;
    return TRUE;
}

Bool SFH_AnlyNumElemVid(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = &sfh->hdr->stminf;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = stm->numelem_vid;
    return TRUE;
}

Bool SFH_AnlyNumElemPrv(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = &sfh->hdr->stminf;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = stm->numelem_prv;
    return TRUE;
}

Bool SFH_AnlyByteRate(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = &sfh->hdr->stminf;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    if (sfh->ver < SFH_VER_110) {
        return FALSE;
    }
    *val = sfh_SwapU32(stm->byterate);
    return TRUE;
}

/* Greatest length of a packet's data (payload). */
Bool SFH_AnlyMaxPlyLenAud(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = &sfh->hdr->stminf;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = sfh_SwapU32(stm->maxplylen_aud);
    return TRUE;
}

Bool SFH_AnlyMaxPlyLenVid(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = &sfh->hdr->stminf;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = sfh_SwapU32(stm->maxplylen_vid);
    return TRUE;
}

/* Number of pictures. */
Bool SFH_AnlyMaxFrmNum(SFH sfh, Sint32 *val) {
    SFH_STMINF *stm;

    *val = 0;
    stm = &sfh->hdr->stminf;
    if (!isEffectiveVer(sfh)) {
        return FALSE;
    }
    *val = sfh_SwapU32(stm->maxfrmnum);
    return TRUE;
}

/* The record of a stream, or NULL. (PS2 0x1BBC90) */
static SFH_ELEM *getElemInfPtr(SFH sfh, Uint32 id) {
    SFH_HDR *hdr;

    hdr = sfh->hdr;
    if (!isEffectiveVer(sfh)) {
        return NULL;
    }
    return searchStmId(hdr, id);
}

Bool SFH_AnlyElemCodecAud(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_AUD) {
        return FALSE;
    }
    *val = elem->codec;
    return TRUE;
}

Bool SFH_AnlyElemLayer(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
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

Bool SFH_AnlyElemChNum(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_AUD) {
        return FALSE;
    }
    *val = elem->fld1A.aud.chnum;
    return TRUE;
}

Bool SFH_AnlyElemSmpHz(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_AUD) {
        return FALSE;
    }
    *val = sfh_SwapU32(elem->fld1C.aud.smphz);
    return TRUE;
}

Bool SFH_AnlyElemCodecVid(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_VID) {
        return FALSE;
    }
    *val = elem->codec;
    return TRUE;
}

Bool SFH_AnlyElemBitRate(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;
    Sint32 rate;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_VID) {
        return FALSE;
    }
    /* (sic) 0xFFFF means that the rate is unknown, but the conversion to Sint16 makes it -1, so the
     * test is never true. */
    rate = (Sint16)sfh_SwapU16(elem->fld1A.vid.bitrate);
    if (rate == 0xFFFF) {
        rate = 0;
    }
    *val = rate;
    return TRUE;
}

Bool SFH_AnlyElemPicSz(SFH sfh, Uint8 id, Sint32 *width, Sint32 *height) {
    SFH_ELEM *elem;

    *width = 0;
    *height = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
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

/* Pictures per 1000 seconds. */
Bool SFH_AnlyElemPicRate(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (chkStmId(id) != SFH_STM_VID) {
        return FALSE;
    }
    *val = getPicRate(elem->fld1C.vid.picrate);
    return TRUE;
}

Bool SFH_AnlyFtrColType(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (!isEnableVidFtr(id, elem)) {
        return FALSE;
    }
    *val = elem->ftr_coltype;
    return TRUE;
}

Bool SFH_AnlyFtrPicType(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (!isEnableVidFtr(id, elem)) {
        return FALSE;
    }
    *val = elem->ftr_pictype;
    return TRUE;
}

Bool SFH_AnlyFtrFixFlg(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (!isEnableVidFtr(id, elem)) {
        return FALSE;
    }
    *val = elem->ftr_fixflg & 1;
    return TRUE;
}

/* The flag for the sequence header (SHC). */
Bool SFH_AnlyFtrShcFixFlg(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (!isEnableVidFtr(id, elem)) {
        return FALSE;
    }
    *val = (elem->ftr_fixflg >> 4) & 1;
    return TRUE;
}

Bool SFH_AnlyFtrExpand(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = 0;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (!isEnableVidFtr(id, elem)) {
        return FALSE;
    }
    *val = elem->ftr_expand;
    return TRUE;
}

/* Pictures in a group. */
Bool SFH_AnlyFtrGopN(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (!isEnableVidFtr(id, elem)) {
        return FALSE;
    }
    *val = elem->ftr_gopn;
    if (*val > 0x3F) {
        *val = -1;
    }
    return TRUE;
}

/* Distance of the reference pictures. */
Bool SFH_AnlyFtrGopM(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (!isEnableVidFtr(id, elem)) {
        return FALSE;
    }
    *val = elem->ftr_gopm;
    if (*val > 0x3F) {
        *val = -1;
    }
    return TRUE;
}

Bool SFH_AnlyFtrFxType(SFH sfh, Uint8 id, Sint32 *val) {
    SFH_ELEM *elem;

    *val = -1;
    elem = getElemInfPtr(sfh, id);
    if (elem == NULL) {
        return FALSE;
    }
    if (!isEnableVidFtr(id, elem)) {
        return FALSE;
    }
    if (sfh->ver < SFH_VER_210) {
        return FALSE;
    }
    *val = elem->ftr_fxtype;
    return TRUE;
}

/* Pictures per 1000 seconds for the code of a sequence header. (PS2 0x1BC498) */
static Sint32 getPicRate(Uint32 code) {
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

/* (PS2 0x1BC508) */
static Bool isEnableAudFtr(Uint32 id, SFH_ELEM *elem) {
    if (chkStmId(id) != SFH_STM_AUD) {
        return FALSE;
    }
    if (elem->ftr_flag > 1) {
        return FALSE;
    }
    if (elem->ftr_flag == 0) {
        return FALSE;
    }
    return TRUE;
}

/* (PS2 0x1BC548) */
static Bool isEnableVidFtr(Uint32 id, SFH_ELEM *elem) {
    if (chkStmId(id) != SFH_STM_VID) {
        return FALSE;
    }
    if (elem->ftr_flag > 1) {
        return FALSE;
    }
    if (elem->ftr_flag == 0) {
        return FALSE;
    }
    return TRUE;
}

/* The kind of a stream, SFH_STM_*, or 0. (PS2 0x1BC588) */
static Uint32 chkStmId(Uint32 id) {
    if (id >= 0xC0 && id <= 0xDF) {
        return SFH_STM_AUD;
    }
    if (id >= 0xE0 && id <= 0xEF) {
        return SFH_STM_VID;
    }
    if (id == 0xBD || id == 0xBF) {
        return SFH_STM_PRV;
    }
    return 0;
}

/* Byte by byte: from one expression of shifts and masks the compiler makes a stwbrx, which the
 * original does not have. */
static Uint32 sfh_SwapU32(Uint32 val) {
    Uint8 b0 = val & 0xFF;
    Uint8 b1 = (val >> 8) & 0xFF;
    Uint8 b2 = (val >> 16) & 0xFF;
    Uint8 b3 = val >> 24;

    return (b0 << 24) | (b1 << 16) | (b2 << 8) | b3;
}

static Uint16 sfh_SwapU16(Uint16 val) {
    Uint8 b0 = val & 0xFF;
    Uint8 b1 = val >> 8;

    return (b0 << 8) | b1;
}
