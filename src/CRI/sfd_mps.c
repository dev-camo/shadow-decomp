/* CRI Sofdec (sfd_mps.c): the driver for the system stream (SFD_tr_sd_mps). It takes the stream
 * from buffer 0, reads its headers with MPS and copies the packets into the buffers for the video
 * (1), the sound (2) and the user output (7), or into joints of the user.
 *
 * The names of sfmps_SetSystemFn, sfmps_TermIfInTerm and sfmps_UpdateFlow are inferred. */
#include <stddef.h>

#include "CRI/cri_xpt.h"
#include "CRI/sfd.h"
#include "CRI/mps.h"
#include "CRI/sj.h"

#define SFMPS_NUM_HN 8
#define SFMPS_WORK_MAX 0x200

/* error codes */
#define SFMPS_ERR_INIT 0xFF000D01
#define SFMPS_ERR_DECHD 0xFF000D03
#define SFMPS_ERR_PKETHD 0xFF000D06
#define SFMPS_ERR_CREATE 0xFF000D08
#define SFMPS_ERR_SETERRFN 0xFF000D09
#define SFMPS_ERR_DESTROY 0xFF000D0A
#define SFMPS_ERR_NOTSUPPORTED 0xFF000D0B
#define SFMPS_ERR_WORKSIZE 0xFF000D0C
#define SFMPS_ERR_SEEK 0xFF000D0D
#define SFMPS_ERR_PKETLEN 0xFF000D0E
#define SFD_ERR_SETELEMOUTSJ 0xFF000171

#define INT64_MAX_VAL 0x7FFFFFFFFFFFFFFF

typedef Sint32 (*SFMPS_COPYFN)(SFD sfd, Sint32 stmid, Uint8 *data, Sint32 len, Sint64 pts);

static Uint8 sfmps_libwork[0x10 + SFMPS_NUM_HN * sizeof(MPS_OBJ)];
Sint32 copy_sj_error;

#define SFMPS_WK(sfd) ((SFMPS_WORK *)(sfd)->tr[SFMPS_TR].hn)
#define SFMPS_MPS(sfd) (SFMPS_WK(sfd)->mps)

static Sint32 SFMPS_Init(void);

static Sint32 SFMPS_Finish(void);

static Sint32 SFMPS_ExecServer(SFD sfd);

static Sint32 SFMPS_Create(SFD sfd);

static Sint32 SFMPS_Destroy(SFD sfd);

static Sint32 SFMPS_Standby(SFD sfd);

static Sint32 SFMPS_Start(SFD sfd);

static Sint32 SFMPS_Stop(SFD sfd);

static Sint32 SFMPS_Pause(SFD sfd);

static Sint32 SFMPS_GetWrite(SFD sfd);

static Sint32 SFMPS_AddWrite(SFD sfd);

static Sint32 SFMPS_GetRead(SFD sfd);

static Sint32 SFMPS_AddRead(SFD sfd);

static Sint32 SFMPS_Seek(SFD sfd);

static Sint32 sfmps_ChkFatal(void);

static Sint32 sfmps_ExecServerSub(SFD sfd);

static void sfmps_SetSystemFn(SFD sfd);

static Sint32 sfmps_DecodeSomeUnit(SFD sfd);

static Sint32 sfmps_RingGetRead(SFD sfd, Uint8 **data, Sint32 *len, Sint32 *total);

static Sint32 sfmps_RingAddRead(SFD sfd, Sint32 nbyte);

static Sint32 sfmps_DecodeOneUnit(SFD sfd, Uint8 *data, Sint32 len, Sint32 *nbyte, Sint32 *nskip,
                                  Sint32 total);

static void sfmps_SkipNext(SFD sfd, Uint8 *data, Sint32 len, Sint32 *nskip);

static Bool sfmps_IsZero(const Sint8 *p, Sint32 n);

static Bool sfmps_IsEndOfRingBuf(SFD sfd, const Uint8 *end);

static SFBUF_SUP *sfmps_GetSupSj(SFD sfd);

static Sint32 sfmps_CopyPketData(SFD sfd, Uint8 *data, Sint32 len, Sint32 *nbyte, Sint32 *result);

static Sint32 sfmps_CopyElemOutSj(SJ sj, void (*fn)(void *obj, Sint32 stmid), void *obj,
                                  Sint32 stmid, Uint8 *data, Sint32 len);

static Sint32 sfmps_CopyAudio(SFD sfd, Sint32 stmid, Uint8 *data, Sint32 len, Sint64 pts);

static Sint32 sfmps_CopyVideo(SFD sfd, Sint32 stmid, Uint8 *data, Sint32 len, Sint64 pts);

static Sint32 sfmps_AutoVchPlay(SFD sfd, Sint32 stmid);

static Sint32 sfmps_CopyPrvate(SFD sfd, Sint32 stmid, Uint8 *data, Sint32 len, Sint64 pts);

static Sint32 sfmps_CopyUsrSj(SFD sfd, Sint32 chno, Uint8 *data, Sint32 len);

static Sint32 sfmps_CopySj(SJ sj, Uint8 *data, Sint32 len);

static Sint32 sfmps_ExecCopySj(SJ sj, Uint8 *data, Sint32 len);

static Sint32 sfmps_CopyPadding(SFD sfd, Sint32 stmid, Uint8 *data, Sint32 len, Sint64 pts);

static Sint32 sfmps_CopyDstBuft(SFD sfd, Sint32 buf, Uint8 *data, Sint32 len, Sint64 pts);

static void sfmps_SetTermDst(SFD sfd);

static Sint32 sfmps_GetTermDst(SFD sfd);

static void sfmps_Concat(SFD sfd);

static Bool sfmps_ChkSupply(SFD sfd, Uint8 *data, Sint32 len, Sint32 total);

static Bool sfmps_IsEffectiveEndcode(SFD sfd, Sint32 delim);

static void sfmps_TermIfInTerm(SFD sfd, Sint32 *term);

static void sfmps_ProcPrep(SFD sfd);

static void sfmps_ChkPrepFlg(SFD sfd);

static Sint32 sfmps_GetPrepDst(SFD sfd);

