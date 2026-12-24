/* CRI Sofdec (sfd_buf.c): the buffers between the drivers. 0 to 2 are ring buffers (stream joints),
 * 3 and 5 the tables of the video frames, 4 and 6 sound output, 7 the channels of the user output.
 *
 * The names of sfbuf_IsSjRbf and sfbuf_IsSjMem are inferred; they are those that the decompilation
 * of Mortal Kombat: Deception uses. */
#include <stddef.h>

#include "CRI/sj.h"
#include "CRI/sfd.h"

#define SFBUF_TR_NONE 9
#define SFBUF_PRV_XSIZE 0x800

static const UUID *sfbuf_sjrbf_uuid;
static const UUID *sfbuf_sjmem_uuid;

static void sfbuf_MakeBufPtr(Sint8 **ptr, Sint32 *size, Sint8 *adr);
static Sint32 sfbuf_InitRingSj(SFBUF_WORK *bufs, Sint8 **ptr, Sint32 *size, Sint32 n, Sint32 xsize);
static Sint32 sfbuf_CreateSj(SFBUF_SUP *sup, Sint8 *adr, Sint32 size, Sint32 xsize);
static void sfbuf_DestroySjSub(SFD sfd, Sint32 n);
static void sfbuf_InitVfrmBuf(SFD sfd, SFBUF_WORK *bufs, Sint8 **ptr, Sint32 *size, Sint32 n);
static void sfbuf_InitAringBuf(SFBUF_WORK *bufs, Sint8 **ptr, Sint32 *size, Sint32 n);
static void sfbuf_InitUoSjBuf(SFBUF_WORK *bufs, Sint8 **ptr, Sint32 *size, Sint32 n);
static void sfbuf_InitBufData(SFBUF_WORK *buf, Sint32 mode, Sint32 used);
static void sfbuf_InitUoSj(SFUO_CH *uoch);
static Sint32 sfbuf_ChkSupSj(SFBUF_SUP *sup);
static Sint32 sfbuf_SetSupplySjSub(SFD sfd, SFBUF_SUP *sup, Sint32 n);
static void sfbuf_SetSupSj(SFBUF_RING *ring, SFBUF_SUP *sup, SFBUF_WORK *buf, Sint32 used);
static void sfbuf_InitConti(SFBUF_CONTI *conti);
static Sint32 sfbuf_RingGetSub(SFD sfd, Sint32 n, SFBUF_RINF *inf, Sint32 id);
static Sint32 sfbuf_RingAddSub(SFD sfd, Sint32 n, Sint32 nbyte, Sint32 id);
static void sfbuf_ResetConti(SFBUF_RING *ring);
static Sint32 sfbuf_PeekChunk(SJ sj, Sint32 id, SJCK *ck1, SJCK *ck2);
static Sint32 sfbuf_MoveChunk(SJ sj, Sint32 id, Sint32 nbyte);
static void sfbuf_InitUuid(void);
static Bool sfbuf_IsSjRbf(SJ sj);
static Bool sfbuf_IsSjMem(SJ sj);

/* Library init. */
void SFBUF_Init(void *work) {
    sfbuf_InitUuid();
}

/* Library finish: empty (its arguments, if any, are unused). */
void SFBUF_Finish(void *work) {}

/* Lays the eight buffers out back to back from prm->adr and initialises each for its use. */
Sint32 SFBUF_InitHn(SFD sfd, SFBUF_WORK *bufs, SFD_CREPRM *prm) {
    Sint8 *ptr[SFD_BUF_NUM];
    Sint32 *size = prm->size;
    Sint32 err;

    sfbuf_MakeBufPtr(ptr, size, (Sint8 *)prm->adr);
    err = sfbuf_InitRingSj(bufs, ptr, size, SFBUF_SYSTEM, size[SFBUF_SYSTEM] % prm->unit);
    if (err != 0) {
        return err;
    }
    err = sfbuf_InitRingSj(bufs, ptr, size, SFBUF_VIDEO, SFBUF_PRV_XSIZE);
    if (err != 0) {
        return err;
    }
    err = sfbuf_InitRingSj(bufs, ptr, size, SFBUF_AUDIO, 0);
    if (err != 0) {
        return err;
    }
    sfbuf_InitVfrmBuf(sfd, bufs, ptr, size, SFBUF_VFRM);
    sfbuf_InitAringBuf(bufs, ptr, size, SFBUF_AOUT);
    sfbuf_InitVfrmBuf(sfd, bufs, ptr, size, SFBUF_VFLT);
    sfbuf_InitAringBuf(bufs, ptr, size, SFBUF_AFLT);
    sfbuf_InitUoSjBuf(bufs, ptr, size, SFBUF_UO);
    return 0;
}

