/* CRI Sofdec: stream buffers between the transfer drivers (sfd_buf.c). Buffers 0..2 are ring
 * buffers (stream joints), 3/5 video frame tables, 4/6 audio output, 7 the user output channels.
 *
 * The static functions exist only as inline expansions here. The PlayStation 2 release (SLUS-21261)
 * has the same Sofdec version compiled without automatic inlining and keeps them as functions of
 * their own; "PS2" at the end of a comment gives the address there. Their names and that of
 * SFBUF_Finish are from an unstripped PS2 binary of Sonic Heroes. That game has an older version of
 * this file with these functions in the same order.
 *
 * Six have no such counterpart; their names are inferred: sfbuf_IsSjmem, sfbuf_IsSjrbf,
 * sfbuf_AddTot, sfbuf_RingGetDataSizHn, sfbuf_RingAddReadSub and sfbuf_RingAddWriteSub. */
#include "CRI/sj.h"
#include "CRI/sfd.h"

#define SFBUF_TR_NONE 9
#define SFBUF_PRV_XSIZE 0x800

static const UUID *sfbuf_sjmem_uuid;
static const UUID *sfbuf_sjrbf_uuid;

/* The stream joint is a memory joint (UUID compare). (PS2 0x1A7D28) */
static Bool sfbuf_IsSjmem(SJ sj) {
    if (SJ_GetUuid(sj) == sfbuf_sjmem_uuid) {
        return 1;
    }
    return 0;
}