static void sfmps_SetPrepDst(SFD sfd, Sint32 flg);

static Bool sfmps_IsPrepEnd(SFD sfd);

static void sfmps_AdjustAvPlay(SFD sfd);

static void sfmps_GetStmNum(SFD sfd, Sint32 *naud, Sint32 *nvid);

static void sfmps_SetMvInf(SFD sfd);

static void sfmps_SetMpsHd(SFD sfd);

static void sfmps_SetMpsRaw(SFD sfd, MPS mps, Uint8 *data, Sint32 len);

static void sfmps_UpdateFlow(SFD sfd, Sint32 nbyte, Sint32 nskip);

static void sfmps_InitInf(SFMPS_WORK *wk);

static void sfmps_ErrFn(void *obj, Sint32 code);

static Sint32 sfmps_DestroySub(MPS mps);

static void sfmps_SetCustomPketLen(SFD sfd);

static Sint32 sfmps_ReprocessHdr(SFD sfd, SFMPS_WORK *wk, SFSEE_SHDR *shdr);

static SFSEE_SHDR *sfmps_GetHd(SFD sfd);

const SFD_TR_IF SFD_tr_sd_mps = {{
    SFMPS_Init,
    SFMPS_Finish,
    SFMPS_ExecServer,
    SFMPS_Create,
    SFMPS_Destroy,
    SFMPS_Standby,
    SFMPS_Start,
    SFMPS_Stop,
    SFMPS_Pause,
    SFMPS_GetWrite,
    SFMPS_AddWrite,
    SFMPS_GetRead,
    SFMPS_AddRead,
    SFMPS_Seek,
}};

static const SFMPS_COPYFN sfmps_CopyPketFn[4] = {
    sfmps_CopyAudio,
    sfmps_CopyVideo,
    sfmps_CopyPrvate,
    sfmps_CopyPadding,
};

/* Registers a stream joint that receives the raw payload of element stream `stmid` (0xBC..0xFF)
 * instead of the internal buffers, with a notification callback (side audio streams). */
Sint32 SFD_SetElementOutSj(SFD sfd, Sint32 stmid, SJ sj, void (*fn)(void *obj, Sint32 stmid),
                           void *obj) {
    SFMPS_WORK *wk;

    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, SFD_ERR_SETELEMOUTSJ);
    }
    if (stmid < SFMPS_STMID_MIN || stmid > SFMPS_STMID_MAX) {
        return 0;
    }
    wk = SFMPS_WK(sfd);
    wk->outfn = fn;
    wk->outobj = obj;
    wk->outsj[stmid - SFMPS_STMID_MIN] = sj;
    return 0;
}

/* Library init: checks the work size (spins on a mismatch) and initialises the MPS parser with 8
 * handles. */
static Sint32 SFMPS_Init(void) {
    if (sfmps_ChkFatal() != 0) {
        for (;;) {
        }
    }
    if (MPS_Init(SFMPS_NUM_HN, sfmps_libwork) != 0) {
        return SFLIB_SetErr(NULL, SFMPS_ERR_INIT);
    }
    copy_sj_error = 0;
    return 0;
}

/* The driver's work has to fit into its place in the handle. */
static Sint32 sfmps_ChkFatal(void) {
    Sint32 wksize = sizeof(SFMPS_WORK);

    if (wksize > SFMPS_WORK_MAX) {
        return SFLIB_SetErr(NULL, SFMPS_ERR_WORKSIZE);
    }
    return 0;
}

/* Library finish: MPS parser. */
static Sint32 SFMPS_Finish(void) {
    MPS_Finish();
    return 0;
}

/* Driver ExecServer (SFD_tr_sd_mps interface entry 2). */
static Sint32 SFMPS_ExecServer(SFD sfd) {
    return sfmps_ExecServerSub(sfd);
}

/* Demux pass, unless all outputs have terminated. */
static Sint32 sfmps_ExecServerSub(SFD sfd) {
    Sint32 ret;

    if (sfmps_GetTermDst(sfd) == 1) {
        return 0;
    }
    sfmps_SetSystemFn(sfd);
    ret = sfmps_DecodeSomeUnit(sfd);
    if (sfd->stat == SFD_STAT_PREP) {
        sfmps_ProcPrep(sfd);
    }
    return ret;
}

/* Hands the user's system-header callback (conds SFD_COND_SYSFN/SYSOBJ) to the parser. */
static void sfmps_SetSystemFn(SFD sfd) {
    MPS mps = SFMPS_MPS(sfd);

    MPS_SetSystemFn(mps, (MPS_SYSTEMFN)SFSET_GetCond(sfd, SFD_COND_SYSFN),
                    (void *)SFSET_GetCond(sfd, SFD_COND_SYSOBJ));
}

/* Decodes units until the input ring runs dry or an output is full. */
static Sint32 sfmps_DecodeSomeUnit(SFD sfd) {
    Sint32 ret;
    Uint8 *data;
    Sint32 tot;
    Sint32 len;
    Sint32 total;
    Sint32 skiptot;
    Sint32 nbyte;
    Sint32 nskip;

    ret = 0;
    skiptot = 0;
    tot = 0;
    while (tot < 0x7FFFFFFF) {
        ret = sfmps_RingGetRead(sfd, &data, &len, &total);
        if (ret != 0) {
            break;
        }
        ret = sfmps_DecodeOneUnit(sfd, data, len, &nbyte, &nskip, total);
        if (ret != 0) {
            break;
        }
        if (nbyte == 0) {
            break;
        }
        ret = sfmps_RingAddRead(sfd, nbyte);
        if (ret != 0) {
            break;
        }
        skiptot += nskip;
        tot += nbyte;
    }
    sfmps_UpdateFlow(sfd, tot, skiptot);
    return ret;
}

/* The readable region of the input ring buffer: its first part and the length of both. */
static Sint32 sfmps_RingGetRead(SFD sfd, Uint8 **data, Sint32 *len, Sint32 *total) {
    SFBUF_RINF inf;
    Sint32 ret;

    ret = SFBUF_RingGetRead(sfd, sfd->tr[SFMPS_TR].bufin, &inf);
    if (ret != 0) {
        return ret;
    }
    *len = inf.ck1.len;
    *total = inf.ck1.len + inf.ck2.len;
    *data = (Uint8 *)inf.ck1.data;
    return 0;
}