/* ptr[i] is the start of buffer i when the buffers follow one another from adr. */
static void sfbuf_MakeBufPtr(Sint8 **ptr, Sint32 *size, Sint8 *adr) {
    Sint32 i;

    for (i = 0; i < SFD_BUF_NUM; i++) {
        ptr[i] = adr;
        adr += size[i];
    }
}

/* Makes buffer n a ring buffer whose last xsize bytes are the wrap area; size 0 leaves it without
 * a supply. */
static Sint32 sfbuf_InitRingSj(SFBUF_WORK *bufs, Sint8 **ptr, Sint32 *size, Sint32 n,
                               Sint32 xsize) {
    SFBUF_WORK *buf = &bufs[n];
    SFBUF_SUP sup;
    Sint32 used;
    Sint32 mode;
    Sint32 err;

    if (size[n] == 0) {
        used = 0;
        mode = SFBUF_MODE_NONE;
    } else {
        used = 1;
        mode = SFBUF_MODE_RING;
        err = sfbuf_CreateSj(&sup, ptr[n], size[n], xsize);
        if (err != 0) {
            return err;
        }
        sfbuf_SetSupSj(&buf->u.ring, &sup, buf, 1);
    }
    sfbuf_InitBufData(buf, mode, used);
    return 0;
}

/* The supply of a ring buffer of `size` bytes at adr, xsize of them the wrap area. */
static Sint32 sfbuf_CreateSj(SFBUF_SUP *sup, Sint8 *adr, Sint32 size, Sint32 xsize) {
    Sint32 bsize = size - xsize;

    sup->kind = 0;
    sup->ofst = (Uint32)adr;
    sup->size = bsize;
    if (bsize <= 0) {
        return SFLIB_SetErr(NULL, 0xFF00040C);
    }
    sup->xsize = xsize;
    sup->x14 = 0;
    sup->sj = SJRBF_Create(adr, bsize, xsize);
    if (sup->sj == NULL) {
        return SFLIB_SetErr(NULL, 0xFF00040A);
    }
    return 0;
}

void SFBUF_DestroySj(SFD sfd) {
    sfbuf_DestroySjSub(sfd, 0);
    sfbuf_DestroySjSub(sfd, 1);
    sfbuf_DestroySjSub(sfd, 2);
}

/* Destroys the stream joint of buffer n when the library created it. */
static void sfbuf_DestroySjSub(SFD sfd, Sint32 n) {
    SFBUF_WORK *buf = &sfd->buf[n];
    SFBUF_RING *ring = &buf->u.ring;

    if (buf->mode == SFBUF_MODE_RING) {
        if (ring->sup.sj != NULL) {
            SJ_Destroy(ring->sup.sj);
            ring->sup.sj = NULL;
        }
    }
}

/* Video frame table (3/5): records the region and frees the frame slots. */
static void sfbuf_InitVfrmBuf(SFD sfd, SFBUF_WORK *bufs, Sint8 **ptr, Sint32 *size, Sint32 n) {
    SFBUF_WORK *buf = &bufs[n];
    Sint32 i;

    sfbuf_InitBufData(buf, SFBUF_MODE_VFRM, size[n] != 0);
    buf->u.vfrm.adr = (Uint32)ptr[n];
    buf->u.vfrm.size = size[n];
    buf->u.vfrm.x18 = 0;
    buf->u.vfrm.x1c = 0;
    buf->u.vfrm.vfrm = sfd->vfrm;
    for (i = 0; i < SFD_VFRM_NUM; i++) {
        buf->u.vfrm.vfrm[i].used = 0;
    }
}

/* Audio output buffer (4/6): records the region and clears the reserve words; used only when a size
 * was given. */
static void sfbuf_InitAringBuf(SFBUF_WORK *bufs, Sint8 **ptr, Sint32 *size, Sint32 n) {
    SFBUF_WORK *buf = &bufs[n];
    Sint32 i;

    sfbuf_InitBufData(buf, SFBUF_MODE_AOUT, size[n] != 0);
    buf->u.aout.adr = (Uint32)ptr[n];
    buf->u.aout.size = size[n];
    for (i = 0; i < 7; i++) {
        buf->u.aout.rsv[i] = 0;
    }
    buf->u.aout.rsv2[0] = 0;
    buf->u.aout.rsv2[1] = 0;
    buf->u.aout.rsv2[2] = 0;
}

