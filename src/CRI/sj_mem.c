/* CRI SJ (sj_mem.c): the joint for a fixed piece of memory. All of it is data from the start, and
 * SJMEM_GetChunk goes through it once.
 *
 * Most public functions take the lock and call a worker, the static function with the same name in
 * small letters. The names of sjmem_Create and of the workers for the chunks are known from
 * Xenoblade Chronicles, those of sjmem_Init and sjmem_Finish from the client of MapleStory 2; the
 * others are inferred from them.
 *
 * In the PS2 release SJMEM_GetNumData, SJMEM_GetBufPtr and SJMEM_GetBufSize have no worker, take no
 * lock and do not check the joint. The North American Xbox release has a worker for the first one,
 * and SJMEM_GetBufSize checks the joint itself there, as it does here. (SJMEM_GetBufPtr is not in
 * it.) These two may have had workers as well: the Xbox compiler expanded short ones. */
#include <stddef.h>
#include <string.h>

#include "CRI/sj.h"
#include "layout_check.h"

#define SJMEM_MAX_OBJ 32

typedef struct {
    /* 0x00 */ SJ_IF *vtbl;
    /* 0x04 */ Sint32 used;
    /* 0x08 */ const UUID *uuid;
    /* 0x0C */ Sint32 ndata; /* unread bytes */
    /* 0x10 */ Sint32 rpos;  /* position of the next unread byte */
    /* 0x14 */ Sint8 *buf;
    /* 0x18 */ Sint32 bsize;
    /* 0x1C */ void (*errfunc)(void *obj, Sint32 ecode);
    /* 0x20 */ void *errobj;
} SJMEM_OBJ;

CHECK_SIZEOF(SJMEM_OBJ, 0x24);

static const UUID sjmem_uuid = {
    0xDD9EEE41, 0x1679, 0x11D2, {0x93, 0x6C, 0x00, 0x60, 0x08, 0x94, 0x48, 0xBC}};

void SJMEM_Destroy(SJ sj);

const UUID *SJMEM_GetUuid(SJ sj);

void SJMEM_Reset(SJ sj);

void SJMEM_GetChunk(SJ sj, Sint32 id, Sint32 nbyte, SJCK *ck);

void SJMEM_UngetChunk(SJ sj, Sint32 id, SJCK *ck);

void SJMEM_PutChunk(SJ sj, Sint32 id, SJCK *ck);

Sint32 SJMEM_GetNumData(SJ sj, Sint32 id);

Sint32 SJMEM_IsGetChunk(SJ sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte);

void SJMEM_EntryErrFunc(SJ sj, void (*func)(void *obj, Sint32 ecode), void *obj);

SJ_IF sjmem_vtbl = {
    NULL,
    NULL,
    NULL,
    SJMEM_Destroy,
    SJMEM_GetUuid,
    SJMEM_Reset,
    SJMEM_GetChunk,
    SJMEM_UngetChunk,
    SJMEM_PutChunk,
    SJMEM_GetNumData,
    SJMEM_IsGetChunk,
    SJMEM_EntryErrFunc,
};

Sint32 sjmem_init_cnt = 0;

SJMEM_OBJ sjmem_obj[SJMEM_MAX_OBJ];

static void sjmem_Init(void);
static void sjmem_Finish(void);
static SJMEM_OBJ *sjmem_Create(Sint8 *data, Sint32 dtsize);
static void sjmem_Destroy(SJMEM_OBJ *sjmem);
static const UUID *sjmem_GetUuid(SJMEM_OBJ *sjmem);
static void sjmem_EntryErrFunc(SJMEM_OBJ *sjmem, void (*func)(void *obj, Sint32 ecode), void *obj);
static void sjmem_Reset(SJMEM_OBJ *sjmem);
static Sint32 sjmem_GetNumData(SJMEM_OBJ *sjmem, Sint32 id);
static void sjmem_GetChunk(SJMEM_OBJ *sjmem, Sint32 id, Sint32 nbyte, SJCK *ck);
static void sjmem_PutChunk(SJMEM_OBJ *sjmem, Sint32 id, SJCK *ck);
static void sjmem_UngetChunk(SJMEM_OBJ *sjmem, Sint32 id, SJCK *ck);
static Sint32 sjmem_IsGetChunk(SJMEM_OBJ *sjmem, Sint32 id, Sint32 nbyte, Sint32 *rbyte);

/* Default error callback of a joint: reports "SJMEM Error". */
void SJMEM_Error(void *obj, Sint32 ecode) {
    SJERR_CallErr("SJMEM Error");
}