/* Consumes `nbyte` bytes of the system input ring. */
static Sint32 sfmps_RingAddRead(SFD sfd, Sint32 nbyte) {
    Sint32 err;
    Sint32 ret;

    err = SFBUF_RingAddRead(sfd, sfd->tr[SFMPS_TR].bufin, nbyte);
    ret = 0;
    if (err != 0) {
        ret = err;
    }
    return ret;
}

/* Decode one unit from the input ring. The system driver and its MPS handle must be live.
 * len is the readable span at data and total includes the next span across the wrap. The
 * caller supplies separate counters for the bytes consumed and the bytes skipped. */
static Sint32 sfmps_DecodeOneUnit(SFD sfd, Uint8 *data, Sint32 len, Sint32 *nbyte, Sint32 *nskip,
                                  Sint32 total) {
    Sint32 ret = 0;
    SFMPS_WORK *wk;
    MPS mps;
    Sint32 delim;
    Sint32 flags;
    Sint32 hdrlen;
    Sint32 copied;
    Sint32 cres;
    Sint32 term;

    *nskip = *nbyte = 0;
    wk = SFMPS_WK(sfd);
    mps = wk->mps;
    if (!sfmps_ChkSupply(sfd, data, len, total)) {
        return 0;
    }
    if (len >= 4) {
        delim = MPS_CheckDelim(data);
    } else {
        delim = 0;
    }
    MPS_SetPsMapFn(mps, (void *)SFSET_GetCond(sfd, SFD_COND_PSMAPFN),
                   (void *)SFSET_GetCond(sfd, SFD_COND_PSMAPOBJ));
    MPS_SetPesFn(mps, (MPS_PESFN)SFSET_GetCond(sfd, SFD_COND_PESFN),
                 (void *)SFSET_GetCond(sfd, SFD_COND_PESOBJ));
    if (MPS_DecHd(mps, data, len, &hdrlen, &flags) != 0) {
        ret = SFLIB_SetErr(sfd, SFMPS_ERR_DECHD);
    }
    if (flags & MPS_DELIM_SYSHD) {
        sfmps_SetMpsRaw(sfd, mps, data, len);
    }
    if (flags == MPS_DELIM_END && SFCON_IsEndcodeSkip(sfd) != 0) {
        sfmps_Concat(sfd);
        *nbyte = 4;
        wk->skip = 4;
    } else if (flags == MPS_DELIM_END && SFCON_IsSystemEndcodeSkip(sfd) != 0) {
        *nbyte = 4;
        wk->skip = 4;
    } else if (delim == 0) {
        sfmps_SkipNext(sfd, data, len, nskip);
        *nbyte = *nskip;
        if (*nskip > 0 && wk->skip >= 0) {
            if (wk->skip >= sfd->prm.unit) {
                wk->skip += *nskip;
            } else if (wk->skip + *nskip > sfd->prm.unit) {
                *nskip = *nskip - (sfd->prm.unit - wk->skip);
                wk->skip = sfd->prm.unit + *nskip;
            } else {
                wk->skip += *nskip;
                *nskip = 0;
            }
        }
    } else if (!(flags & MPS_DELIM_PKET)) {
        sfmps_TermIfInTerm(sfd, &term);
        if (term == 0 && len > sfd->prm.unit) {
            if (hdrlen > 0) {
                *nbyte = hdrlen;
                *nskip = hdrlen;
            } else {
                *nbyte = 1;
                *nskip = 1;
            }
        }
    } else {
        data += hdrlen;
        len -= hdrlen;
        ret = sfmps_CopyPketData(sfd, data, len, &copied, &cres);
        if (cres == 1) {
            *nbyte = hdrlen + copied;
        }
        wk->skip = -1;
    }
    return ret;
}

/* Skip a zero-filled read unit only with three more bytes available. Otherwise scan for
 * a pack, packet or program end. A system header alone does not stop this scan. The input
 * unit is positive and unit + 3 must fit in Sint32. Sonic Adventure 2 has an older version
 * without the scan, called sfmps_SkipZeroPack. */
static void sfmps_SkipNext(SFD sfd, Uint8 *data, Sint32 len, Sint32 *nskip) {
    Sint32 unit;
    Sint32 delim;
    Sint32 skipped;

    *nskip = 0;
    unit = sfd->prm.unit;
    if (len >= unit + 3 && sfmps_IsZero((const Sint8 *)data, unit)) {
        *nskip = unit;
        return;
    }

    skipped = 0;
    while (len >= 4) {
        delim = MPS_CheckDelim(data) & (MPS_DELIM_PACK | MPS_DELIM_PKET | MPS_DELIM_END);
        if (delim != 0) {
            *nskip = skipped;
            return;
        }
        skipped++;
        data++;
        len--;
    }
    if (len > 0 && len < 4 && sfmps_IsEndOfRingBuf(sfd, data + len)) {
        skipped += len;
    }
    *nskip = skipped;
}

/* all bytes of a possible padding unit are zero */
static Bool sfmps_IsZero(const Sint8 *p, Sint32 n) {
    Sint32 i;

    for (i = 0; i < n; i++) {
        if (*p++ != 0) {
            return FALSE;
        }
    }
    return TRUE;
}

/* Whether the data ends at the end of the ring's memory. A memory buffer with either extension
 * field set keeps the tail for the next read. */
static Bool sfmps_IsEndOfRingBuf(SFD sfd, const Uint8 *end) {
    SFBUF_SUP *sup = sfmps_GetSupSj(sfd);

    if (sup->kind == 0 && (sup->xsize != 0 || sup->x14 != 0)) {
        return FALSE;
    }
    if ((Uint32)end == sup->ofst + sup->size) {
        return TRUE;
    }
    return FALSE;
}

/* The memory or stream joint behind the input buffer. */
static SFBUF_SUP *sfmps_GetSupSj(SFD sfd) {
    SFBUF_WORK *bufs = sfd->buf;

    return &bufs[sfd->tr[SFMPS_TR].bufin].u.ring.sup;
}