/* User output channels (7): the region is not used. */
static void sfbuf_InitUoSjBuf(SFBUF_WORK *bufs, Sint8 **ptr, Sint32 *size, Sint32 n) {
    SFBUF_WORK *buf = &bufs[n];

    sfbuf_InitBufData(buf, SFBUF_MODE_UO, 1);
    sfbuf_InitUoSj(buf->u.uoch);
}

static void sfbuf_InitBufData(SFBUF_WORK *buf, Sint32 mode, Sint32 used) {
    buf->mode = mode;
    buf->used = used;
    buf->prepflg = 0;
    buf->termflg = 0;
    buf->in_tr = SFBUF_TR_NONE;
    buf->out_tr = SFBUF_TR_NONE;
}

static void sfbuf_InitUoSj(SFUO_CH *uoch) {
    Sint32 i;

    for (i = 0; i < 3; i++) {
        uoch[i].sj = NULL;
        uoch[i].usrfn = NULL;
        uoch[i].sysfn = NULL;
        uoch[i].sysobj = NULL;
    }
}

/* Installs the user's supply on the input ring of the first driver that is set up (system, video,
 * audio). */
Sint32 SFBUF_SetSupplySj(SFD sfd, SFBUF_SUP *sup) {
    Sint32 n;

    if (sfbuf_ChkSupSj(sup) != 0) {
        return SFLIB_SetErr(sfd, 0xFF000408);
    }
    if (SFTRN_IsSetup(sfd, SFMPS_TR)) {
        n = SFBUF_SYSTEM;
    } else if (SFTRN_IsSetup(sfd, SFMPV_TR)) {
        n = SFBUF_VIDEO;
    } else if (SFTRN_IsSetup(sfd, SFADXT_TR)) {
        n = SFBUF_AUDIO;
    } else {
        n = SFBUF_SYSTEM;
    }
    return sfbuf_SetSupplySjSub(sfd, sup, n);
}

/* Validates a supply: a joint is required; a memory-range supply (kind 0) needs a base, a positive
 * size and no extra field. */
static Sint32 sfbuf_ChkSupSj(SFBUF_SUP *sup) {
    if (sup->sj == NULL) {
        return -1;
    }
    if (sup->kind == 0) {
        if (sup->ofst == 0) {
            return -1;
        }
        if (sup->size <= 0) {
            return -1;
        }
        if (sup->x14 > 0) {
            return -1;
        }
    }
    return 0;
}

static Sint32 sfbuf_SetSupplySjSub(SFD sfd, SFBUF_SUP *sup, Sint32 n) {
    SFBUF_WORK *bufs = sfd->buf;
    SFBUF_WORK *buf = &bufs[n];
    SFBUF_RING *ring = &buf->u.ring;
    Sint32 used;

    if (buf->mode != SFBUF_MODE_NONE) {
        return SFLIB_SetErr(sfd, 0xFF000409);
    }
    used = (sup->sj != NULL);
    sfbuf_SetSupSj(ring, sup, buf, used);
    return 0;
}

/* Installs a supply on a ring: copies it, clears the delimiter, totals and PTS queue. */
static void sfbuf_SetSupSj(SFBUF_RING *ring, SFBUF_SUP *sup, SFBUF_WORK *buf, Sint32 used) {
    Sint32 cs;

    SFLIB_LockCs(&cs);
    buf->used = used;
    ring->sup = *sup;
    sfbuf_InitConti(&ring->conti);
    ring->wtot = 0;
    ring->rtot = 0;
    SFPTS_InitPtsQue(&ring->ptsque);
    SFLIB_UnlockCs(&cs);
}

static void sfbuf_InitConti(SFBUF_CONTI *conti) {
    conti->dlm_pos = NULL;
    conti->dlm_end = NULL;
}

/* Stores user-output channel `chno` (stream joint + parameter) into buffer n. */
void SFBUF_SetUoch(SFD sfd, Sint32 n, Sint32 chno, SFUO_CH *ch) {
    sfd->buf[n].u.uoch[chno] = *ch;
}

/* Copies user-output channel `chno` of buffer n. */
void SFBUF_GetUoch(SFD sfd, Sint32 n, Sint32 chno, SFUO_CH *ch) {
    *ch = sfd->buf[n].u.uoch[chno];
}