/* Reports the two parts of a message as one (0x155DD8 in the PS2 release; the name is inferred). */
static void sjmem_CallErr(const Char8 *code, const Char8 *text) {
    Char8 msg[64];

    strcpy(msg, code);
    strcat(msg, text);
    SJERR_CallErr(msg);
}

/* Clears the table on the first init. */
void SJMEM_Init(void) {
    SJCRS_Init();
    SJCRS_Lock();
    sjmem_Init();
    SJCRS_Unlock();
}

static void sjmem_Init(void) {
    if (sjmem_init_cnt == 0) {
        memset(sjmem_obj, 0, sizeof(sjmem_obj));
    }
    sjmem_init_cnt++;
}

/* Clears the table on the last release. */
void SJMEM_Finish(void) {
    SJCRS_Lock();
    sjmem_Finish();
    SJCRS_Unlock();
    SJCRS_Finish();
}

static void sjmem_Finish(void) {
    if (--sjmem_init_cnt == 0) {
        memset(sjmem_obj, 0, sizeof(sjmem_obj));
    }
}

/* Creates a read-only joint that presents the `dtsize` bytes at `data` (used for ADX data in
 * memory and for the dummy inputs of the SFA header insertion). NULL when all slots are in use. */
SJ SJMEM_Create(Sint8 *data, Sint32 dtsize) {
    SJMEM_OBJ *sjmem;

    SJCRS_Lock();
    sjmem = sjmem_Create(data, dtsize);
    SJCRS_Unlock();
    return (SJ)sjmem;
}

static SJMEM_OBJ *sjmem_Create(Sint8 *data, Sint32 dtsize) {
    SJMEM_OBJ *sjmem;
    Sint32 i;

    for (i = 0; i < SJMEM_MAX_OBJ; i++) {
        if (!sjmem_obj[i].used) {
            break;
        }
    }
    if (i == SJMEM_MAX_OBJ) {
        return NULL;
    }
    sjmem = &sjmem_obj[i];
    sjmem->used = TRUE;
    sjmem->vtbl = &sjmem_vtbl;
    sjmem->buf = data;
    sjmem->bsize = dtsize;
    sjmem->uuid = &sjmem_uuid;
    sjmem->errfunc = SJMEM_Error;
    sjmem->errobj = sjmem;
    sjmem_Reset(sjmem);
    return sjmem;
}

/* Frees the slot. The buffer belongs to the caller. */
void SJMEM_Destroy(SJ sj) {
    SJMEM_OBJ *sjmem = (SJMEM_OBJ *)sj;

    SJCRS_Lock();
    sjmem_Destroy(sjmem);
    SJCRS_Unlock();
}

static void sjmem_Destroy(SJMEM_OBJ *sjmem) {
    if (sjmem == NULL) {
        sjmem_CallErr("E2004090231", " : NULL pointer is specified.");
        return;
    }
    if (!sjmem->used) {
        sjmem_CallErr("E2004090232", " : Specified handle is invalid.");
        return;
    }
    memset(sjmem, 0, sizeof(SJMEM_OBJ));
    sjmem->used = FALSE;
}

/* The UUID that tells a memory joint from the other kinds. */
const UUID *SJMEM_GetUuid(SJ sj) {
    SJMEM_OBJ *sjmem = (SJMEM_OBJ *)sj;
    const UUID *uuid;

    SJCRS_Lock();
    uuid = sjmem_GetUuid(sjmem);
    SJCRS_Unlock();
    return uuid;
}

static const UUID *sjmem_GetUuid(SJMEM_OBJ *sjmem) {
    if (sjmem == NULL) {
        sjmem_CallErr("E2004090233", " : NULL pointer is specified.");
        return NULL;
    }
    if (!sjmem->used) {
        sjmem_CallErr("E2004090234", " : Specified handle is invalid.");
        return NULL;
    }
    return sjmem->uuid;
}

/* Replaces the error callback of the joint. */
void SJMEM_EntryErrFunc(SJ sj, void (*func)(void *obj, Sint32 ecode), void *obj) {
    SJMEM_OBJ *sjmem = (SJMEM_OBJ *)sj;

    SJCRS_Lock();
    sjmem_EntryErrFunc(sjmem, func, obj);
    SJCRS_Unlock();
}

static void sjmem_EntryErrFunc(SJMEM_OBJ *sjmem, void (*func)(void *obj, Sint32 ecode), void *obj) {
    if (sjmem == NULL) {
        sjmem_CallErr("E2004090235", " : NULL pointer is specified.");
        return;
    }
    if (!sjmem->used) {
        sjmem_CallErr("E2004090236", " : Specified handle is invalid.");
        return;
    }
    sjmem->errfunc = func;
    sjmem->errobj = obj;
}