/* copies the payload of the packet whose header was just decoded */
static Sint32 sfmps_CopyPketData(SFD sfd, Uint8 *data, Sint32 len, Sint32 *nbyte, Sint32 *result) {
    Sint32 ret = 0;
    SFMPS_WORK *wk;
    MPS_PKETHD hd;
    Sint32 stmid;
    Sint32 type;
    Sint32 idx;
    Sint32 plen;
    Sint64 pts;
    SJ sj;

    *nbyte = 0;
    *result = 0;
    wk = SFMPS_WK(sfd);
    if (MPS_GetPketHd(wk->mps, &hd) != 0) {
        ret = SFLIB_SetErr(sfd, SFMPS_ERR_PKETHD);
    }
    plen = hd.datalen;
    stmid = hd.stream_id;
    type = hd.type;
    idx = hd.idx;
    pts = hd.pts;
    if (plen < 0) {
        return SFLIB_SetErr(sfd, SFMPS_ERR_PKETLEN);
    }
    if (plen == 0) {
        *nbyte = 0;
        *result = 1;
        return 0;
    }
    if (len < plen) {
        sfmps_TermIfInTerm(sfd, NULL);
        return 0;
    }
    sj = wk->outsj[stmid - SFMPS_STMID_MIN];
    if (sj != NULL) {
        *result = sfmps_CopyElemOutSj(sj, wk->outfn, wk->outobj, stmid, data, plen);
    } else {
        *result = sfmps_CopyPketFn[type](sfd, idx, data, plen, pts);
    }
    switch (*result) {
    case 1:
        *nbyte = plen;
        break;
    case 0:
        break;
    default:
        ret = *result;
        break;
    }
    return ret;
}

/* Copies a payload into the joint that SFD_SetElementOutSj registered, and reports it. */
static Sint32 sfmps_CopyElemOutSj(SJ sj, void (*fn)(void *obj, Sint32 stmid), void *obj,
                                  Sint32 stmid, Uint8 *data, Sint32 len) {
    Sint32 ret;

    ret = sfmps_CopySj(sj, data, len);
    if (ret == 1 && fn != NULL) {
        fn(obj, stmid);
    }
    return ret;
}

/* Audio packet: when audio is on, selects the audio stream (cond 0x1F..), drops other streams,
 * tracks the minimum audio PTS (start alignment) and copies the payload into the audio ring (buf
 * 2). */
static Sint32 sfmps_CopyAudio(SFD sfd, Sint32 stmid, Uint8 *data, Sint32 len, Sint64 pts) {
    SFD_TR *tr = &sfd->tr[SFMPS_TR];
    SFMPS_WORK *wk;
    Sint32 cur;
    Bool chg;
    Sint64 min;

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) == 0) {
        return 1;
    }
    wk = (SFMPS_WORK *)tr->hn;
    if (wk->cur_aud == -1) {
        wk->cur_aud = stmid;
    }
    if (wk->first_aud == -1) {
        wk->first_aud = stmid;
    }
    cur = SFSET_GetCond(sfd, SFD_COND_AUD_STMID);
    if (cur != -1) {
        if (SFSET_GetCond(sfd, SFD_COND_STMID_STRICT) != 0) {
            chg = (stmid < wk->last_aud);
        } else {
            chg = (stmid == wk->first_aud);
        }
        if (chg) {
            wk->cur_aud = cur;
        }
    }
    wk->last_aud = stmid;
    if (wk->cur_aud != stmid) {
        return 1;
    }
    if (pts >= 0) {
        min = wk->pts_min;
        if (pts < min) {
            min = pts;
        }
        wk->pts_min = min;
        min = wk->pts_min2;
        if (pts < min) {
            min = pts;
        }
        wk->pts_min2 = min;
    }
    return sfmps_CopyDstBuft(sfd, tr->bufout[1], data, len, pts);
}

/* Whether a video packet starts with a sequence header (00 00 01 B3) or a group of pictures (00 00
 * 01 B8).
 *
 * Matching workaround: the function is inferred, its name too. Each test sets the result on its
 * own, as the returns of an expanded function do; the tests in one condition share one branch. No
 * release keeps a copy, the PlayStation 2 one has it expanded as well. Revisit if a release with
 * the function turns up. */
static Bool sfmps_IsVideoHead(const Sint8 *p, Sint32 len) {
    if (len < 4) {
        return FALSE;
    }
    if ((Uint8)p[0] != 0) {
        return FALSE;
    }
    if ((Uint8)p[1] != 0) {
        return FALSE;
    }
    if ((Uint8)p[2] != 1) {
        return FALSE;
    }
    if ((Uint8)p[3] == 0xB3) {
        return TRUE;
    }
    return (Uint8)p[3] == 0xB8;
}

/* Video packet: when video is on, selects the video stream on the first packet (cond 0x1D/0x1E
 * policy), drops packets of other video streams, and copies the payload into the video ring (buf 1)
 * with its PTS. */
static Sint32 sfmps_CopyVideo(SFD sfd, Sint32 stmid, Uint8 *data, Sint32 len, Sint64 pts) {
    SFD_TR *tr = &sfd->tr[SFMPS_TR];
    SFMPS_WORK *wk;
    Sint32 cur;
    Bool chg;

    if (SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) == 0) {
        return 1;
    }
    wk = (SFMPS_WORK *)tr->hn;
    if (wk->cur_vid == -1) {
        wk->cur_vid = sfmps_AutoVchPlay(sfd, stmid);
    }
    if (wk->first_vid == -1) {
        wk->first_vid = stmid;
    }
    cur = SFSET_GetCond(sfd, SFD_COND_VID_STMID);
    if (cur != -1) {
        if (SFSET_GetCond(sfd, SFD_COND_STMID_STRICT) != 0) {
            chg = (stmid < wk->last_vid);
        } else {
            chg = (stmid == wk->first_vid);
        }
        if (chg && wk->cur_vid != cur) {
            if (sfmps_IsVideoHead((const Sint8 *)data, len)) {
                wk->cur_vid = cur;
            }
        }
    }
    wk->last_vid = stmid;
    if (wk->cur_vid != stmid) {
        return 1;
    }
    return sfmps_CopyDstBuft(sfd, tr->bufout[0], data, len, pts);
}

