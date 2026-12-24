/* CRI SJ (sj_rbf.c, SJ/GC Ver.6.31): the ring buffer as a joint. The buffer has bsize bytes. The
 * xsize bytes behind it repeat its beginning, so that chunks across the end stay in one piece.
 *
 * Most public functions take the lock and call a worker, the static function with the same name in
 * small letters. The names of sjrbf_Create, sjrbf_Reset and the workers for the chunks are known
 * from Xenoblade Chronicles, those of sjrbf_Init and sjrbf_Finish from the client of MapleStory 2;
 * the others are inferred from them.
 *
 * In the PS2 release SJRBF_GetUuid, SJRBF_EntryErrFunc, SJRBF_GetNumData, SJRBF_GetBufPtr,
 * SJRBF_GetBufSize, SJRBF_GetXtrSize, SJRBF_SetFlowCnt and SJRBF_GetFlowCnt have no worker, take no
 * lock and do not check the joint. The North American Xbox release has a worker for
 * SJRBF_GetNumData, and the others check the joint themselves there, as they do here.
 * (SJRBF_SetFlowCnt is not in it.) They may have had workers as well: the Xbox compiler expanded
 * short ones. */
#include <stddef.h>
#include <string.h>

#include "CRI/sj.h"
#include "layout_check.h"

#define SJRBF_MAX_OBJ 256

typedef struct {
    SJ_IF *vtbl;                              /* 0x00 */
    Sint32 used;                              /* 0x04 */
    const UUID *uuid;                         /* 0x08 */
    Sint32 ndata;                             /* 0x0C data bytes in the buffer */
    Sint32 nroom;                             /* 0x10 free bytes in the buffer */
    Sint32 wpos;                              /* 0x14 next free (write) position */
    Sint32 rpos;                              /* 0x18 next data (read) position */
    Sint8 *buf;                               /* 0x1C */
    Sint32 bsize;                             /* 0x20 */
    Sint32 xsize;                             /* 0x24 extra bytes mirroring the buffer start */
    Sint32 flow[2][2];                        /* 0x28 [id][0 = taken, 1 = put] byte counters */
    void (*errfunc)(void *obj, Sint32 ecode); /* 0x38 */
    void *errobj;                             /* 0x3C */
} SJRBF_OBJ;

CHECK_SIZEOF(SJRBF_OBJ, 0x40);

/* build string: unreferenced, but kept in the original data */
static const Char8 sj_build[] = "\nSJ/GC Ver.6.31 Build:Feb 28 2005 15:48:28\n";

static const UUID sjrbf_uuid = {
    0x3B9A9E81, 0x0DBB, 0x11D2, {0xA6, 0xBF, 0x44, 0x45, 0x53, 0x54, 0x00, 0x00}};

void SJRBF_Destroy(SJ sj);

const UUID *SJRBF_GetUuid(SJ sj);

void SJRBF_Reset(SJ sj);

void SJRBF_GetChunk(SJ sj, Sint32 id, Sint32 nbyte, SJCK *ck);

void SJRBF_UngetChunk(SJ sj, Sint32 id, SJCK *ck);

void SJRBF_PutChunk(SJ sj, Sint32 id, SJCK *ck);

Sint32 SJRBF_GetNumData(SJ sj, Sint32 id);

Sint32 SJRBF_IsGetChunk(SJ sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte);

void SJRBF_EntryErrFunc(SJ sj, void (*func)(void *obj, Sint32 ecode), void *obj);

SJ_IF sjrbf_vtbl = {
    NULL,
    NULL,
    NULL,
    SJRBF_Destroy,
    SJRBF_GetUuid,
    SJRBF_Reset,
    SJRBF_GetChunk,
    SJRBF_UngetChunk,
    SJRBF_PutChunk,
    SJRBF_GetNumData,
    SJRBF_IsGetChunk,
    SJRBF_EntryErrFunc,
};

Sint32 sjrbf_init_cnt = 0;

SJRBF_OBJ sjrbf_obj[SJRBF_MAX_OBJ];