/* Rewinds: the whole buffer is unread data again. */
void SJMEM_Reset(SJ sj) {
    SJMEM_OBJ *sjmem = (SJMEM_OBJ *)sj;

    SJCRS_Lock();
    sjmem_Reset(sjmem);
    SJCRS_Unlock();
}

static void sjmem_Reset(SJMEM_OBJ *sjmem) {
    if (sjmem == NULL) {
        sjmem_CallErr("E2004090237", " : NULL pointer is specified.");
        return;
    }
    if (!sjmem->used) {
        sjmem_CallErr("E2004090238", " : Specified handle is invalid.");
        return;
    }
    sjmem->ndata = sjmem->bsize;
    sjmem->rpos = 0;
}

/* The unread bytes; a memory joint never has free space. */
Sint32 SJMEM_GetNumData(SJ sj, Sint32 id) {
    SJMEM_OBJ *sjmem = (SJMEM_OBJ *)sj;
    Sint32 ndata;

    SJCRS_Lock();
    ndata = sjmem_GetNumData(sjmem, id);
    SJCRS_Unlock();
    return ndata;
}

/* (0x32E9A0 in the North American Xbox release) */
static Sint32 sjmem_GetNumData(SJMEM_OBJ *sjmem, Sint32 id) {
    if (sjmem == NULL) {
        sjmem_CallErr("E2004090239", " : NULL pointer is specified.");
        return 0;
    }
    if (!sjmem->used) {
        sjmem_CallErr("E2004090240", " : Specified handle is invalid.");
        return 0;
    }
    if (id == SJ_LIN_DATA) {
        return sjmem->ndata;
    }
    if (id == SJ_LIN_FREE) {
        return 0;
    }
    if (sjmem->errfunc != NULL) {
        sjmem->errfunc(sjmem->errobj, SJ_ERR_PRM);
    }
    return 0;
}

/* Takes the next `nbyte` unread bytes, or what is left of them. The free side gives an empty
 * chunk. */
void SJMEM_GetChunk(SJ sj, Sint32 id, Sint32 nbyte, SJCK *ck) {
    SJMEM_OBJ *sjmem = (SJMEM_OBJ *)sj;

    SJCRS_Lock();
    sjmem_GetChunk(sjmem, id, nbyte, ck);
    SJCRS_Unlock();
}

static void sjmem_GetChunk(SJMEM_OBJ *sjmem, Sint32 id, Sint32 nbyte, SJCK *ck) {
    if (sjmem == NULL) {
        sjmem_CallErr("E2004090241", " : NULL pointer is specified.");
        return;
    }
    if (!sjmem->used) {
        sjmem_CallErr("E2004090242", " : Specified handle is invalid.");
        return;
    }
    if (id == SJ_LIN_FREE) {
        ck->len = 0;
        ck->data = NULL;
    } else if (id == SJ_LIN_DATA) {
        ck->len = (sjmem->ndata < nbyte) ? sjmem->ndata : nbyte;
        ck->data = sjmem->buf + sjmem->rpos;
        sjmem->rpos += ck->len;
        sjmem->ndata -= ck->len;
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjmem->errfunc != NULL) {
            sjmem->errfunc(sjmem->errobj, SJ_ERR_PRM);
        }
    }
}

/* Nothing to do for either side, because a memory joint is not written to. Another number is an
 * error. */
void SJMEM_PutChunk(SJ sj, Sint32 id, SJCK *ck) {
    SJMEM_OBJ *sjmem = (SJMEM_OBJ *)sj;

    SJCRS_Lock();
    sjmem_PutChunk(sjmem, id, ck);
    SJCRS_Unlock();
}

static void sjmem_PutChunk(SJMEM_OBJ *sjmem, Sint32 id, SJCK *ck) {
    if (sjmem == NULL) {
        sjmem_CallErr("E2004090243", " : NULL pointer is specified.");
        return;
    }
    if (!sjmem->used) {
        sjmem_CallErr("E2004090244", " : Specified handle is invalid.");
        return;
    }
    if (ck->len <= 0 || ck->data == NULL) {
        return;
    }
    if (id != SJ_LIN_FREE && id != SJ_LIN_DATA) {
        ck->len = 0;
        ck->data = NULL;
        if (sjmem->errfunc != NULL) {
            sjmem->errfunc(sjmem->errobj, SJ_ERR_PRM);
        }
    }
}