/* The video stream to play when the user has not chosen one: the first (cond 0x3B 0 or 1), or the
 * third when there are several (2). */
static Sint32 sfmps_AutoVchPlay(SFD sfd, Sint32 stmid) {
    Sint32 naud;
    Sint32 nvid;
    Sint32 ret;

    switch (SFSET_GetCond(sfd, SFD_COND_VID_SELECT)) {
    case 1:
        ret = stmid;
        break;
    case 2:
        sfmps_GetStmNum(sfd, &naud, &nvid);
        if (nvid >= 2) {
            ret = 2;
        } else {
            ret = stmid;
        }
        break;
    case 0:
    default:
        ret = stmid;
        break;
    }
    return ret;
}

/* Private stream 1/2 packet: a Sofdec header packet goes to the header analyser (SFHDS_SetHdr; when
 * flagged also to user channel 0 with its 0x12-byte packet header), any other private payload to
 * the user output channel of its stream id (the MW player's additional-info ring). */
static Sint32 sfmps_CopyPrvate(SFD sfd, Sint32 stmid, Uint8 *data, Sint32 len, Sint64 pts) {
    Sint32 result;
    Sint32 ret;

    if (SFHDS_SetHdr(sfd, stmid, data, len, &result)) {
        sfmps_SetCustomPketLen(sfd);
        if (result != 0) {
            data -= 0x12;
            len += 0x12;
            sfmps_CopyUsrSj(sfd, 0, data, len);
        }
        return 1;
    }
    ret = sfmps_CopyUsrSj(sfd, stmid, data, len);
    return ret;
}

/* Copies a private payload to user-output channel `chno`, if the handle has a user output buffer
 * and the channel a stream joint, and reports it. */
static Sint32 sfmps_CopyUsrSj(SFD sfd, Sint32 chno, Uint8 *data, Sint32 len) {
    SFUO_CH ch;
    SJ sj;
    void (*usrfn)(SFD sfd, Sint32 chno);
    void (*sysfn)(void *obj, Sint32 chno);
    void *sysobj;
    Sint32 ret;
    Sint32 buf = sfd->tr[SFMPS_TR].bufout[2];

    if (buf == SFD_BUF_NUM) {
        return 1;
    }
    SFBUF_GetUoch(sfd, buf, chno, &ch);
    sj = ch.sj;
    usrfn = ch.usrfn;
    sysfn = ch.sysfn;
    sysobj = ch.sysobj;
    if (sj == NULL) {
        return 1;
    }
    ret = sfmps_CopySj(sj, data, len);
    if (ret == 1) {
        if (usrfn != NULL) {
            usrfn(sfd, chno);
        }
        if (sysfn != NULL) {
            sysfn(sysobj, chno);
        }
    }
    return ret;
}

/* copies `len` bytes into a user stream joint; the whole payload has to fit */
static Sint32 sfmps_CopySj(SJ sj, Uint8 *data, Sint32 len) {
    Sint32 n;

    if (SJ_GetNumData(sj, SJ_LIN_FREE) < len) {
        return 0;
    }
    n = sfmps_ExecCopySj(sj, data, len);
    if (n == 0) {
        return 0;
    }
    len -= n;
    data += n;
    if (len > 0) {
        n = sfmps_ExecCopySj(sj, data, len);
        if (n != len) {
            copy_sj_error++;
        }
    }
    return 1;
}

/* Copies as much as the next free chunk holds, and returns how much. */
static Sint32 sfmps_ExecCopySj(SJ sj, Uint8 *data, Sint32 len) {
    SJCK ck;

    SJ_GetChunk(sj, SJ_LIN_FREE, len, &ck);
    MEM_Copy(ck.data, data, ck.len);
    SJ_PutChunk(sj, SJ_LIN_DATA, &ck);
    return ck.len;
}

/* Padding stream packets are dropped (always consumed). */
static Sint32 sfmps_CopyPadding(SFD sfd, Sint32 stmid, Uint8 *data, Sint32 len, Sint64 pts) {
    return 1;
}

/* Copies the data of a packet into the ring buffer buf and notes its time stamp. */
static Sint32 sfmps_CopyDstBuft(SFD sfd, Sint32 buf, Uint8 *data, Sint32 len, Sint64 pts) {
    SFBUF_RINF inf;
    SFPTS_ENT ent;
    SFPTS_ENT ent2;
    Sint32 full;
    Sint32 ret;
    Sint8 *p1;
    Sint32 n1;
    Sint8 *p2;
    Sint32 rsv;

    ret = SFBUF_RingGetWrite(sfd, buf, &inf);
    if (ret != 0) {
        return ret;
    }
    p1 = inf.ck1.data;
    n1 = inf.ck1.len;
    p2 = inf.ck2.data;
    rsv = inf.rsv[1];
    if (len > n1 + inf.ck2.len) {
        return 0;
    }
    if (buf == 1) {
        if (pts >= 0) {
            if (SFPTS_IsPtsQueFull(sfd, buf) != 0) {
                return 0;
            }
            ent.pts = pts;
            ent.pos = (Uint32)p1;
            ent.len = len;
            ret = SFPTS_WritePtsQue(sfd, buf, &ent, &full);
            if (ret != 0) {
                return ret;
            }
        }
    } else if (buf == 2) {
        if (SFPLY_SetPtsInfo != NULL) {
            ent2.pts = pts;
            ent2.pos = len;
            if (SFPLY_SetPtsInfo(&SFD_TIM(sfd)->ptsm, &ent2) == -1) {
                return 0;
            }
        }
    }
    if (len <= n1) {
        MEM_Copy(p1, data, len);
    } else {
        MEM_Copy(p1, data, n1);
        MEM_Copy(p2, data + n1, len - n1);
    }
    ret = SFBUF_RingAddWrite(sfd, buf, len, rsv);
    if (ret != 0) {
        return ret;
    }
    return 1;
}

