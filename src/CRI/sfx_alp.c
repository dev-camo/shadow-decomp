/* Sofdec SFX alpha tables (sfx_alp.c, SFXA): per-converter alpha settings, either three fixed
 * alpha levels or an alpha ramp over a luma range, and the calls that build the ARGB8888
 * conversion tables from them through the table makers stored in the object (set with
 * SFX_SetMakeAlp3110Fn, SFX_SetMakeAlp3211Fn and SFX_SetMakeLumiFn).
 *
 * Function names follow the RE4 GameCube decompilation of the same file.
 */
#include <string.h>

#include "CRI/sfx.h"

#define SFXA_MAX_HN 8

typedef struct {
    Sint32 cnt;                /* 0x00 objects in use */
    Sint32 nobj;               /* 0x04 */
    SFXA_OBJ obj[SFXA_MAX_HN]; /* 0x08 */
} SFXA_WORK;
CHECK_SIZEOF(SFXA_WORK, 0x128);

SFXA_WORK sfxa_work;

/* Reports whether a luma table update is pending. This query and the three table builders
 * below require a live alpha object. Each builder needs a table large enough for its maker
 * when one is registered. */
Sint32 SFXA_IsNeedUpdateLumiTbl(SFXA_OBJ *sfxa) {
    return sfxa->need_update;
}

/* Builds the table with the "3211" variant of the three alpha levels (alp0, alp1, alp2). */
void SFXA_MakeAlp3211Tbl(SFXA_OBJ *sfxa, Sint32 frmno, void *tbl) {
    SFXA_MakeAlp3Fn make = sfxa->make_alp3211;
    Uint8 alp0 = sfxa->alp[0];
    Uint8 alp1 = sfxa->alp[1];
    Uint8 alp2 = sfxa->alp[2];

    if (make != NULL) {
        make(tbl, alp0, alp1, alp2);
    }
}

/* Builds the table with the "3110" variant of the three alpha levels. */
void SFXA_MakeAlp3110Tbl(SFXA_OBJ *sfxa, Sint32 frmno, void *tbl) {
    SFXA_MakeAlp3Fn make = sfxa->make_alp3110;
    Uint8 alp0 = sfxa->alp[0];
    Uint8 alp1 = sfxa->alp[1];
    Uint8 alp2 = sfxa->alp[2];

    if (make != NULL) {
        make(tbl, alp0, alp1, alp2);
    }
}

/* Builds the table with alpha following the luma. Clears the update flag even when no
 * luma maker is registered. */
void SFXA_MakeAlpLumiTbl(SFXA_OBJ *sfxa, Sint32 frmno, void *tbl) {
    SFXA_MakeLumiFn make = sfxa->make_lumi;
    Sint32 lumi_mode = sfxa->lumi.mode;
    Sint32 lumi_lo = sfxa->lumi.lo;
    Sint32 lumi_hi = sfxa->lumi.hi;

    if (make != NULL) {
        make(lumi_mode, lumi_lo, lumi_hi, tbl);
    }
    sfxa->need_update = 0;
}

/* Releases the object and leaves its table makers in place. A non-NULL argument must be a
 * live pool entry. */
void SFXA_Destroy(SFXA_OBJ *sfxa) {
    if (sfxa == NULL) {
        return;
    }
    sfxa->used = 0;
    sfxa_work.cnt--;
}

/* First unused alpha object, or NULL. Inlined into SFXA_Create. */
static SFXA_OBJ *sfxa_search_free(void) {
    SFXA_OBJ *sfxa;
    Sint32 i;

    sfxa = sfxa_work.obj;
    for (i = 0; i < sfxa_work.nobj; i++) {
        if (sfxa->used == 0) {
            return sfxa;
        }
        sfxa++;
    }
    return NULL;
}

/* Takes the first free object or returns NULL if the pool is full. A reused entry keeps
 * its table makers. The default ramp rises over luma values 31 through 100. */
SFXA_OBJ *SFXA_Create(void) {
    SFXA_OBJ *sfxa;
    SFXA_LUMI *lumi;
    Uint8 *alp;

    sfxa = sfxa_search_free();
    if (sfxa == NULL) {
        return sfxa;
    }

    /* Matching workaround: use a local pointer for each group of inputs. With MWCC,
     * dropping either pointer changes seven instructions. Dropping both changes twelve.
     * Revisit if the original SFXA declarations or setters surface. */
    lumi = &sfxa->lumi;
    lumi->mode = 0;
    lumi->lo = 31;
    lumi->hi = 100;
    sfxa->need_update = 1;

    alp = sfxa->alp;
    alp[0] = 0;
    alp[1] = 127;
    alp[2] = 255;

    sfxa_work.cnt++;
    sfxa->used = 1;
    return sfxa;
}

void SFXA_Finish(void) {}

/* Clears the pool. On GameCube, all-zero bytes give null function pointers. */
void SFXA_Init(void) {
    memset(&sfxa_work, 0, sizeof(sfxa_work));
    sfxa_work.nobj = SFXA_MAX_HN;
}
