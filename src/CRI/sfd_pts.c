/* CRI Sofdec PTS queues (sfd_pts.c): the demuxer records the presentation time stamp of each video
 * packet together with its ring-buffer position; the video driver reads the entry whose position
 * matches the picture it decodes to timestamp the frame (SFPTS_ReadPtsQue). Storage comes from
 * SFD_SetVideoPts.
 *
 * The names of sfpts_SearchPtsQue and sfpts_ReadPtsQueSub are from an unstripped PS2 binary of
 * Sonic Heroes. The two functions exist only as inline expansions here; the PlayStation 2 release
 * of this game (SLUS-21261) has them out of line (0x1B6000 and 0x1B5F68). */
#include <string.h>

#include "CRI/cri_xpt.h"
#include "CRI/sfd.h"

#define PQ(sfd, strm) ((sfd)->buf[strm].u.ring.ptsque)

/* A queue step can wrap at most once. Both arguments must be free of side effects. */
#define SFPTS_WRAP(n, num) ((n) < (num) ? (n) : (n) - (num))

/* Whether the PTS queue of ring `strm` is full (0 without a queue). */
Sint32 SFPTS_IsPtsQueFull(SFD sfd, Sint32 strm) {
    if (PQ(sfd, strm).ent == 0) {
        return 0;
    }
    return PQ(sfd, strm).cnt >= PQ(sfd, strm).num;
}

/* Return the number of entries before the first one covering pos, or -1 on a miss.
 * Packet ranges exclude their end and can wrap once across the end of the byte ring.
 * The packet and ring end positions must fit in Uint32. */
static inline Sint32 sfpts_SearchPtsQue(SFPTS_QUE *que, Uint32 pos, Uint32 ofst, Uint32 size) {
    const SFPTS_ENT *entry;
    Sint32 idx;
    Sint32 i;
    Sint32 num;
    Uint32 end;
    Uint32 start;
    Uint32 stop;

    end = ofst + size;
    num = que->num;
    idx = que->rd;
    for (i = 0; i < que->cnt; i++) {
        entry = &que->ent[idx];
        start = entry->pos;
        stop = start + entry->len;
        if (stop <= end) {
            if (start <= pos && pos < stop) {
                return i;
            }
        } else if ((start <= pos && pos < end) || (ofst <= pos && pos < stop - size)) {
            return i;
        }
        idx = SFPTS_WRAP(idx + 1, num);
    }
    return -1;
}

/* Drop only entries before the match. Leave the matching entry available for another
 * picture in the same packet. */
static inline void sfpts_ReadPtsQueSub(SFPTS_QUE *que, Uint32 pos, SFPTS_ENT *out, Uint32 ofst,
                                       Uint32 size) {
    Sint32 offset;
    Sint32 idx;

    if (que->cnt == 0) {
        return;
    }
    offset = sfpts_SearchPtsQue(que, pos, ofst, size);
    if (offset != -1) {
        idx = SFPTS_WRAP(que->rd + offset, que->num);
        que->cnt -= offset;
        que->rd = idx;
        *out = que->ent[idx];
    }
}

/* The caller supplies a valid ring index and a writable output separate from the queue.
 * A miss leaves pts at -1 and the other output fields untouched. The position can be in
 * the ring or one lap beyond it. A nonempty queue needs a valid read index and at most
 * num entries. */
Sint32 SFPTS_ReadPtsQue(SFD sfd, Sint32 strm, Uint32 pos, SFPTS_ENT *out) {
    SFBUF_HN *hn;
    SFPTS_ENT *ent;
    Uint32 ofst;
    Uint32 size;

    out->pts = -1;
    /* Matching workaround: use an unsigned subscript for the ring base. Valid stream
     * indices are nonnegative. With a signed subscript or with strm unsigned throughout,
     * MWCC shares the index product with SFBUF_GET_HN early and moves the buffer address
     * ahead of both timestamp stores. Seven words differ either way. Revisit if the
     * original buffer accessors are recovered. */
    ofst = sfd->buf[(Uint32)strm].u.ring.sup.ofst;
    hn = SFBUF_GET_HN(sfd, strm);
    ent = hn->w.u.ring.ptsque.ent;
    size = hn->w.u.ring.sup.size;
    if (ent == 0) {
        return 0;
    }
    if (pos >= ofst + size) {
        pos -= size;
    }
    sfpts_ReadPtsQueSub(&hn->w.u.ring.ptsque, pos, out, ofst, size);
    return 0;
}

/* Queues a (PTS, ring position, length) entry for ring `strm` (the demuxer records the PTS of each
 * video packet); *full set when the queue is full; error 0xFF000421 when it was already full. */
Sint32 SFPTS_WritePtsQue(SFD sfd, Sint32 strm, SFPTS_ENT *in, Sint32 *full) {
    Sint32 wr;
    SFPTS_ENT *ent;
    Sint32 ret;

    *full = 0;
    if (in->pts < 0) {
        return 0;
    }
    ent = PQ(sfd, strm).ent;
    if (ent == 0) {
        return 0;
    }
    if (PQ(sfd, strm).cnt == PQ(sfd, strm).num) {
        *full = 1;
        ret = -1;
    } else {
        wr = PQ(sfd, strm).wr;
        ent[wr] = *in;
        wr = SFPTS_WRAP(wr + 1, PQ(sfd, strm).num);
        PQ(sfd, strm).cnt++;
        PQ(sfd, strm).wr = wr;
        if (PQ(sfd, strm).cnt >= PQ(sfd, strm).num) {
            *full = 1;
        } else {
            *full = 0;
        }
        ret = 0;
    }
    if (ret == -1) {
        return SFLIB_SetErr(sfd, 0xFF000421);
    }
    return 0;
}

/* Gives the video ring (1) a PTS queue in the caller's buffer (8-byte aligned, 16 bytes per
 * entry). */
Sint32 SFD_SetVideoPts(SFD sfd, void *buf, Sint32 size) {
    Uint8 *p;

    if (buf == 0 || size <= 0) {
        return 0;
    }
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(0, 0xFF000165);
    }
    p = (Uint8 *)(((Uint32)buf + 7) & ~7);
    size -= p - (Uint8 *)buf;
    memset(p, 0, size);
    sfd->buf[1].u.ring.ptsque.ent = (SFPTS_ENT *)p;
    sfd->buf[1].u.ring.ptsque.num = size / 16;
    sfd->buf[1].u.ring.ptsque.cnt = 0;
    sfd->buf[1].u.ring.ptsque.wr = 0;
    sfd->buf[1].u.ring.ptsque.rd = 0;
    return 0;
}

/* Empty queue, no storage. */
void SFPTS_InitPtsQue(SFPTS_QUE *que) {
    que->ent = 0;
    que->num = 0;
    que->cnt = 0;
    que->wr = 0;
    que->rd = 0;
}