/* All three output buffers terminate when the input buffer has. (PS2 0x1AB330, which gets a second
 * argument and passes it on to 0x1B3030 after setting the three flags) */
static void sfmps_SetTermDst(SFD sfd) {
    SFD_TR *tr = &sfd->tr[SFMPS_TR];

    SFBUF_SetTermFlg(sfd, tr->bufout[1], 1);
    SFBUF_SetTermFlg(sfd, tr->bufout[0], 1);
    SFBUF_SetTermFlg(sfd, tr->bufout[2], 1);
}

/* 1 when all three output buffers have terminated. */
static Sint32 sfmps_GetTermDst(SFD sfd) {
    SFD_TR *tr = &sfd->tr[SFMPS_TR];
    Sint32 aud;
    Sint32 vid;
    Sint32 uo;

    aud = SFBUF_GetTermFlg(sfd, tr->bufout[1]);
    vid = SFBUF_GetTermFlg(sfd, tr->bufout[0]);
    uo = SFBUF_GetTermFlg(sfd, tr->bufout[2]);
    return aud & vid & uo;
}

static void sfmps_Concat(SFD sfd) {
    SFMPS_WK(sfd)->concat_cnt++;
}

/* Whether there is a unit to decode. The first end code records the position just past it; a
 * partial or unrecognised code leaves the flag alone. */
static Bool sfmps_ChkSupply(SFD sfd, Uint8 *data, Sint32 len, Sint32 total) {
    SFD_TR *tr = &sfd->tr[SFMPS_TR];
    SFMPS_WORK *wk = (SFMPS_WORK *)tr->hn;
    Sint32 bufin = tr->bufin;
    Sint32 delim;
    Sint32 term;

    if (len >= 4) {
        delim = MPS_CheckDelim(data);
        if (delim == MPS_DELIM_END) {
            if (tr->endpos < 0) {
                tr->endpos = SFBUF_GetRTot(sfd, bufin) + 4;
            }
            wk->endcode = 1;
        } else if (delim != 0) {
            wk->endcode = 0;
        }
    } else {
        delim = 0;
    }
    if (sfmps_IsEffectiveEndcode(sfd, delim)) {
        sfmps_SetTermDst(sfd);
        return FALSE;
    }
    if (total < 4) {
        sfmps_TermIfInTerm(sfd, &term);
        if (term != 0) {
            return FALSE;
        }
    }
    if (len < 0x40) {
        if (delim == MPS_DELIM_PACK || delim == MPS_DELIM_PKET) {
            sfmps_TermIfInTerm(sfd, NULL);
            return FALSE;
        }
        return TRUE;
    }
    return TRUE;
}

/* An end code that ends the stream: one that concatenated play does not skip. */
static Bool sfmps_IsEffectiveEndcode(SFD sfd, Sint32 delim) {
    if (delim != MPS_DELIM_END) {
        return FALSE;
    }
    if (SFCON_IsEndcodeSkip(sfd) != 0 || SFCON_IsSystemEndcodeSkip(sfd) != 0) {
        return FALSE;
    }
    return TRUE;
}

/* If the system input ring terminated, terminates the three output buffers; *term reports it. */
static void sfmps_TermIfInTerm(SFD sfd, Sint32 *term) {
    SFD_TR *tr = &sfd->tr[SFMPS_TR];
    Sint32 flg;

    if (SFBUF_GetTermFlg(sfd, tr->bufin) == 1) {
        sfmps_SetTermDst(sfd);
        flg = 1;
    } else {
        flg = 0;
    }
    if (term != NULL) {
        *term = flg;
    }
}

/* PREP-state bookkeeping each pass. */
static void sfmps_ProcPrep(SFD sfd) {
    Sint32 naud;
    Sint32 nvid;

    sfmps_GetStmNum(sfd, &naud, &nvid);
    sfmps_ChkPrepFlg(sfd);
    sfmps_SetMvInf(sfd);
    sfmps_AdjustAvPlay(sfd);
    sfmps_SetMpsHd(sfd);
}

/* Marks the three output buffers prepared once the input ring holds enough. */
static void sfmps_ChkPrepFlg(SFD sfd) {
    Sint32 bufin;

    if (sfmps_GetPrepDst(sfd) == 1) {
        return;
    }
    bufin = sfd->tr[SFMPS_TR].bufin;
    if (SFBUF_GetPrepFlg(sfd, bufin) != 1) {
        return;
    }
    if (sfmps_IsPrepEnd(sfd)) {
        sfmps_SetPrepDst(sfd, 1);
    }
}

/* 1 when an output buffer is prepared. */
static Sint32 sfmps_GetPrepDst(SFD sfd) {
    SFD_TR *tr = &sfd->tr[SFMPS_TR];
    Sint32 aud;
    Sint32 vid;
    Sint32 uo;

    aud = SFBUF_GetPrepFlg(sfd, tr->bufout[1]);
    vid = SFBUF_GetPrepFlg(sfd, tr->bufout[0]);
    uo = SFBUF_GetPrepFlg(sfd, tr->bufout[2]);
    return aud | vid | uo;
}

static void sfmps_SetPrepDst(SFD sfd, Sint32 flg) {
    SFD_TR *tr = &sfd->tr[SFMPS_TR];

    SFBUF_SetPrepFlg(sfd, tr->bufout[1], flg);
    SFBUF_SetPrepFlg(sfd, tr->bufout[0], flg);
    SFBUF_SetPrepFlg(sfd, tr->bufout[2], flg);
}

/* The input ring has received cond 0x16 bytes, or its whole size when that is less. */
static Bool sfmps_IsPrepEnd(SFD sfd) {
    SFBUF_SUP *sup = sfmps_GetSupSj(sfd);
    Sint32 size = sfd->prm.size[0];
    Sint32 need = sfd->cond[SFD_COND_PREPSIZE];

    if (size <= 0) {
        size = sup->size;
    }
    if (size <= 0) {
        size = need;
    }
    if (size < need) {
        need = size;
    }
    return SFBUF_GetWTot(sfd, SFBUF_SYSTEM) >= need;
}

