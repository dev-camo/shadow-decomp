/* CRI Sofdec (sfd_pts.c): the queue of time stamps. The driver for the system stream enters the
 * time stamp of a video packet with the packet's place in the ring buffer. The driver for the video
 * looks up the one that belongs to a picture. SFD_SetVideoPts gives the memory. */
#include <string.h>

#include "CRI/cri_xpt.h"
#include "CRI/sfd.h"

/* A queue step can wrap at most once. Both arguments must be free of side effects. */
#define SFPTS_WRAP(n, num) ((n) < (num) ? (n) : (n) - (num))

static void sfpts_SetupPtsQue(SFPTS_QUE *que, void *buf, Sint32 size);
static Sint32 sfpts_WritePtsQueSub(SFPTS_QUE *que, SFPTS_ENT *in, Sint32 *full);
static void sfpts_ReadPtsQueSub(SFPTS_QUE *que, Uint32 pos, SFPTS_ENT *out, Uint32 ofst,
                                Uint32 size);
static Sint32 sfpts_SearchPtsQue(SFPTS_QUE *que, Uint32 pos, Uint32 ofst, Uint32 size);

/* Empty queue, no storage. */
void SFPTS_InitPtsQue(SFPTS_QUE *que) {
    que->ent = NULL;
    que->num = 0;
    que->cnt = 0;
    que->wr = 0;
    que->rd = 0;
}

/* Gives the video ring (1) a PTS queue in the caller's buffer. */
Sint32 SFD_SetVideoPts(SFD sfd, void *buf, Sint32 size) {
    if (buf == NULL || size <= 0) {
        return 0;
    }
    if (SFLIB_CheckHn(sfd) != 0) {
        return SFLIB_SetErr(NULL, 0xFF000165);
    }
    sfpts_SetupPtsQue(&sfd->buf[SFBUF_VIDEO].u.ring.ptsque, buf, size);
    return 0;
}

/* An empty queue in the caller's buffer, from its first 8-byte boundary on. */
static void sfpts_SetupPtsQue(SFPTS_QUE *que, void *buf, Sint32 size) {
    Uint8 *p = (Uint8 *)(((Uint32)buf + 7) & ~7);

    size -= p - (Uint8 *)buf;
    memset(p, 0, size);
    que->ent = (SFPTS_ENT *)p;
    que->num = size / (Sint32)sizeof(SFPTS_ENT);
    que->cnt = 0;
    que->wr = 0;
    que->rd = 0;
}

/* Queues a (PTS, ring position, length) entry for ring `strm` (the demuxer records the PTS of each
 * video packet); *full set when the queue is full; error 0xFF000421 when it was already full. */
Sint32 SFPTS_WritePtsQue(SFD sfd, Sint32 strm, SFPTS_ENT *in, Sint32 *full) {
    SFBUF_WORK *bufs;
    SFPTS_QUE *que;

    *full = 0;
    if (in->pts < 0) {
        return 0;
    }
    bufs = sfd->buf;
    que = &bufs[strm].u.ring.ptsque;
    if (que->ent == NULL) {
        return 0;
    }
    if (sfpts_WritePtsQueSub(que, in, full) == -1) {
        return SFLIB_SetErr(sfd, 0xFF000421);
    }
    return 0;
}

static Sint32 sfpts_WritePtsQueSub(SFPTS_QUE *que, SFPTS_ENT *in, Sint32 *full) {
    Sint32 wr;

    if (que->cnt == que->num) {
        *full = 1;
        return -1;
    }
    wr = que->wr;
    que->ent[wr] = *in;
    wr = SFPTS_WRAP(wr + 1, que->num);
    que->cnt++;
    que->wr = wr;
    if (que->cnt >= que->num) {
        *full = 1;
    } else {
        *full = 0;
    }
    return 0;
}

/* The caller supplies a valid ring index and a writable output separate from the queue.
 * A miss leaves pts at -1 and the other output fields untouched. The position can be in
 * the ring or one lap beyond it. A nonempty queue needs a valid read index and at most
 * num entries. */
Sint32 SFPTS_ReadPtsQue(SFD sfd, Sint32 strm, Uint32 pos, SFPTS_ENT *out) {
    SFBUF_WORK *bufs = sfd->buf;
    SFBUF_RING *ring;
    SFPTS_QUE *que;
    Uint32 ofst;
    Uint32 size;

    out->pts = -1;
    ring = &bufs[strm].u.ring;
    que = &ring->ptsque;
    ofst = ring->sup.ofst;
    size = ring->sup.size;
    if (que->ent == NULL) {
        return 0;
    }
    if (pos >= ofst + size) {
        pos -= size;
    }
    sfpts_ReadPtsQueSub(que, pos, out, ofst, size);
    return 0;
}

/* Drop only entries before the match. Leave the matching entry available for another
 * picture in the same packet. */
static void sfpts_ReadPtsQueSub(SFPTS_QUE *que, Uint32 pos, SFPTS_ENT *out, Uint32 ofst,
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

/* Return the number of entries before the first one covering pos, or -1 on a miss.
 * Packet ranges exclude their end and can wrap once across the end of the byte ring.
 * The packet and ring end positions must fit in Uint32. */
static Sint32 sfpts_SearchPtsQue(SFPTS_QUE *que, Uint32 pos, Uint32 ofst, Uint32 size) {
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

/* Whether the PTS queue of ring `strm` is full (0 without a queue). */
Sint32 SFPTS_IsPtsQueFull(SFD sfd, Sint32 strm) {
    SFBUF_WORK *bufs = sfd->buf;
    SFPTS_QUE *que = &bufs[strm].u.ring.ptsque;

    if (que->ent == NULL) {
        return 0;
    }
    return que->cnt >= que->num;
}