/* Gives the chunk taken last back: it has to end at the read position. */
void SJMEM_UngetChunk(SJ sj, Sint32 id, SJCK *ck) {
    SJMEM_OBJ *sjmem = (SJMEM_OBJ *)sj;

    SJCRS_Lock();
    sjmem_UngetChunk(sjmem, id, ck);
    SJCRS_Unlock();
}

static void sjmem_UngetChunk(SJMEM_OBJ *sjmem, Sint32 id, SJCK *ck) {
    Sint32 rpos;
    Sint32 ndata;

    if (sjmem == NULL) {
        sjmem_CallErr("E2004090245", " : NULL pointer is specified.");
        return;
    }
    if (!sjmem->used) {
        sjmem_CallErr("E2004090246", " : Specified handle is invalid.");
        return;
    }
    if (ck->len <= 0 || ck->data == NULL) {
        return;
    }
    if (id == SJ_LIN_FREE) {
        if (sjmem->errfunc != NULL) {
            sjmem->errfunc(sjmem->errobj, SJ_ERR_PRM);
        }
    } else if (id == SJ_LIN_DATA) {
        rpos = sjmem->rpos - ck->len;
        rpos = (rpos > 0) ? rpos : 0;
        sjmem->rpos = rpos;
        ndata = sjmem->ndata + ck->len;
        sjmem->ndata = (sjmem->bsize < ndata) ? sjmem->bsize : ndata;
        if (rpos != ck->data - sjmem->buf) {
            if (sjmem->errfunc != NULL) {
                sjmem->errfunc(sjmem->errobj, SJ_ERR_PRM);
            }
        }
    } else {
        ck->len = 0;
        ck->data = NULL;
        if (sjmem->errfunc != NULL) {
            sjmem->errfunc(sjmem->errobj, SJ_ERR_PRM);
        }
    }
}

/* Whether `nbyte` bytes can be taken; *rbyte receives how many of them there are. */
Sint32 SJMEM_IsGetChunk(SJ sj, Sint32 id, Sint32 nbyte, Sint32 *rbyte) {
    SJMEM_OBJ *sjmem = (SJMEM_OBJ *)sj;
    Sint32 enough;

    SJCRS_Lock();
    enough = sjmem_IsGetChunk(sjmem, id, nbyte, rbyte);
    SJCRS_Unlock();
    return enough;
}

static Sint32 sjmem_IsGetChunk(SJMEM_OBJ *sjmem, Sint32 id, Sint32 nbyte, Sint32 *rbyte) {
    Sint32 n;

    if (sjmem == NULL) {
        sjmem_CallErr("E2004090247", " : NULL pointer is specified.");
        return FALSE;
    }
    if (!sjmem->used) {
        sjmem_CallErr("E2004090248", " : Specified handle is invalid.");
        return FALSE;
    }
    if (id == SJ_LIN_FREE) {
        n = 0;
    } else if (id == SJ_LIN_DATA) {
        n = (sjmem->ndata < nbyte) ? sjmem->ndata : nbyte;
    } else {
        n = 0;
        if (sjmem->errfunc != NULL) {
            sjmem->errfunc(sjmem->errobj, SJ_ERR_PRM);
        }
    }
    *rbyte = n;
    if (n != nbyte) {
        return FALSE;
    }
    return TRUE;
}

/* The buffer.
 *
 * Nothing in this game calls this function (0x1567C0 in the PS2 release), so the linker dropped it,
 * but the two error codes are still there; the checks follow the functions around it. */
void *SJMEM_GetBufPtr(SJ sj) {
    SJMEM_OBJ *sjmem = (SJMEM_OBJ *)sj;
    void *buf;

    SJCRS_Lock();
    if (sjmem == NULL) {
        sjmem_CallErr("E2004090249", " : NULL pointer is specified.");
        buf = NULL;
    } else if (!sjmem->used) {
        sjmem_CallErr("E2004090250", " : Specified handle is invalid.");
        buf = NULL;
    } else {
        buf = sjmem->buf;
    }
    SJCRS_Unlock();
    return buf;
}

/* The size of the buffer in bytes. */
Sint32 SJMEM_GetBufSize(SJ sj) {
    SJMEM_OBJ *sjmem = (SJMEM_OBJ *)sj;
    Sint32 bsize;

    SJCRS_Lock();
    if (sjmem == NULL) {
        sjmem_CallErr("E2004090251", " : NULL pointer is specified.");
        bsize = 0;
    } else if (!sjmem->used) {
        sjmem_CallErr("E2004090252", " : Specified handle is invalid.");
        bsize = 0;
    } else {
        bsize = sjmem->bsize;
    }
    SJCRS_Unlock();
    return bsize;
}
