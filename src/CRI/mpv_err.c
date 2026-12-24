/* CRI MPV (mpv_err.c): the error callbacks and the last error code, for each handle and for the
 * library. The functions of MPV return the result of MPVERR_SetCode. */
#include <stddef.h>

#include "CRI/mpv.h"

MPVERR_INF mpverrinf;

static void mpverr_SetCodeSub(MPVERR_INF *errinf, Sint32 code);

/* Clears the library-wide error record. */
void MPVERR_Init(void) {
    MPVERR_InitErrInf(&mpverrinf);
}

/* Clears an error record. */
void MPVERR_InitErrInf(MPVERR_INF *inf) {
    inf->func = NULL;
    inf->obj = NULL;
    inf->code = 0;
    inf->errcnt = 0;
    inf->rcvcnt = 0;
}

/* Installs the handle's error callback (func(obj, code)). */
Sint32 MPV_SetErrFunc(MPV hn, void (*func)(void *obj, Sint32 code), void *obj) {
    MPV_OBJ *mpv = hn;

    if (MPVLIB_CheckHn(mpv) != 0) {
        return MPVERR_SetCode(NULL, 0xFF030203);
    }
    mpv->errinf.func = func;
    mpv->errinf.obj = obj;
    return 0;
}

/* Records `code` on the handle (or the library when mpv is NULL) and calls the error callback for a
 * nonzero code; returns the code. */
Sint32 MPVERR_SetCode(MPV_OBJ *mpv, Sint32 code) {
    if (mpv == NULL) {
        mpverr_SetCodeSub(&mpverrinf, code);
    } else {
        mpverr_SetCodeSub(&mpv->errinf, code);
    }
    return code;
}

static void mpverr_SetCodeSub(MPVERR_INF *errinf, Sint32 code) {
    errinf->code = code;
    if (code != 0) {
        if (errinf->func != NULL) {
            errinf->func(errinf->obj, code);
        }
    }
}
