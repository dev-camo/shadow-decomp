/* CRI SFX (sfx_lib.c, SFX/GC Ver.2.29): the library that converts the decoder's frames for the
 * user: its start and end, its handles and the error callback. */
#include <string.h>

#include "CRI/cft.h"
#include "CRI/sfx.h"

const Char8 sfx_ver_str[] = "\nCRI SFX/GC Ver.2.29 Build:Feb 28 2005 19:36:34\n";

Sint32 sfx_init_cnt = 0;

Sint32 sfxcnv_forcesplit = 0;

static const Char8 *sfx_dummy;
SFX_LIBWORK sfx_libwork;

static void sfx_InitLibWork(void);
static SFX_OBJ *sfx_SearchFreeHn(void);
static void sfx_InitHn(SFX_OBJ *sfx, void *work, Sint32 wsize);
static Bool sfx_IsEnoughHnWorkSize(Sint32 wsize);

/* One-time library start. */
void SFX_Init(void) {
    if (sfx_init_cnt < 1) {
        sfx_dummy = sfx_GetVersionStr();
        sfx_InitLibWork();
        SFXSUD_Init();
        SFXZ_Init();
        SFXA_Init();
        sfxcnv_forcesplit = 0;
        sfx_init_cnt++;
    }
}

const Char8 *sfx_GetVersionStr(void) {
    return sfx_ver_str;
}

static void sfx_InitLibWork(void) {
    memset(&sfx_libwork, 0, sizeof(sfx_libwork));
    sfx_libwork.max_hn = SFX_MAX_HN;
    SFX_SetCcirFx(1);
    CFT_Init();
}

/* Stops the modules started by SFX_Init. */
void SFX_Finish(void) {
    if (sfx_init_cnt > 0) {
        SFXZ_Finish();
        SFXA_Finish();
        SFXSUD_Finish();
        CFT_Finish();
        sfx_init_cnt--;
    }
}

/* Installs the error callback. */
void SFX_SetErrFn(SFX_ERRFN fn, void *obj) {
    sfx_libwork.errfn = fn;
    sfx_libwork.errobj = obj;
}

/* Takes a free handle and sets it up over the caller's work: four 0x400-byte buffers from the
 * 32-byte aligned start of the work, plus a Z object and an alpha object. Returns NULL (and
 * reports an error, except when no handle is free) when the work is too small or an object
 * cannot be created. */
SFX_OBJ *SFX_Create(void *work, Sint32 wsize) {
    SFX_OBJ *sfx;
    SFXZ_OBJ *sfxz;
    SFXA_OBJ *sfxa;

    sfx = sfx_SearchFreeHn();
    if (sfx == NULL) {
        return sfx;
    }
    if (sfx_IsEnoughHnWorkSize(wsize) != TRUE) {
        SFXLIB_Error(NULL, NULL, "E201194: sfx_InitHn: work size is short.");
        return NULL;
    }
    sfx_InitHn(sfx, work, wsize);
    sfxz = SFXZ_Create();
    if (sfxz == NULL) {
        SFXLIB_Error(NULL, NULL, "E201281: SfxZHn: can't create.");
        SFX_Destroy(sfx);
        return NULL;
    }
    sfx->sfxz = sfxz;
    sfxa = SFXA_Create();
    if (sfxa == NULL) {
        SFXLIB_Error(NULL, NULL, "E202011: SfxAHn: can't create.");
        SFX_Destroy(sfx);
        return NULL;
    }
    sfx->sfxa = sfxa;
    sfx_libwork.hn_cnt++;
    return sfx;
}

/* The first handle that is not in use, or NULL when all are taken. */
static SFX_OBJ *sfx_SearchFreeHn(void) {
    SFX_OBJ *sfx;
    Sint32 i;

    sfx = sfx_libwork.hn;
    for (i = 0; i < sfx_libwork.max_hn; i++) {
        if (sfx->used == 0) {
            return sfx;
        }
        sfx++;
    }
    return NULL;
}

static void sfx_InitHn(SFX_OBJ *sfx, void *work, Sint32 wsize) {
    memset(sfx, 0, sizeof(SFX_OBJ));
    sfx->compo = SFX_COMPO_AUTO;
    sfx->outbuf_width = 0;
    sfx->outbuf_height = 0;
    sfx->zscale = 1;
    sfx->zoffset = 0;
    sfx->tblptn = 0;
    sfx->buf[0] = (Uint8 *)(((Uint32)work + 0x1F) & ~0x1F);
    sfx->buf[1] = sfx->buf[0] + SFX_BUF_SIZE;
    sfx->buf[2] = sfx->buf[1] + SFX_BUF_SIZE;
    sfx->buf[3] = sfx->buf[2] + SFX_BUF_SIZE;
    sfx->work = work;
    sfx->wsize = wsize;
    sfx->split_field = -1;
    sfx->bottom_up = 0;
    sfx->used = 1;
}

static Bool sfx_IsEnoughHnWorkSize(Sint32 wsize) {
    return wsize >= SFX_MIN_WORK_SIZE;
}

/* Releases the handle and its Z and alpha objects. SFX_Create also calls it when it fails to
 * create an object, so hn_cnt is then decremented although it was never incremented for that
 * handle (original behaviour). */
void SFX_Destroy(SFX_OBJ *sfx) {
    SFXZ_OBJ *sfxz;
    SFXA_OBJ *sfxa;

    if (sfx == NULL) {
        return;
    }
    sfxz = sfx->sfxz;
    sfxa = sfx->sfxa;
    sfx->used = 0;
    SFXZ_Destroy(sfxz);
    SFXA_Destroy(sfxa);
    sfx_libwork.hn_cnt--;
}

/* Counts the error and passes the message to the registered callback. */
void SFXLIB_Error(SFX_OBJ *sfx, SFX_SRCFRM *frm, const Char8 *msg) {
    SFX_ERRFN fn;
    void *obj;

    fn = sfx_libwork.errfn;
    obj = sfx_libwork.errobj;
    sfx_libwork.err_cnt++;
    if (fn != NULL) {
        fn(obj, msg);
    }
}

/* CCIR 601 range conversion switch. */
void SFX_SetCcirFx(Sint32 ccir_fx) {
    sfx_libwork.ccir_fx = ccir_fx;
}

Sint32 SFX_GetCcirFx(void) {
    return sfx_libwork.ccir_fx;
}

Sint32 SFX_GetForceSplitField(void) {
    return sfxcnv_forcesplit;
}
