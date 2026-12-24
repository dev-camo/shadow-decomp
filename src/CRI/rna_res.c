/* CRI RNARES (rna_res.c): the ring buffers in the audio memory (ARAM) from which the sound output
 * (ax_rna.c) plays, one for each channel. All addresses and sizes count samples of 16 bits, as AX
 * does. */
#include <string.h>

#include <dolphin/ar.h>

#include "CRI/adx_rna.h"
#include "layout_check.h"

#define RNARES_MAX_OBJ 32
#define RNARES_BUF_SIZE 0x2000 /* in bytes */

struct RNARES_OBJ {
    Sint32 used; /* 0x0 */
    Uint32 buf;  /* 0x4 */
    Uint32 size; /* 0x8 */
};
CHECK_SIZEOF(struct RNARES_OBJ, 0xC);

Uint32 rnares_init_cnt = 0;
/* Nonzero: the user has set the next three variables and RNARES_Init does not take any memory. The
 * function that did that is not in this game, and its name is not known. */
Uint32 rnares_setup_fg = 0;
Uint32 rnares_nbuf = 0;
Uint32 rnares_aram_size = 0;
Uint32 rnares_aram_ptr = 0;

struct RNARES_OBJ rnares_obj[RNARES_MAX_OBJ];

/* Matching workaround: gives a buffer its part of the ARAM. No copy of this function is known, it
 * is inferred: about 770 forms of RNARES_Init with this code in its loop (for and while loops, an
 * index or a pointer, locals in all orders) have other registers or another loop. The number's type
 * is signed because the counter's is not: with equal types the loop differs, too. Revisit if a
 * release with the function turns up. */
static void rnares_InitBuf(RNARES res, Sint32 no) {
    res->buf = (rnares_aram_ptr + no * RNARES_BUF_SIZE) / 2;
    res->size = RNARES_BUF_SIZE / 2;
}

/* Counts its users; only the first call does something. */
void RNARES_Init(void) {
    RNARES res;
    Uint32 i;

    if (rnares_init_cnt == 0) {
        if (rnares_setup_fg == 0) {
            rnares_nbuf = RNARES_MAX_OBJ;
            rnares_aram_size = RNARES_MAX_OBJ * RNARES_BUF_SIZE;
            rnares_aram_ptr = ARAlloc(RNARES_MAX_OBJ * RNARES_BUF_SIZE);
        }
        memset(rnares_obj, 0, sizeof(rnares_obj));
        res = rnares_obj;
        for (i = 0; i < rnares_nbuf; i++) {
            rnares_InitBuf(&res[i], i);
        }
    }
    rnares_init_cnt++;
}

/* The last user's call gives the memory back. ARFree frees what was allocated last, whoever that
 * was. */
void RNARES_Finish(void) {
    Sint32 i;
    Uint32 size;

    if (--rnares_init_cnt == 0) {
        for (i = 0; i < RNARES_MAX_OBJ; i++) {
            if (rnares_obj[i].used == 1) {
                RNARES_Destroy(&rnares_obj[i]);
            }
        }
        memset(rnares_obj, 0, sizeof(rnares_obj));
        if (rnares_setup_fg == 0) {
            ARFree(&size);
            if (size != rnares_aram_size) {
                RNAERR_CallErrFunc("E1090601:Free area other than ADX buffer.\n");
            }
            rnares_nbuf = 0;
            rnares_aram_size = 0;
            rnares_aram_ptr = 0;
        }
    }
}

RNARES RNARES_Create(void) {
    RNARES res;
    Sint32 i;

    for (i = 0; i < RNARES_MAX_OBJ; i++) {
        if (rnares_obj[i].used == 0) {
            break;
        }
    }
    if (i == RNARES_MAX_OBJ) {
        RNAERR_CallErrFunc("E1070313:Not enough RNARES handle.\n");
        return NULL;
    }
    res = &rnares_obj[i];
    res->used = 1;
    return res;
}

void RNARES_Destroy(RNARES res) {
    if (res != NULL) {
        res->used = 0;
    }
}

Uint32 RNARES_GetBuf(RNARES res) {
    if (res == NULL) {
        return 0;
    }
    return res->buf;
}

Sint32 RNARES_GetBufSize(RNARES res) {
    if (res == NULL) {
        return 0;
    }
    return res->size;
}
