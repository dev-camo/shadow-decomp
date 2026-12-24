/* CRI SJ (sj_uni.c): a joint for a chain of chunks. This game only starts and ends it, so the
 * linker dropped the other functions. The names of sjuni_Init and sjuni_Finish are inferred. */
#include <string.h>

#include "CRI/sj.h"
#include "layout_check.h"

#define SJUNI_MAX_OBJ 64

/* An entry of a chain of chunks. The caller's work area is a pool of these. */
typedef struct _sjck_chain {
    struct _sjck_chain *next; /* 0x00 */
    Sint32 rsv;               /* 0x04 */
    SJCK ck;                  /* 0x08 */
} SJCK_CHAIN;

CHECK_SIZEOF(SJCK_CHAIN, 0x10);

/* The members are those that the creation and the reset of such a joint use in the PS2 release
 * (SLUS-21261, 0x157598 and 0x1578A8); nothing in this game's code uses them. */
typedef struct {
    SJ_IF *vtbl;                              /* 0x00 */
    Sint8 used;                               /* 0x04 */
    Sint8 mode;                               /* 0x05 */
    Sint16 rsv1;                              /* 0x06 */
    const UUID *uuid;                         /* 0x08 */
    SJCK_CHAIN *ckcnwk;                       /* 0x0C work area */
    Sint32 nckcn;                             /* 0x10 entries of the work area */
    SJCK_CHAIN *pool;                         /* 0x14 unused entries */
    SJCK_CHAIN *lin[4];                       /* 0x18 chunks of each side */
    void (*errfunc)(void *obj, Sint32 ecode); /* 0x28 */
    void *errobj;                             /* 0x2C */
} SJUNI_OBJ;

CHECK_SIZEOF(SJUNI_OBJ, 0x30);

Sint32 sjuni_init_cnt = 0;

SJUNI_OBJ sjuni_obj[SJUNI_MAX_OBJ];

static void sjuni_Init(void);
static void sjuni_Finish(void);

/* Clears the table on the first init. */
void SJUNI_Init(void) {
    SJCRS_Init();
    SJCRS_Lock();
    sjuni_Init();
    SJCRS_Unlock();
}

static void sjuni_Init(void) {
    if (sjuni_init_cnt == 0) {
        memset(sjuni_obj, 0, sizeof(sjuni_obj));
    }
    sjuni_init_cnt++;
}

/* Clears the table on the last release. */
void SJUNI_Finish(void) {
    SJCRS_Lock();
    sjuni_Finish();
    SJCRS_Unlock();
    SJCRS_Finish();
}

static void sjuni_Finish(void) {
    if (--sjuni_init_cnt == 0) {
        memset(sjuni_obj, 0, sizeof(sjuni_obj));
    }
}