static void sjrbf_Init(void);
static void sjrbf_Finish(void);
static SJRBF_OBJ *sjrbf_Create(Sint8 *buf, Sint32 bsize, Sint32 xsize);
static void sjrbf_Destroy(SJRBF_OBJ *sjrbf);
static void sjrbf_Reset(SJRBF_OBJ *sjrbf);
static Sint32 sjrbf_GetNumData(SJRBF_OBJ *sjrbf, Sint32 id);
static void sjrbf_GetChunk(SJRBF_OBJ *sjrbf, Sint32 id, Sint32 nbyte, SJCK *ck);
static void sjrbf_PutChunk(SJRBF_OBJ *sjrbf, Sint32 id, SJCK *ck);
static void sjrbf_UngetChunk(SJRBF_OBJ *sjrbf, Sint32 id, SJCK *ck);
static Sint32 sjrbf_IsGetChunk(SJRBF_OBJ *sjrbf, Sint32 id, Sint32 nbyte, Sint32 *rbyte);

/* Default error callback of a joint: reports "SJRBF Error". */
void SJRBF_Error(void *obj, Sint32 ecode) {
    SJERR_CallErr("SJRBF Error");
}

/* Reports the two parts of a message as one (0x1567F0 in the PS2 release; the name is inferred). */
static void sjrbf_CallErr(const Char8 *code, const Char8 *text) {
    Char8 msg[64];

    strcpy(msg, code);
    strcat(msg, text);
    SJERR_CallErr(msg);
}

/* Clears the table on the first init. */
void SJRBF_Init(void) {
    SJCRS_Init();
    SJCRS_Lock();
    sjrbf_Init();
    SJCRS_Unlock();
}

static void sjrbf_Init(void) {
    if (sjrbf_init_cnt == 0) {
        memset(sjrbf_obj, 0, sizeof(sjrbf_obj));
    }
    sjrbf_init_cnt++;
}

/* Clears the table on the last release. */
void SJRBF_Finish(void) {
    SJCRS_Lock();
    sjrbf_Finish();
    SJCRS_Unlock();
    SJCRS_Finish();
}

static void sjrbf_Finish(void) {
    if (--sjrbf_init_cnt == 0) {
        memset(sjrbf_obj, 0, sizeof(sjrbf_obj));
    }
}

/* Creates an empty ring over the caller's `buf`, which has `bsize` bytes plus `xsize` for the
 * mirror. NULL when all slots are in use. */
SJ SJRBF_Create(Sint8 *buf, Sint32 bsize, Sint32 xsize) {
    SJRBF_OBJ *sjrbf;

    SJCRS_Lock();
    sjrbf = sjrbf_Create(buf, bsize, xsize);
    SJCRS_Unlock();
    return (SJ)sjrbf;
}

static SJRBF_OBJ *sjrbf_Create(Sint8 *buf, Sint32 bsize, Sint32 xsize) {
    SJRBF_OBJ *sjrbf;
    Sint32 i;

    for (i = 0; i < SJRBF_MAX_OBJ; i++) {
        if (!sjrbf_obj[i].used) {
            break;
        }
    }
    if (i == SJRBF_MAX_OBJ) {
        return NULL;
    }
    sjrbf = &sjrbf_obj[i];
    sjrbf->used = TRUE;
    sjrbf->vtbl = &sjrbf_vtbl;
    sjrbf->buf = buf;
    sjrbf->bsize = bsize;
    sjrbf->xsize = xsize;
    sjrbf->uuid = &sjrbf_uuid;
    sjrbf->errfunc = SJRBF_Error;
    sjrbf->errobj = sjrbf;
    sjrbf_Reset(sjrbf);
    return sjrbf;
}

/* Frees the slot. The buffer belongs to the caller. */
void SJRBF_Destroy(SJ sj) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;

    SJCRS_Lock();
    sjrbf_Destroy(sjrbf);
    SJCRS_Unlock();
}

static void sjrbf_Destroy(SJRBF_OBJ *sjrbf) {
    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090201", " : NULL pointer is specified.");
        return;
    }
    if (!sjrbf->used) {
        sjrbf_CallErr("E2004090202", " : Specified handle is invalid.");
        return;
    }
    memset(sjrbf, 0, sizeof(SJRBF_OBJ));
    sjrbf->used = FALSE;
}

/* The UUID that tells a ring buffer joint from the other kinds. */
const UUID *SJRBF_GetUuid(SJ sj) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;
    const UUID *uuid;

    SJCRS_Lock();
    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090203", " : NULL pointer is specified.");
        uuid = NULL;
    } else if (!sjrbf->used) {
        sjrbf_CallErr("E2004090204", " : Specified handle is invalid.");
        uuid = NULL;
    } else {
        uuid = sjrbf->uuid;
    }
    SJCRS_Unlock();
    return uuid;
}