/* Auto-off: a stream with a zero bound in the system headers and nothing written to its
 * buffer by the time the other stream's output driver is prepared is switched off (audio
 * waits for the video output, video for the audio output). */
static void sfmps_AdjustAvPlay(SFD sfd) {
    SFMPS_WORK *wk = SFMPS_WK(sfd);

    if (SFSET_GetCond(sfd, SFD_COND_AUDIO_ON) != 0 &&
        SFSET_GetCond(sfd, SFD_COND_AUDIO_AUTO_OFF) != 0 && SFBUF_GetWTot(sfd, SFBUF_AUDIO) == 0 &&
        wk->naud == 0 && SFTRN_GetPrepFlg(sfd, SFVOM_TR) != 0) {
        SFSET_SetCond(sfd, SFD_COND_AUDIO_ON, 0);
    }
    if (SFSET_GetCond(sfd, SFD_COND_VIDEO_ON) != 0 &&
        SFSET_GetCond(sfd, SFD_COND_VIDEO_AUTO_OFF) != 0 && SFBUF_GetWTot(sfd, SFBUF_VIDEO) == 0 &&
        wk->nvid == 0 && SFTRN_GetPrepFlg(sfd, SFAOAP_TR) != 0) {
        SFSET_SetCond(sfd, SFD_COND_VIDEO_ON, 0);
    }
}

/* Stream counts from the three system headers. (PS2 0x1AB930) */
static void sfmps_GetStmNum(SFD sfd, Sint32 *naud, Sint32 *nvid) {
    SFMPS_WORK *wk = SFMPS_WK(sfd);
    MPS mps = wk->mps;
    MPS_SYSHD hd;
    Sint32 a = 0;
    Sint32 v = 0;
    Sint32 i;

    for (i = 0; i < 3; i++) {
        MPS_GetSysHd(mps, &hd, i);
        a = (a > hd.audio_bound) ? a : hd.audio_bound;
        v = (v > hd.video_bound) ? v : hd.video_bound;
    }
    wk->naud = a;
    wk->nvid = v;
    *naud = wk->naud;
    *nvid = wk->nvid;
}

/* Records the mux rate and whether the system header calls it fixed, and publishes the stream
 * counts. */
static void sfmps_SetMvInf(SFD sfd) {
    SFMPS_WORK *wk = SFMPS_WK(sfd);
    MPS mps = wk->mps;
    SFD_MVINF *mvinf = &sfd->mvinf;
    MPS_PACKHD packhd;
    MPS_SYSHD syshd;

    MPS_GetPackHd(mps, &packhd);
    if (packhd.mux_rate != -1 && packhd.mux_rate > 0) {
        mvinf->mux_rate = packhd.mux_rate;
    }
    MPS_GetSysHd(mps, &syshd, 1);
    if (syshd.fixed_flag != -1) {
        mvinf->fixflg = syshd.fixed_flag;
    }
    if (mvinf->numelem_aud == -1) {
        mvinf->numelem_aud = wk->naud;
    }
    if (mvinf->numelem_vid == -1) {
        mvinf->numelem_vid = wk->nvid;
    }
}

/* Fills the seek work's system stream analysis. */
static void sfmps_SetMpsHd(SFD sfd) {
    SFMPS_WORK *wk;
    SFSEE_SHDR *shdr;
    SFTIM_WORK *tim;
    SFD_MVINF *mvinf;

    shdr = sfmps_GetHd(sfd);
    if (shdr == NULL) {
        return;
    }
    wk = SFMPS_WK(sfd);
    if (wk->pts_min2 == INT64_MAX_VAL) {
        return;
    }
    tim = SFD_TIM(sfd);
    mvinf = &sfd->mvinf;
    tim->as_pts = wk->pts_min2 - shdr->pts_min;
    if (shdr->analyzed == 0) {
        shdr->byterate = mvinf->mux_rate * 50;
        shdr->fixflg = mvinf->fixflg;
        shdr->nvid = wk->nvid;
        shdr->naud = wk->naud;
        shdr->pts_base = tim->pts_base;
        shdr->pts_min = wk->pts_min;
        shdr->stmid_vid = wk->first_vid;
        shdr->stmid_aud = wk->first_aud;
    }
}

/* Save a raw system header for seeking. Prefer the video row when both bounds are set.
 * SFMPS_Seek feeds the video and audio rows back to the parser in that order. The name
 * and grouping follow Sonic Adventure 2, with this version's 0xB0-byte rows. */
static void sfmps_SetMpsRaw(SFD sfd, MPS mps, Uint8 *data, Sint32 len) {
    SFSEE_SHDR *shdr;
    SFSEE_SYSHD *saved;
    MPS_SYSHD syshd;
    Uint8 *destination;
    Sint32 copySize;

    shdr = sfmps_GetHd(sfd);
    if (shdr == NULL || shdr->analyzed != 0) {
        return;
    }
    saved = &shdr->syshd;
    MPS_GetLastSysHd(mps, &syshd);
    copySize = (len < (Sint32)sizeof(saved->data[0])) ? len : (Sint32)sizeof(saved->data[0]);
    if (syshd.video_bound > 0) {
        saved->len[0] = copySize;
        destination = saved->data[0];
    } else if (syshd.audio_bound > 0) {
        saved->len[1] = copySize;
        destination = saved->data[1];
    } else {
        return;
    }
    MEM_Copy(destination, data, copySize);
}

/* Adds a pass to the counters of the system stream, when its buffer has a stream joint. */
static void sfmps_UpdateFlow(SFD sfd, Sint32 nbyte, Sint32 nskip) {
    SJ sj = sfd->buf[SFBUF_SYSTEM].u.ring.sup.sj;
    Sint32 wcnt;
    Sint32 rcnt;

    if (sj == NULL) {
        return;
    }
    SFBUF_GetFlowCnt(sj, &wcnt, &rcnt);
    sfd->plyinf.system.supplied = SFBUF_UpdateFlowCnt(sfd->plyinf.system.supplied, wcnt);
    sfd->plyinf.system.consumed += nbyte;
    sfd->plyinf.system.discarded += nskip;
}

/* Driver Create: resets the demux work and creates the MPS parser with sfmps_ErrFn as its error
 * callback. */