/* Writable region of ring n as two chunks (before / after the wrap) in `inf`. */
Sint32 SFBUF_RingGetWrite(SFD sfd, Sint32 n, SFBUF_RINF *inf) {
    return sfbuf_RingGetSub(sfd, n, inf, SJ_LIN_FREE);
}

/* Readable region of ring n as two chunks (before / after the wrap) in `inf`. */
Sint32 SFBUF_RingGetRead(SFD sfd, Sint32 n, SFBUF_RINF *inf) {
    return sfbuf_RingGetSub(sfd, n, inf, SJ_LIN_DATA);
}

static Sint32 sfbuf_RingGetSub(SFD sfd, Sint32 n, SFBUF_RINF *inf, Sint32 id) {
    SFBUF_WORK *bufs = sfd->buf;
    SFBUF_WORK *buf;
    SJ sj;
    SJCK ck1;
    SJCK ck2;

    inf->ck1.data = NULL;
    inf->ck1.len = 0;
    inf->ck2.data = NULL;
    inf->ck2.len = 0;
    inf->rsv[0] = 0;
    inf->rsv[1] = 0;
    inf->rsv[2] = 0;
    buf = &bufs[n];
    sj = buf->u.ring.sup.sj;
    if (buf->used == 0 || sj == NULL) {
        return 0;
    }
    sfbuf_PeekChunk(sj, id, &ck1, &ck2);
    inf->ck1.data = ck1.data;
    inf->ck1.len = ck1.len;
    inf->ck2.data = ck2.data;
    inf->ck2.len = ck2.len;
    return 0;
}

/* Commits `nbyte` bytes written into ring n. */
Sint32 SFBUF_RingAddWrite(SFD sfd, Sint32 n, Sint32 nbyte, Sint32 rsv) {
    return sfbuf_RingAddSub(sfd, n, nbyte, SJ_LIN_FREE);
}

/* Consumes `nbyte` bytes of ring n. */
Sint32 SFBUF_RingAddRead(SFD sfd, Sint32 n, Sint32 nbyte) {
    return sfbuf_RingAddSub(sfd, n, nbyte, SJ_LIN_DATA);
}

/* Moves `nbyte` bytes of ring n from the side `id` to the other one, in up to two chunks around the
 * wrap, adds them to the ring's total and flags a change. Reading from the video ring (1) forgets
 * the delimiter if it was consumed. Error 0xFF00040B when the ring has fewer bytes. */
static Sint32 sfbuf_RingAddSub(SFD sfd, Sint32 n, Sint32 nbyte, Sint32 id) {
    SFBUF_WORK *bufs = sfd->buf;
    SFBUF_WORK *buf = &bufs[n];
    Sint32 ret = 0;
    SFBUF_RING *ring = &buf->u.ring;
    SJ sj = ring->sup.sj;
    Sint32 len;

    if (nbyte == 0) {
        return 0;
    }
    if (buf->used == 0 || sj == NULL) {
        return 0;
    }
    len = sfbuf_MoveChunk(sj, id, nbyte);
    if (len < nbyte) {
        if (sfbuf_MoveChunk(sj, id, nbyte - len) < nbyte - len) {
            ret = SFLIB_SetErr(sfd, 0xFF00040B);
        }
    }
    if (id == SJ_LIN_DATA) {
        if (n == 1) {
            sfbuf_ResetConti(ring);
        }
        if (ring->rtot >= 0) {
            ring->rtot += nbyte;
        }
    } else {
        if (ring->wtot >= 0) {
            ring->wtot += nbyte;
        }
    }
    sfd->chg_flg = 1;
    return ret;
}

/* Forgets the delimiter when the ring's data no longer holds it. */
static void sfbuf_ResetConti(SFBUF_RING *ring) {
    SFBUF_CONTI *conti = &ring->conti;
    SJCK ck1;
    SJCK ck2;

    sfbuf_PeekChunk(ring->sup.sj, SJ_LIN_DATA, &ck1, &ck2);
    if ((conti->dlm_pos < ck1.data || conti->dlm_pos >= ck1.data + ck1.len) &&
        (conti->dlm_pos < ck2.data || conti->dlm_pos >= ck2.data + ck2.len)) {
        conti->dlm_pos = NULL;
        conti->dlm_end = NULL;
    }
}

/* The two chunks (before / after the wrap) that make up the side `id` of a joint; returns their
 * total length. */