/* Replaces the error callback of the joint. */
void SJRBF_EntryErrFunc(SJ sj, void (*func)(void *obj, Sint32 ecode), void *obj) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;

    SJCRS_Lock();
    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090205", " : NULL pointer is specified.");
    } else if (!sjrbf->used) {
        sjrbf_CallErr("E2004090206", " : Specified handle is invalid.");
    } else {
        sjrbf->errfunc = func;
        sjrbf->errobj = obj;
    }
    SJCRS_Unlock();
}

/* Empties the ring: all bytes free, both positions at 0, counters cleared. */
void SJRBF_Reset(SJ sj) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;

    SJCRS_Lock();
    sjrbf_Reset(sjrbf);
    SJCRS_Unlock();
}

static void sjrbf_Reset(SJRBF_OBJ *sjrbf) {
    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090207", " : NULL pointer is specified.");
        return;
    }
    if (!sjrbf->used) {
        sjrbf_CallErr("E2004090208", " : Specified handle is invalid.");
        return;
    }
    sjrbf->ndata = 0;
    sjrbf->nroom = sjrbf->bsize;
    sjrbf->wpos = 0;
    sjrbf->rpos = 0;
    sjrbf->flow[SJ_LIN_FREE][0] = 0;
    sjrbf->flow[SJ_LIN_FREE][1] = 0;
    sjrbf->flow[SJ_LIN_DATA][0] = 0;
    sjrbf->flow[SJ_LIN_DATA][1] = 0;
}

/* The bytes on one side of the whole ring: data to read or free space to write to. */
Sint32 SJRBF_GetNumData(SJ sj, Sint32 id) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;
    Sint32 nbyte;

    SJCRS_Lock();
    nbyte = sjrbf_GetNumData(sjrbf, id);
    SJCRS_Unlock();
    return nbyte;
}

/* (0x32C780 in the North American Xbox release) */
static Sint32 sjrbf_GetNumData(SJRBF_OBJ *sjrbf, Sint32 id) {
    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090209", " : NULL pointer is specified.");
        return 0;
    }
    if (!sjrbf->used) {
        sjrbf_CallErr("E2004090210", " : Specified handle is invalid.");
        return 0;
    }
    if (id == SJ_LIN_DATA) {
        return sjrbf->ndata;
    }
    if (id == SJ_LIN_FREE) {
        return sjrbf->nroom;
    }
    if (sjrbf->errfunc != NULL) {
        sjrbf->errfunc(sjrbf->errobj, SJ_ERR_PRM);
    }
    return 0;
}

/* Takes up to `nbyte` bytes in one piece from a side: free space at the write position or data at
 * the read position. One piece reaches up to the end of the buffer plus the mirror, so ck->len can
 * be less than was asked for. Moves the position on and lowers the side's count. */
void SJRBF_GetChunk(SJ sj, Sint32 id, Sint32 nbyte, SJCK *ck) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;

    SJCRS_Lock();
    sjrbf_GetChunk(sjrbf, id, nbyte, ck);
    SJCRS_Unlock();
}

static void sjrbf_GetChunk(SJRBF_OBJ *sjrbf, Sint32 id, Sint32 nbyte, SJCK *ck) {
    Sint32 len;

    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090211", " : NULL pointer is specified.");
        return;
    }
    if (!sjrbf->used) {
        sjrbf_CallErr("E2004090212", " : Specified handle is invalid.");
        return;
    }
    if (sjrbf->bsize == 0) {
        sjrbf_CallErr("E2004090219", " : Illegal buffer size.");
        return;
    }
    if (id == SJ_LIN_FREE) {
        len = sjrbf->bsize - sjrbf->wpos + sjrbf->xsize;
        ck->len = (sjrbf->nroom < len) ? sjrbf->nroom : len;
        ck->len = (ck->len < nbyte) ? ck->len : nbyte;
        ck->data = sjrbf->buf + sjrbf->wpos;
        sjrbf->wpos = (sjrbf->wpos + ck->len) % sjrbf->bsize;
        sjrbf->nroom -= ck->len;
        sjrbf->flow[SJ_LIN_FREE][0] += ck->len;
    } else if (id == SJ_LIN_DATA) {
        len = sjrbf->bsize - sjrbf->rpos + sjrbf->xsize;
        ck->len = (sjrbf->ndata < len) ? sjrbf->ndata : len;
        ck->len = (ck->len < nbyte) ? ck->len : nbyte;
        ck->data = sjrbf->buf + sjrbf->rpos;
        sjrbf->rpos = (sjrbf->rpos + ck->len) % sjrbf->bsize;
        sjrbf->ndata -= ck->len;
        sjrbf->flow[SJ_LIN_DATA][0] += ck->len;
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjrbf->errfunc != NULL) {
            sjrbf->errfunc(sjrbf->errobj, SJ_ERR_PRM);
        }
    }
}