/* The stream joint is a ring-buffer joint. (PS2 0x1A7CF0) */
static Bool sfbuf_IsSjrbf(SJ sj) {
    if (SJ_GetUuid(sj) == sfbuf_sjrbf_uuid) {
        return 1;
    }
    return 0;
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

/* Bytes ever written / read through a supply joint (ring: SJRBF put counters; memory joint: size
 * and size minus what is left). */
void SFBUF_GetFlowCnt(SJ sj, Sint32 *wcnt, Sint32 *rcnt) {
    if (sfbuf_IsSjrbf(sj)) {
        *wcnt = SJRBF_GetFlowCnt(sj, 1, 1);
        *rcnt = SJRBF_GetFlowCnt(sj, 0, 1);
    } else if (sfbuf_IsSjmem(sj)) {
        *wcnt = SJMEM_GetBufSize(sj);
        *rcnt = *wcnt - SJ_GetNumData(sj, SJ_LIN_DATA);
    } else {
        *wcnt = 0;
        *rcnt = 0;
    }
}

/* a flow total counts only while it is not unknown (-1) */
static void sfbuf_AddTot(Sint32 *tot, Sint32 nbyte) {
    if (*tot >= 0) {
        *tot += nbyte;
    }
}

/* the two chunks (before / after the wrap) that make up the data of `id` (PS2 0x1A7110) */
static void sfbuf_PeekChunk(SJ sj, Sint32 id, SJCK *ck1, SJCK *ck2) {
    Sint32 num;

    num = SJ_GetNumData(sj, id);
    SJ_GetChunk(sj, id, 0x7FFFFFFF, ck1);
    if (ck1->len < num) {
        SJ_GetChunk(sj, id, 0x7FFFFFFF, ck2);
        SJ_UngetChunk(sj, id, ck2);
    } else {
        ck2->data = 0;
        ck2->len = 0;
    }
    SJ_UngetChunk(sj, id, ck1);
}

static Sint32 sfbuf_RingGetDataSizHn(SFBUF_HN *hn) {
    SJ sj;
    SJCK ck1;
    SJCK ck2;
    Sint32 len2;
    Sint32 len1;

    len1 = 0;
    len2 = 0;
    sj = hn->w.u.ring.sup.sj;
    if (hn->w.used != 0 && sj != 0) {
        sfbuf_PeekChunk(sj, SJ_LIN_DATA, &ck1, &ck2);
        len1 = ck1.len;
        len2 = ck2.len;
    }
    return len1 + len2;
}

/* Readable bytes of ring buffer `n` (both halves around the wrap). */
Sint32 SFBUF_RingGetDataSiz(SFD sfd, Sint32 n) {
    return sfbuf_RingGetDataSizHn(SFBUF_GET_HN(sfd, n));
}

/* "no more data will arrive" flag of buffer n. */
Sint32 SFBUF_GetTermFlg(SFD sfd, Sint32 n) {
    return sfd->buf[n].termflg;
}

/* Sets the terminate flag (the writer driver ended; the reader drains and terminates too). */
void SFBUF_SetTermFlg(SFD sfd, Sint32 n, Sint32 flg) {
    sfd->buf[n].termflg = flg;
}

/* "buffer is prepared/primed" flag of buffer n. */
Sint32 SFBUF_GetPrepFlg(SFD sfd, Sint32 n) {
    return sfd->buf[n].prepflg;
}

/* Sets the prepared flag (the reader driver may start). */
void SFBUF_SetPrepFlg(SFD sfd, Sint32 n, Sint32 flg) {
    sfd->buf[n].prepflg = flg;
}

/* Frame table buffer (3/5): returns a frame to the driver that wrote it (its AddRead, fn 12) and
 * flags a change; used by the manual video output when the user releases a frame. */
Sint32 SFBUF_VfrmAddRead(SFD sfd, Sint32 n, void *frm, Sint32 arg) {
    Sint32 ret = 0;
    SFBUF_HN *hn = SFBUF_GET_HN(sfd, n);

    if (hn->w.used == 0) {
        ret = SFTRN_CallTrtTrif(sfd, hn->w.in_tr, SFD_TR_ADD_READ, (Sint32)frm, arg);
    }
    sfd->chg_flg = 1;
    return ret;
}

/* Frame table buffer: asks the writer driver (the MPV video driver) for the next displayable
 * frame. */
Sint32 SFBUF_VfrmGetRead(SFD sfd, Sint32 n, void **frm, Sint32 arg) {
    SFBUF_HN *hn = SFBUF_GET_HN(sfd, n);

    if (hn->w.used == 0) {
        return SFTRN_CallTrtTrif(sfd, hn->w.in_tr, SFD_TR_GET_READ, (Sint32)frm, arg);
    }
    return 0;
}

/* Advances the ring's total-read counter (when known). */
void SFBUF_AddRtotSj(SFD sfd, Sint32 n, Sint32 nbyte) {
    SFBUF_HN *hn = SFBUF_GET_HN(sfd, n);

    if (hn->w.u.ring.rtot >= 0) {
        hn->w.u.ring.rtot += nbyte;
    }
}

/* The supply stream joint of ring buffer n (error 0xFF000401 when unsupplied). */
Sint32 SFBUF_RingGetSj(SFD sfd, Sint32 n, SJ *sj) {
    SFBUF_HN *hn = SFBUF_GET_HN(sfd, n);

    *sj = 0;
    if (hn->w.used == 0) {
        return SFLIB_SetErr(sfd, 0xFF000401);
    }
    *sj = hn->w.u.ring.sup.sj;
    return 0;
}

/* Total bytes written into ring n; derived from rtot + pending data when the writer does not count,
 * INT_MAX when unknown (-1). sfply_StatPrep drops a stream whose buffer never got data. */
Sint32 SFBUF_GetWTot(SFD sfd, Sint32 n) {
    SFBUF_HN *hn = SFBUF_GET_HN(sfd, n);
    Sint32 cs;
    Sint32 wtot;
    Sint32 rtot;

    SFLIB_LockCs(&cs);
    wtot = hn->w.u.ring.wtot;
    rtot = hn->w.u.ring.rtot;
    if (wtot == 0 && rtot != 0) {
        wtot = rtot + SJ_GetNumData(hn->w.u.ring.sup.sj, SJ_LIN_DATA);
    }
    if (wtot < 0) {
        wtot = 0x7FFFFFFF;
    }
    SFLIB_UnlockCs(&cs);
    return wtot;
}

/* Total bytes read from ring n. */
Sint32 SFBUF_GetRTot(SFD sfd, Sint32 n) {
    return sfd->buf[n].u.ring.rtot;
}

/* Size of ring buffer n in bytes. */
Sint32 SFBUF_GetRingBufSiz(SFD sfd, Sint32 n) {
    return sfd->buf[n].u.ring.sup.size;
}

/* Records a start-code delimiter found in ring n and the end of the data searched for it, so the
 * video driver need not search that data again. */
void SFBUF_RingSetDlm(SFD sfd, Sint32 n, Uint8 *pos, Uint8 *end) {
    SFBUF_HN *hn = SFBUF_GET_HN(sfd, n);
    Sint32 cs;

    SFLIB_LockCs(&cs);
    hn->w.u.ring.dlm_pos = pos;
    hn->w.u.ring.dlm_end = end;
    SFLIB_UnlockCs(&cs);
}

/* Reads the recorded delimiter of ring n. */
void SFBUF_RingGetDlm(SFD sfd, Sint32 n, Uint8 **pos, Uint8 **end) {
    SFBUF_HN *hn = SFBUF_GET_HN(sfd, n);
    Sint32 cs;

    SFLIB_LockCs(&cs);
    *pos = hn->w.u.ring.dlm_pos;
    *end = hn->w.u.ring.dlm_end;
    SFLIB_UnlockCs(&cs);
}

/* Matching workaround (AddRead/AddWrite): the bodies are inline helpers whose locals are declared
 * in this order, `ring` is reached through `wk`, and the delimiter check reads `ring->dlm_pos`
 * inline. With the bodies written in the public functions, SFBUF_RingAddRead differs by 134 words
 * (572 bytes instead of 568) and SFBUF_RingAddWrite by 67 (300 instead of 296); with `ring` taken
 * as `&hn->w.u.ring` they differ by 126 and 55 words. The PlayStation 2 release has one function
 * for both, sfbuf_RingAddSub (0x1A6F30), over sfbuf_MoveChunk (0x1A7208) and sfbuf_ResetConti
 * (0x1A7080, the delimiter check). Revisit with these. */
static inline Sint32 sfbuf_RingAddReadSub(SFD sfd, Sint32 n, Sint32 nbyte) {
    SJCK ck1;
    SJCK ckw;
    Sint32 ret = 0;
    Sint32 rest;
    SJCK ck2;
    SJCK ck;
    SJ sj2;
    SJ sj;
    SFBUF_RING *ring;
    SFBUF_WORK *wk;
    SFBUF_HN *hn;

    hn = SFBUF_GET_HN(sfd, n);
    wk = &hn->w;
    ring = &wk->u.ring;
    sj = hn->w.u.ring.sup.sj;
    if (nbyte == 0) {
        ret = 0;
    } else if (wk->used == 0 || sj == 0) {
        ret = 0;
    } else {
        SJ_GetChunk(sj, SJ_LIN_DATA, nbyte, &ck);
        SJ_PutChunk(sj, SJ_LIN_FREE, &ck);
        if (ck.len < nbyte) {
            rest = nbyte - ck.len;
            SJ_GetChunk(sj, SJ_LIN_DATA, rest, &ck2);
            SJ_PutChunk(sj, SJ_LIN_FREE, &ck2);
            if (ck2.len < rest) {
                ret = SFLIB_SetErr(sfd, 0xFF00040B);
            }
        }
        if (n == 1) {
            sj2 = ring->sup.sj;
            sfbuf_PeekChunk(sj2, SJ_LIN_DATA, &ck1, &ckw);
            if ((ring->dlm_pos < ck1.data || ring->dlm_pos >= ck1.data + ck1.len) &&
                (ring->dlm_pos < ckw.data || ring->dlm_pos >= ckw.data + ckw.len)) {
                ring->dlm_pos = 0;
                ring->dlm_end = 0;
            }
        }
        sfbuf_AddTot(&ring->rtot, nbyte);
        sfd->chg_flg = 1;
    }
    return ret;
}

/* Consumes `nbyte` bytes of ring n (DATA -> FREE, in up to two chunks around the wrap); on the
 * video ring (1) forgets the delimiter if it was consumed; adds to rtot and flags a change. Error
 * 0xFF00040B on underflow. */
Sint32 SFBUF_RingAddRead(SFD sfd, Sint32 n, Sint32 nbyte) {
    return sfbuf_RingAddReadSub(sfd, n, nbyte);
}

/* Commits `nbyte` bytes written into ring n (FREE -> DATA, two chunks around the wrap), adds to
 * wtot and flags a change; error 0xFF00040B on overflow. */
static inline Sint32 sfbuf_RingAddWriteSub(SFD sfd, Sint32 n, Sint32 nbyte) {
    Sint32 rest;
    Sint32 ret = 0;
    SJCK ck2;
    SJCK ck;
    SFBUF_RING *ring;
    SJ sj;
    SFBUF_WORK *wk;
    SFBUF_HN *hn;

    hn = SFBUF_GET_HN(sfd, n);
    wk = &hn->w;
    ring = &wk->u.ring;
    sj = hn->w.u.ring.sup.sj;
    if (nbyte == 0) {
        ret = 0;
    } else if (wk->used == 0 || sj == 0) {
        ret = 0;
    } else {
        SJ_GetChunk(sj, SJ_LIN_FREE, nbyte, &ck);
        SJ_PutChunk(sj, SJ_LIN_DATA, &ck);
        if (ck.len < nbyte) {
            rest = nbyte - ck.len;
            SJ_GetChunk(sj, SJ_LIN_FREE, rest, &ck2);
            SJ_PutChunk(sj, SJ_LIN_DATA, &ck2);
            if (ck2.len < rest) {
                ret = SFLIB_SetErr(sfd, 0xFF00040B);
            }
        }
        sfbuf_AddTot(&ring->wtot, nbyte);
        sfd->chg_flg = 1;
    }
    return ret;
}

/* Public wrapper of sfbuf_RingAddWriteSub (the memory input driver's AddWrite). */
Sint32 SFBUF_RingAddWrite(SFD sfd, Sint32 n, Sint32 nbyte, Sint32 rsv) {
    return sfbuf_RingAddWriteSub(sfd, n, nbyte);
}

Sint32 SFBUF_RingGetRead(SFD sfd, Sint32 n, SFBUF_RINF *inf) {
    SFBUF_HN *hn;
    SJ sj;
    SJCK ck2;
    SJCK ck1;

    inf->ck1.data = 0;
    inf->ck1.len = 0;
    inf->ck2.data = 0;
    inf->ck2.len = 0;
    inf->rsv[0] = 0;
    inf->rsv[1] = 0;
    inf->rsv[2] = 0;
    hn = SFBUF_GET_HN(sfd, n);
    sj = hn->w.u.ring.sup.sj;
    if (hn->w.used == 0 || sj == 0) {
        return 0;
    }
    sfbuf_PeekChunk(sj, SJ_LIN_DATA, &ck1, &ck2);
    inf->ck1.data = ck1.data;
    inf->ck1.len = ck1.len;
    inf->ck2.data = ck2.data;
    inf->ck2.len = ck2.len;
    return 0;
}

/* Writable region of ring n as two chunks (before / after the wrap) in `inf`. */
Sint32 SFBUF_RingGetWrite(SFD sfd, Sint32 n, SFBUF_RINF *inf) {
    SFBUF_HN *hn;
    SJ sj;
    SJCK ck2;
    SJCK ck1;

    inf->ck1.data = 0;
    inf->ck1.len = 0;
    inf->ck2.data = 0;
    inf->ck2.len = 0;
    inf->rsv[0] = 0;
    inf->rsv[1] = 0;
    inf->rsv[2] = 0;
    hn = SFBUF_GET_HN(sfd, n);
    sj = hn->w.u.ring.sup.sj;
    if (hn->w.used == 0 || sj == 0) {
        return 0;
    }
    sfbuf_PeekChunk(sj, SJ_LIN_FREE, &ck1, &ck2);
    inf->ck1.data = ck1.data;
    inf->ck1.len = ck1.len;
    inf->ck2.data = ck2.data;
    inf->ck2.len = ck2.len;
    return 0;
}

/* Copies user-output channel `chno` of buffer n. */
void SFBUF_GetUoch(SFD sfd, Sint32 n, Sint32 chno, SFUO_CH *ch) {
    *ch = sfd->buf[n].u.uoch[chno];
}

/* Stores user-output channel `chno` (stream joint + parameter) into buffer n. */
void SFBUF_SetUoch(SFD sfd, Sint32 n, Sint32 chno, SFUO_CH *ch) {
    sfd->buf[n].u.uoch[chno] = *ch;
}

/* Validates a supply: a joint is required; a memory-range supply (kind 0) needs a base, a positive
 * size and no extra field. (PS2 0x1A6C08) */
static Sint32 sfbuf_ChkSupSj(SFBUF_SUP *sup) {
    if (sup->sj == 0) {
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

/* Installs a supply on a ring: copies it, clears the delimiter, totals and PTS queue.
 * (PS2 0x1A6CC0) */
static void sfbuf_SetSupSj(SFBUF_WORK *wk, SFBUF_RING *ring, SFBUF_SUP *sup, Sint32 used) {
    Sint32 cs;

    SFLIB_LockCs(&cs);
    wk->used = used;
    ring->sup = *sup;
    ring->dlm_pos = 0;
    ring->dlm_end = 0;
    ring->wtot = 0;
    ring->rtot = 0;
    SFPTS_InitPtsQue(&ring->ptsque);
    SFLIB_UnlockCs(&cs);
}

Sint32 SFBUF_SetSupplySj(SFD sfd, SFBUF_SUP *sup) {
    Sint32 n;
    SFBUF_RING *ring;
    SFBUF_WORK *wk;
    SFBUF_HN *hn;

    if (sfbuf_ChkSupSj(sup) != 0) {
        return SFLIB_SetErr(sfd, 0xFF000408);
    }
    if (SFTRN_IsSetup(sfd, 1)) {
        n = 0;
    } else if (SFTRN_IsSetup(sfd, 2)) {
        n = 1;
    } else if (SFTRN_IsSetup(sfd, 3)) {
        n = 2;
    } else {
        n = 0;
    }
    hn = SFBUF_GET_HN(sfd, n);
    wk = &hn->w;
    ring = &wk->u.ring;
    if (hn->w.mode != SFBUF_MODE_NONE) {
        return SFLIB_SetErr(sfd, 0xFF000409);
    }
    sfbuf_SetSupSj(wk, ring, sup, sup->sj != 0);
    return 0;
}

/* Destroys the supply's stream joint (library-created rings only). In the PlayStation 2 release
 * this function gets the handle and the buffer's number and tests the buffer's mode itself.
 * (PS2 0x1A6878) */
static void sfbuf_DestroySjSub(SFBUF_SUP *sup) {
    if (sup->sj != 0) {
        SJ_Destroy(sup->sj);
        sup->sj = 0;
    }
}

void SFBUF_DestroySj(SFD sfd) {
    SFBUF_WORK *wk;
    SFBUF_SUP *sup;

    wk = &sfd->buf[0];
    sup = &wk->u.ring.sup;
    if (wk->mode == SFBUF_MODE_RING) {
        sfbuf_DestroySjSub(sup);
    }
    wk = &sfd->buf[1];
    sup = &wk->u.ring.sup;
    if (wk->mode == SFBUF_MODE_RING) {
        sfbuf_DestroySjSub(sup);
    }
    wk = &sfd->buf[2];
    sup = &wk->u.ring.sup;
    if (wk->mode == SFBUF_MODE_RING) {
        sfbuf_DestroySjSub(sup);
    }
}

/* the stream joint of a ring buffer of bsize bytes at adr (xsize of them the wrap area)
 * (PS2 0x1A67A0) */
static Sint32 sfbuf_CreateSj(SFBUF_SUP *sup, void *adr, Sint32 bsize, Sint32 xsize) {
    if (bsize <= 0) {
        return SFLIB_SetErr(0, 0xFF00040C);
    }
    sup->xsize = xsize;
    sup->x14 = 0;
    sup->sj = SJRBF_Create(adr, bsize, xsize);
    if (sup->sj == 0) {
        return SFLIB_SetErr(0, 0xFF00040A);
    }
    return 0;
}

/* ring buffer of `size` bytes at adr; size 0 leaves the buffer unsupplied (PS2 0x1A66E0) */
static Sint32 sfbuf_InitRingSj(SFBUF_WORK *wk, Uint8 **adr, Sint32 size, Sint32 xsize) {
    Sint32 used;
    Sint32 mode;
    SFBUF_SUP sup;
    Sint32 err;

    if (size == 0) {
        used = 0;
        mode = SFBUF_MODE_NONE;
    } else {
        used = 1;
        mode = SFBUF_MODE_RING;
        sup.kind = 0;
        sup.ofst = (Uint32)*adr;
        sup.size = size - xsize;
        err = sfbuf_CreateSj(&sup, *adr, sup.size, xsize);
        if (err != 0) {
            return err;
        }
        sfbuf_SetSupSj(wk, &wk->u.ring, &sup, 1);
    }
    wk->mode = mode;
    wk->used = used;
    wk->prepflg = 0;
    wk->termflg = 0;
    wk->in_tr = SFBUF_TR_NONE;
    wk->out_tr = SFBUF_TR_NONE;
    return 0;
}

/* Vfrm/Aout take the size by pointer and read it twice: `used` before the mode store, the size
 * field after the adr store (PS2 0x1A68E0) */
static void sfbuf_InitVfrmBuf(SFD sfd, SFBUF_WORK *wk, Uint8 **adr, Sint32 *size) {
    Sint32 i;
    Sint32 used;

    used = (*size != 0);
    wk->mode = SFBUF_MODE_VFRM;
    wk->used = used;
    wk->prepflg = 0;
    wk->termflg = 0;
    wk->in_tr = SFBUF_TR_NONE;
    wk->out_tr = SFBUF_TR_NONE;
    wk->u.vfrm.adr = (Uint32)*adr;
    wk->u.vfrm.size = *size;
    wk->u.vfrm.x18 = 0;
    wk->u.vfrm.x1c = 0;
    wk->u.vfrm.vfrm = sfd->vfrm;
    for (i = 0; i < SFD_VFRM_NUM; i++) {
        wk->u.vfrm.vfrm[i].used = 0;
    }
}

/* Audio output buffer (4/6): records the region and clears the reserve words; used only when a size
 * was given. (PS2 0x1A6998) */
static void sfbuf_InitAringBuf(SFBUF_WORK *wk, Uint8 **adr, Sint32 *size) {
    Sint32 i;
    Sint32 used;

    used = (*size != 0);
    wk->mode = SFBUF_MODE_AOUT;
    wk->used = used;
    wk->prepflg = 0;
    wk->termflg = 0;
    wk->in_tr = SFBUF_TR_NONE;
    wk->out_tr = SFBUF_TR_NONE;
    wk->u.aout.adr = (Uint32)*adr;
    wk->u.aout.size = *size;
    for (i = 0; i < 7; i++) {
        wk->u.aout.rsv[i] = 0;
    }
    wk->u.aout.rsv2[0] = 0;
    wk->u.aout.rsv2[1] = 0;
    wk->u.aout.rsv2[2] = 0;
}

/* Lays the eight buffers out back to back from prm->adr: adr[i] is the start of buffer i. */
Sint32 SFBUF_InitHn(SFD sfd, SFBUF_WORK *wk, SFD_CREPRM *prm) {
    Uint8 *adr[SFD_BUF_NUM];
    Sint32 xsize;
    Sint32 err;
    Sint32 i;
    Uint8 **p;
    Uint8 *a;

    a = (Uint8 *)prm->adr;
    p = adr;
    for (i = 0; i < 7; i++) {
        *p++ = a;
        a += prm->size[i];
    }
    *p = a;
    xsize = prm->size[0] % prm->unit;
    err = sfbuf_InitRingSj(&wk[0], &adr[0], prm->size[0], xsize);
    if (err != 0) {
        return err;
    }
    err = sfbuf_InitRingSj(&wk[1], &adr[1], prm->size[1], SFBUF_PRV_XSIZE);
    if (err != 0) {
        return err;
    }
    err = sfbuf_InitRingSj(&wk[2], &adr[2], prm->size[2], 0);
    if (err != 0) {
        return err;
    }
    sfbuf_InitVfrmBuf(sfd, &wk[3], &adr[3], &prm->size[3]);
    sfbuf_InitAringBuf(&wk[4], &adr[4], &prm->size[4]);
    sfbuf_InitVfrmBuf(sfd, &wk[5], &adr[5], &prm->size[5]);
    sfbuf_InitAringBuf(&wk[6], &adr[6], &prm->size[6]);
    wk[7].mode = SFBUF_MODE_UO;
    wk[7].used = 1;
    wk[7].prepflg = 0;
    wk[7].termflg = 0;
    wk[7].in_tr = SFBUF_TR_NONE;
    wk[7].out_tr = SFBUF_TR_NONE;
    for (i = 0; i < 3; i++) {
        wk[7].u.uoch[i].sj = 0;
        wk[7].u.uoch[i].prm = 0;
        wk[7].u.uoch[i].rsv1 = 0;
        wk[7].u.uoch[i].rsv2 = 0;
    }
    return 0;
}

/* Library finish: empty (its arguments, if any, are unused). */
void SFBUF_Finish(void *work) {}

/* Library init: learns the UUIDs of the ring-buffer and memory joint classes from throwaway objects
 * so sfbuf_IsSjrbf/IsSjmem can classify supplies. */
void SFBUF_Init(void *work) {
    Uint8 dmy[8];
    SJ sj;

    sj = SJRBF_Create(dmy, 8, 0);
    sfbuf_sjrbf_uuid = SJ_GetUuid(sj);
    SJ_Destroy(sj);
    sj = SJMEM_Create(dmy, 8);
    sfbuf_sjmem_uuid = SJ_GetUuid(sj);
    SJ_Destroy(sj);
}