static Sint32 sfbuf_PeekChunk(SJ sj, Sint32 id, SJCK *ck1, SJCK *ck2) {
    Sint32 num;

    num = SJ_GetNumData(sj, id);
    SJ_GetChunk(sj, id, SJCK_LEN_MAX, ck1);
    if (ck1->len < num) {
        SJ_GetChunk(sj, id, SJCK_LEN_MAX, ck2);
        SJ_UngetChunk(sj, id, ck2);
    } else {
        ck2->data = NULL;
        ck2->len = 0;
    }
    SJ_UngetChunk(sj, id, ck1);
    return num;
}

/* Moves up to `nbyte` bytes from the side `id` of a joint to the other one; returns how many. */
static Sint32 sfbuf_MoveChunk(SJ sj, Sint32 id, Sint32 nbyte) {
    Sint32 dst = (id == SJ_LIN_FREE) ? SJ_LIN_DATA : SJ_LIN_FREE;
    SJCK ck;

    SJ_GetChunk(sj, id, nbyte, &ck);
    SJ_PutChunk(sj, dst, &ck);
    return ck.len;
}

/* Reads the recorded delimiter of ring n. */
void SFBUF_RingGetDlm(SFD sfd, Sint32 n, Sint8 **pos, Sint8 **end) {
    SFBUF_WORK *bufs = sfd->buf;
    SFBUF_CONTI *conti = &bufs[n].u.ring.conti;
    Sint32 cs;

    SFLIB_LockCs(&cs);
    *pos = conti->dlm_pos;
    *end = conti->dlm_end;
    SFLIB_UnlockCs(&cs);
}

/* Records a start-code delimiter found in ring n and the end of the data searched for it, so the
 * video driver need not search that data again. */
void SFBUF_RingSetDlm(SFD sfd, Sint32 n, Sint8 *pos, Sint8 *end) {
    SFBUF_WORK *bufs = sfd->buf;
    SFBUF_CONTI *conti = &bufs[n].u.ring.conti;
    Sint32 cs;

    SFLIB_LockCs(&cs);
    conti->dlm_pos = pos;
    conti->dlm_end = end;
    SFLIB_UnlockCs(&cs);
}

/* Size of ring buffer n in bytes. */
Sint32 SFBUF_GetRingBufSiz(SFD sfd, Sint32 n) {
    return sfd->buf[n].u.ring.sup.size;
}

/* Total bytes read from ring n. */
Sint32 SFBUF_GetRTot(SFD sfd, Sint32 n) {
    return sfd->buf[n].u.ring.rtot;
}

/* Total bytes written into ring n; derived from rtot + pending data when the writer does not count,
 * INT_MAX when unknown (-1). sfply_StatPrep drops a stream whose buffer never got data. */
Sint32 SFBUF_GetWTot(SFD sfd, Sint32 n) {
    SFBUF_WORK *bufs = sfd->buf;
    SFBUF_RING *ring = &bufs[n].u.ring;
    Sint32 cs;
    Sint32 wtot;
    Sint32 rtot;

    SFLIB_LockCs(&cs);
    wtot = ring->wtot;
    rtot = ring->rtot;
    if (wtot == 0 && rtot != 0) {
        wtot = rtot + SJ_GetNumData(ring->sup.sj, SJ_LIN_DATA);
    }
    if (wtot < 0) {
        wtot = 0x7FFFFFFF;
    }
    SFLIB_UnlockCs(&cs);
    return wtot;
}

/* The supply stream joint of ring buffer n (error 0xFF000401 when unsupplied). */
Sint32 SFBUF_RingGetSj(SFD sfd, Sint32 n, SJ *sj) {
    SFBUF_WORK *bufs = sfd->buf;
    SFBUF_WORK *buf = &bufs[n];

    *sj = NULL;
    if (buf->used == 0) {
        return SFLIB_SetErr(sfd, 0xFF000401);
    }
    *sj = buf->u.ring.sup.sj;
    return 0;
}

/* Advances the ring's total-read counter (when known). */
void SFBUF_AddRtotSj(SFD sfd, Sint32 n, Sint32 nbyte) {
    SFBUF_WORK *bufs = sfd->buf;
    SFBUF_RING *ring = &bufs[n].u.ring;

    if (ring->rtot >= 0) {
        ring->rtot += nbyte;
    }
}

/* Frame table buffer: asks the writer driver (the MPV video driver) for the next displayable
 * frame. */
Sint32 SFBUF_VfrmGetRead(SFD sfd, Sint32 n, void **frm, Sint32 arg) {
    SFBUF_WORK *bufs = sfd->buf;
    SFBUF_WORK *buf = &bufs[n];

    if (buf->used == 0) {
        return SFTRN_CallTrtTrif(sfd, buf->in_tr, SFD_TR_GET_READ, (Sint32)frm, arg);
    }
    return 0;
}