/* Hands a chunk to a side: written bytes become data (and are copied to the mirror, or from the
 * mirror to the start of the buffer), read bytes become free space. */
void SJRBF_PutChunk(SJ sj, Sint32 id, SJCK *ck) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;

    SJCRS_Lock();
    sjrbf_PutChunk(sjrbf, id, ck);
    SJCRS_Unlock();
}

static void sjrbf_PutChunk(SJRBF_OBJ *sjrbf, Sint32 id, SJCK *ck) {
    Sint32 ofs;
    Sint32 len;

    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090213", " : NULL pointer is specified.");
        return;
    }
    if (!sjrbf->used) {
        sjrbf_CallErr("E2004090214", " : Specified handle is invalid.");
        return;
    }
    if (ck->len <= 0 || ck->data == NULL) {
        return;
    }
    if (id == SJ_LIN_DATA) {
        /* what lies in the first xsize bytes is copied behind the end of the buffer */
        ofs = ck->data - sjrbf->buf;
        if (ofs < sjrbf->xsize) {
            len = sjrbf->xsize - ofs;
            if (ck->len < len) {
                len = ck->len;
            }
            memcpy(&sjrbf->buf[sjrbf->bsize + ofs], ck->data, len);
        }
        /* what lies behind the end of the buffer is copied to its start */
        ofs = (ck->data - sjrbf->buf) + ck->len;
        if (ofs > sjrbf->bsize) {
            len = ofs - sjrbf->bsize;
            if (ck->len < len) {
                len = ck->len;
            }
            memcpy(sjrbf->buf, sjrbf->buf + (ofs - len), len);
        }
        sjrbf->ndata += ck->len;
        sjrbf->flow[SJ_LIN_DATA][1] += ck->len;
    } else if (id == SJ_LIN_FREE) {
        sjrbf->nroom += ck->len;
        sjrbf->flow[SJ_LIN_FREE][1] += ck->len;
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjrbf->errfunc != NULL) {
            sjrbf->errfunc(sjrbf->errobj, SJ_ERR_PRM);
        }
    }
}

/* Gives the chunk taken last from a side back: it has to end at the side's position. */
void SJRBF_UngetChunk(SJ sj, Sint32 id, SJCK *ck) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;

    SJCRS_Lock();
    sjrbf_UngetChunk(sjrbf, id, ck);
    SJCRS_Unlock();
}

static void sjrbf_UngetChunk(SJRBF_OBJ *sjrbf, Sint32 id, SJCK *ck) {
    Sint32 ofs;

    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090215", " : NULL pointer is specified.");
        return;
    }
    if (!sjrbf->used) {
        sjrbf_CallErr("E2004090216", " : Specified handle is invalid.");
        return;
    }
    if (sjrbf->bsize == 0) {
        sjrbf_CallErr("E2004090220", " : Illegal buffer size.");
        return;
    }
    if (ck->len <= 0 || ck->data == NULL) {
        return;
    }
    if (id == SJ_LIN_FREE) {
        ofs = (sjrbf->wpos + sjrbf->bsize - ck->len) % sjrbf->bsize;
        if (ofs == (ck->data - sjrbf->buf) % sjrbf->bsize) {
            sjrbf->wpos = ofs;
            sjrbf->nroom += ck->len;
        } else {
            if (sjrbf->errfunc != NULL) {
                sjrbf->errfunc(sjrbf->errobj, SJ_ERR_PRM);
            }
        }
        sjrbf->flow[SJ_LIN_FREE][0] -= ck->len;
    } else if (id == SJ_LIN_DATA) {
        ofs = (sjrbf->rpos + sjrbf->bsize - ck->len) % sjrbf->bsize;
        if (ofs == (ck->data - sjrbf->buf) % sjrbf->bsize) {
            sjrbf->rpos = ofs;
            sjrbf->ndata += ck->len;
        } else {
            if (sjrbf->errfunc != NULL) {
                sjrbf->errfunc(sjrbf->errobj, SJ_ERR_PRM);
            }
        }
        sjrbf->flow[SJ_LIN_DATA][0] -= ck->len;
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjrbf->errfunc != NULL) {
            sjrbf->errfunc(sjrbf->errobj, SJ_ERR_PRM);
        }
    }
}

/* Whether `nbyte` bytes can be taken from a side in one piece; *rbyte receives how many of them
 * there are. */