static Sint32 SFMPS_Create(SFD sfd) {
    SFMPS_WORK *wk = &sfd->mps;
    MPS mps;

    sfd->tr[SFMPS_TR].hn = wk;
    sfmps_InitInf(wk);
    mps = MPS_Create();
    if (mps == NULL) {
        return SFLIB_SetErr(NULL, SFMPS_ERR_CREATE);
    }
    if (MPS_SetErrFn(mps, sfmps_ErrFn, sfd) != 0) {
        sfmps_DestroySub(mps);
        return SFLIB_SetErr(NULL, SFMPS_ERR_SETERRFN);
    }
    wk->mps = mps;
    return 0;
}

/* No streams seen, PTS minimum unknown, no end code, no user element output joints. */
static void sfmps_InitInf(SFMPS_WORK *wk) {
    int i;

    wk->mps = NULL;
    wk->nvid = 0;
    wk->naud = 0;
    wk->pts_min = INT64_MAX_VAL;
    wk->pts_min2 = INT64_MAX_VAL;
    wk->concat_cnt = 0;
    wk->last_vid = 0x7FFFFFFF;
    wk->last_aud = 0x7FFFFFFF;
    wk->first_vid = -1;
    wk->first_aud = -1;
    wk->cur_vid = -1;
    wk->cur_aud = -1;
    wk->endcode = 0;
    for (i = 0; i < SFMPS_OUTSJ_NUM; i++) {
        wk->outsj[i] = NULL;
    }
    wk->outfn = NULL;
    wk->outobj = NULL;
    wk->skip = -1;
}

/* MPS parser errors -> the handle's SFLIB_SetErr. */
static void sfmps_ErrFn(void *obj, Sint32 code) {
    SFLIB_SetErr(obj, code);
}

/* Destroys the MPS parser handle. */
static Sint32 SFMPS_Destroy(SFD sfd) {
    if (sfmps_DestroySub(SFMPS_MPS(sfd)) != 0) {
        return SFLIB_SetErr(sfd, SFMPS_ERR_DESTROY);
    }
    return 0;
}

static Sint32 sfmps_DestroySub(MPS mps) {
    return MPS_Destroy(mps);
}

static Sint32 SFMPS_Standby(SFD sfd) {
    return 0;
}

static Sint32 SFMPS_Start(SFD sfd) {
    return 0;
}

static Sint32 SFMPS_Stop(SFD sfd) {
    return 0;
}

static Sint32 SFMPS_Pause(SFD sfd) {
    return 0;
}

/* Not supported: error SFMPS_ERR_NOTSUPPORTED. */
static Sint32 SFMPS_GetWrite(SFD sfd) {
    return SFLIB_SetErr(sfd, SFMPS_ERR_NOTSUPPORTED);
}

/* Not supported: error SFMPS_ERR_NOTSUPPORTED. */
static Sint32 SFMPS_AddWrite(SFD sfd) {
    return SFLIB_SetErr(sfd, SFMPS_ERR_NOTSUPPORTED);
}

/* Not supported: error SFMPS_ERR_NOTSUPPORTED. */
static Sint32 SFMPS_GetRead(SFD sfd) {
    return SFLIB_SetErr(sfd, SFMPS_ERR_NOTSUPPORTED);
}

/* Not supported: error SFMPS_ERR_NOTSUPPORTED. */
static Sint32 SFMPS_AddRead(SFD sfd) {
    return SFLIB_SetErr(sfd, SFMPS_ERR_NOTSUPPORTED);
}

/* Seek support: re-feeds the saved pack/system headers to the MPS parser and restores the first
 * stream ids / SCR base / minimum PTS from the seek work; no-op without a seek work. */
static Sint32 SFMPS_Seek(SFD sfd) {
    SFSEE_SHDR *shdr = sfmps_GetHd(sfd);
    SFMPS_WORK *wk;
    Sint32 ret;

    if (shdr == NULL) {
        return 0;
    }
    if (shdr->analyzed == 0) {
        return 0;
    }
    wk = SFMPS_WK(sfd);
    SFHDS_ReprocessHdr(sfd);
    sfmps_SetCustomPketLen(sfd);
    ret = sfmps_ReprocessHdr(sfd, wk, shdr);
    if (ret != 0) {
        return ret;
    }
    wk->first_vid = shdr->stmid_vid;
    wk->first_aud = shdr->stmid_aud;
    SFD_TIM(sfd)->pts_base = shdr->pts_base;
    wk->pts_min = shdr->pts_min;
    return 0;
}

/* Called for each new header; does nothing in this version of the library. (PS2 0x1ABF80) */
static void sfmps_SetCustomPketLen(SFD sfd) {}

/* Feeds the saved headers, video first, to the parser. */
static Sint32 sfmps_ReprocessHdr(SFD sfd, SFMPS_WORK *wk, SFSEE_SHDR *shdr) {
    MPS mps;
    SFSEE_SYSHD *syshd;
    Sint32 flags;
    Sint32 len;
    Sint32 ret1;
    Sint32 ret2;

    syshd = &shdr->syshd;
    mps = wk->mps;
    ret1 = MPS_DecHd(mps, syshd->data[0], syshd->len[0], &len, &flags);
    ret2 = MPS_DecHd(mps, syshd->data[1], syshd->len[1], &len, &flags);
    if (ret1 != 0 || ret2 != 0) {
        return SFLIB_SetErr(sfd, SFMPS_ERR_SEEK);
    }
    return 0;
}

/* the seek work's system stream analysis, when a seek work is attached and no concatenation
 * happened */
static SFSEE_SHDR *sfmps_GetHd(SFD sfd) {
    SFSEE_WORK *wk = sfd->see.wk;

    if (wk == NULL) {
        return NULL;
    }
    if (SFMPS_GetConcatCnt(sfd) > 0) {
        return NULL;
    }
    return &wk->shdr;
}

/* Program end codes passed so far in concatenated play (0 in a single-file movie). */
Sint32 SFMPS_GetConcatCnt(SFD sfd) {
    return SFMPS_WK(sfd)->concat_cnt;
}
