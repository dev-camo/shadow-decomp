#ifndef CRI_SKG_H
#define CRI_SKG_H

/* CRI SKG, the key generator of encrypted streams. Every file that uses it has these variables and
 * functions as its own static ones: the PS2 release has the functions twice, in front of those of
 * the decoder (adx_bsc.c) and of the encoder (adx_sje.c), and an unstripped PS2 binary of Sonic
 * Heroes has them three times, with these names. The key table is one object for all of them.
 */
#include <stddef.h>

#include "CRI/cri_xpt.h"

/* the key table (adx_bsc.c) */
extern const Sint16 skg_prim_tbl[1024];

static Sint32 skg_init_count = 0;
static void (*skg_err_func)(void *obj, const Char8 *msg) = NULL;
static void *skg_err_obj = NULL;

/* Nothing in the game registers the error callback or calls it; its two variables are all that is
 * left. (PS2 0x134848, 0x13FFF8) */
static Sint32 SKG_EntryErrFunc(void (*func)(void *obj, const Char8 *msg), void *obj) {
    skg_err_func = func;
    skg_err_obj = obj;
    return 0;
}

/* (PS2 0x134860, 0x140010) */
static Sint32 SKG_CallErrFunc(const Char8 *msg) {
    if (skg_err_func != NULL) {
        skg_err_func(skg_err_obj, msg);
    }
    return 0;
}

static Sint32 SKG_Init(void) {
    skg_init_count++;
    return 0;
}

static Sint32 SKG_Finish(void) {
    skg_init_count--;
    return 0;
}

/* one step of the key chain */
#define SKG_MIX(k, c) (skg_prim_tbl[((k) * skg_prim_tbl[0x80 + (c)]) % 1024])

/* Derives the three keys of a stream (start value, multiplier, addend) from the len characters of
 * str: each key runs through the prime table once, from a start value of its own. */
static Sint32 SKG_GenerateKey(const Char8 *str, Sint32 len, Sint16 *k0, Sint16 *km, Sint16 *ka) {
    Sint16 start;
    Sint16 mul;
    Sint16 add;
    Sint32 i;

    if (skg_init_count == 0) {
        SKG_Init();
    }
    *k0 = 0;
    *km = 0;
    *ka = 0;
    /* (sic) A null string with a length is read; "||" was probably meant. */
    if (str == NULL && len <= 0) {
        return 0;
    }
    start = skg_prim_tbl[0x100];
    for (i = 0; i < len; i++) {
        start = SKG_MIX(start, str[i]);
    }
    mul = skg_prim_tbl[0x200];
    for (i = 0; i < len; i++) {
        mul = SKG_MIX(mul, str[i]);
    }
    add = skg_prim_tbl[0x300];
    for (i = 0; i < len; i++) {
        add = SKG_MIX(add, str[i]);
    }
    *k0 = start;
    *km = mul;
    *ka = add;
    return 0;
}

/* The keys of the library's own key string. (PS2 0x134A90, 0x140240) */
static Sint32 SKG_GetDefKey(Sint16 *k0, Sint16 *km, Sint16 *ka) {
    if (skg_init_count == 0) {
        SKG_Init();
    }
    SKG_GenerateKey("CRI-MW", 6, k0, km, ka);
    return 0;
}

#endif