Sint32 SJRBF_IsGetChunk(SJ sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;
    Sint32 enough;

    SJCRS_Lock();
    enough = sjrbf_IsGetChunk(sjrbf, id, nbyte, rbyte);
    SJCRS_Unlock();
    return enough;
}

static Sint32 sjrbf_IsGetChunk(SJRBF_OBJ *sjrbf, Sint32 id, Sint32 nbyte, Sint32 *rbyte) {
    Sint32 len;
    Sint32 n;

    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090217", " : NULL pointer is specified.");
        return FALSE;
    }
    if (!sjrbf->used) {
        sjrbf_CallErr("E2004090218", " : Specified handle is invalid.");
        return FALSE;
    }
    if (id == SJ_LIN_FREE) {
        len = sjrbf->bsize - sjrbf->wpos + sjrbf->xsize;
        n = (sjrbf->nroom < len) ? sjrbf->nroom : len;
        n = (n < nbyte) ? n : nbyte;
    } else if (id == SJ_LIN_DATA) {
        len = sjrbf->bsize - sjrbf->rpos + sjrbf->xsize;
        n = (sjrbf->ndata < len) ? sjrbf->ndata : len;
        n = (n < nbyte) ? n : nbyte;
    } else {
        n = 0;
        if (sjrbf->errfunc != NULL) {
            sjrbf->errfunc(sjrbf->errobj, SJ_ERR_PRM);
        }
    }
    *rbyte = n;
    if (n != nbyte) {
        return FALSE;
    }
    return TRUE;
}

/* The start of the buffer; adx_sjd.c turns chunk addresses into ring positions with it. */
void *SJRBF_GetBufPtr(SJ sj) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;
    void *buf;

    SJCRS_Lock();
    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090221", " : NULL pointer is specified.");
        buf = NULL;
    } else if (!sjrbf->used) {
        sjrbf_CallErr("E2004090222", " : Specified handle is invalid.");
        buf = NULL;
    } else {
        buf = sjrbf->buf;
    }
    SJCRS_Unlock();
    return buf;
}

/* The size of the ring in bytes, without the mirror. */
Sint32 SJRBF_GetBufSize(SJ sj) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;
    Sint32 bsize;

    SJCRS_Lock();
    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090223", " : NULL pointer is specified.");
        bsize = 0;
    } else if (!sjrbf->used) {
        sjrbf_CallErr("E2004090224", " : Specified handle is invalid.");
        bsize = 0;
    } else {
        bsize = sjrbf->bsize;
    }
    SJCRS_Unlock();
    return bsize;
}

/* The size of the mirror in bytes. */
Sint32 SJRBF_GetXtrSize(SJ sj) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;
    Sint32 xsize;

    SJCRS_Lock();
    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090225", " : NULL pointer is specified.");
        xsize = 0;
    } else if (!sjrbf->used) {
        sjrbf_CallErr("E2004090226", " : Specified handle is invalid.");
        xsize = 0;
    } else {
        xsize = sjrbf->xsize;
    }
    SJCRS_Unlock();
    return xsize;
}

/* Sets a byte counter of a side; `dir` is 0 for the bytes taken and 1 for the bytes put.
 *
 * Nothing in this game calls this function (0x1573A8 in the PS2 release), so the linker dropped it,
 * but the two error codes are still there; the checks follow the functions around it. */
void SJRBF_SetFlowCnt(SJ sj, Sint32 id, Sint32 dir, Sint32 nbyte) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;

    SJCRS_Lock();
    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090227", " : NULL pointer is specified.");
    } else if (!sjrbf->used) {
        sjrbf_CallErr("E2004090228", " : Specified handle is invalid.");
    } else {
        sjrbf->flow[id][dir] = nbyte;
    }
    SJCRS_Unlock();
}

/* The counter that SJRBF_SetFlowCnt sets. */
Sint32 SJRBF_GetFlowCnt(SJ sj, Sint32 id, Sint32 dir) {
    SJRBF_OBJ *sjrbf = (SJRBF_OBJ *)sj;
    Sint32 nbyte;

    SJCRS_Lock();
    if (sjrbf == NULL) {
        sjrbf_CallErr("E2004090229", " : NULL pointer is specified.");
        nbyte = 0;
    } else if (!sjrbf->used) {
        sjrbf_CallErr("E2004090230", " : Specified handle is invalid.");
        nbyte = 0;
    } else {
        nbyte = sjrbf->flow[id][dir];
    }
    SJCRS_Unlock();
    return nbyte;
}