/* Frame table buffer (3/5): returns a frame to the driver that wrote it (its AddRead, fn 12) and
 * flags a change; used by the manual video output when the user releases a frame. */
Sint32 SFBUF_VfrmAddRead(SFD sfd, Sint32 n, void *frm, Sint32 arg) {
    Sint32 ret = 0;
    SFBUF_WORK *bufs = sfd->buf;
    SFBUF_WORK *buf = &bufs[n];

    if (buf->used == 0) {
        ret = SFTRN_CallTrtTrif(sfd, buf->in_tr, SFD_TR_ADD_READ, (Sint32)frm, arg);
    }
    sfd->chg_flg = 1;
    return ret;
}

/* Sets the prepared flag (the reader driver may start). */
void SFBUF_SetPrepFlg(SFD sfd, Sint32 n, Sint32 flg) {
    sfd->buf[n].prepflg = flg;
}

/* "buffer is prepared/primed" flag of buffer n. */
Sint32 SFBUF_GetPrepFlg(SFD sfd, Sint32 n) {
    return sfd->buf[n].prepflg;
}

/* Sets the terminate flag (the writer driver ended; the reader drains and terminates too). */
void SFBUF_SetTermFlg(SFD sfd, Sint32 n, Sint32 flg) {
    sfd->buf[n].termflg = flg;
}

/* "no more data will arrive" flag of buffer n. */
Sint32 SFBUF_GetTermFlg(SFD sfd, Sint32 n) {
    return sfd->buf[n].termflg;
}

/* Readable bytes of ring buffer `n` (both halves around the wrap). */
Sint32 SFBUF_RingGetDataSiz(SFD sfd, Sint32 n) {
    SFBUF_RINF inf;

    SFBUF_RingGetRead(sfd, n, &inf);
    return inf.ck1.len + inf.ck2.len;
}

/* Bytes ever written / read through a supply joint (ring: SJRBF put counters; memory joint: size
 * and size minus what is left). */
void SFBUF_GetFlowCnt(SJ sj, Sint32 *wcnt, Sint32 *rcnt) {
    if (sfbuf_IsSjRbf(sj)) {
        *wcnt = SJRBF_GetFlowCnt(sj, 1, 1);
        *rcnt = SJRBF_GetFlowCnt(sj, 0, 1);
    } else if (sfbuf_IsSjMem(sj)) {
        *wcnt = SJMEM_GetBufSize(sj);
        *rcnt = *wcnt - SJ_GetNumData(sj, SJ_LIN_DATA);
    } else {
        *wcnt = 0;
        *rcnt = 0;
    }
}

/* Learns the UUIDs of the ring-buffer and memory joint classes from throwaway objects, so that
 * sfbuf_IsSjRbf and sfbuf_IsSjMem can classify supplies. The name is inferred. (PS2 0x1A7C60) */
static void sfbuf_InitUuid(void) {
    Sint8 dmy[8];
    SJ sj;

    sj = SJRBF_Create(dmy, 8, 0);
    sfbuf_sjrbf_uuid = SJ_GetUuid(sj);
    SJ_Destroy(sj);
    sj = SJMEM_Create(dmy, 8);
    sfbuf_sjmem_uuid = SJ_GetUuid(sj);
    SJ_Destroy(sj);
}

/* The stream joint is a ring-buffer joint. (PS2 0x1A7CF0) */
static Bool sfbuf_IsSjRbf(SJ sj) {
    if (SJ_GetUuid(sj) == sfbuf_sjrbf_uuid) {
        return TRUE;
    }
    return FALSE;
}

/* The stream joint is a memory joint (UUID compare). (PS2 0x1A7D28) */
static Bool sfbuf_IsSjMem(SJ sj) {
    if (SJ_GetUuid(sj) == sfbuf_sjmem_uuid) {
        return TRUE;
    }
    return FALSE;
}

/* Extends a 32-bit ring position into the 64-bit flow counter `cnt`: bumps the high word when the
 * position wrapped below the previous low word (stream counters in the player information). */
Sint64 SFBUF_UpdateFlowCnt(Sint64 cnt, Uint32 pos) {
    Sint64 up;
    Sint64 hi;

    if (pos < (Uint32)cnt) {
        up = 1;
    } else {
        up = 0;
    }
    hi = cnt >> 32;
    hi += up;
    hi <<= 32;
    hi |= pos;
    return hi;
}
