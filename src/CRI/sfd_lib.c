/* CRI Sofdec (sfd_lib.c, SFD/GC Ver.1.958): starts and ends the library, checks handles
 * (SFLIB_CheckHn) and has the errors: a function of the library returns the result of SFLIB_SetErr,
 * which keeps the first error code, changes the handle's state and calls the user's callback. */
#include <stddef.h>

#include "CRI/cri_xpt.h"
#include "CRI/sfd.h"
#include "CRI/svm.h"

const Char8 SFLIB_version_str[] =
    "\nCRI SFD/GC Ver.1.958 Build:Feb 28 2005 19:36:28\n\0Append: MW2407 GC20Apr2004Patch2\n";

SFLIB_WORK SFLIB_libwork;
static const Char8 *cri_verstr_ptr;
SFD sfd_hn_last;
Char8 *SFD_pts_error_msg;
Sint32 sflib_sizeof_sfdhn;

static Sint32 sflib_InitLibWork(SFD_INIT_PRM *prm);
static void sflib_InitResetPara(SFLIB_WORK *work);
static void sflib_InitErr(SFLIB_ERRINF *err);
static void sflib_SetErrSub(SFLIB_ERRINF *err, Sint32 code);
static void sflib_SetErrFnSub(SFLIB_ERRINF *err, void (*fn)(void *obj, Sint32 code), void *obj);
static void sflib_InitBaseLib(void);
static void sflib_FinishBaseLib(void);
static void sflib_InitSub(void);
static void sflib_FinishSub(void);
static void sflib_InitCs(void);
static void sflib_FinishCs(void);

/* Whether the caller was compiled with this version's header: the size of the handle's record has
 * to be the same. The version string is not looked at. (PS2 0x1A9A48) */
Bool SFD_IsVersionCompatible(const Char8 *version, Sint32 hnsize) {
    return hnsize == sizeof(SFD_OBJ);
}

Sint32 SFD_Init(SFD_INIT_PRM *prm) {
    Sint32 err;

    sflib_sizeof_sfdhn = sizeof(SFD_OBJ);
    cri_verstr_ptr = SFLIB_version_str;
    sflib_InitBaseLib();
    err = sflib_InitLibWork(prm);
    if (err != 0) {
        return err;
    }
    sflib_InitSub();
    sflib_InitCs();
    return 0;
}

static Sint32 sflib_InitLibWork(SFD_INIT_PRM *prm) {
    Sint32 err;
    Sint32 ret;
    Sint32 i;

    /* sic: one word less than the record has */
    UTY_MemsetDword(&SFLIB_libwork, 0, sizeof(SFLIB_libwork) / 4 - 1);
    MEM_Copy(&SFLIB_libwork, SFPLY_cond_dfl, sizeof(SFLIB_libwork.cond));
    SFLIB_libwork.prm = *prm;
    SFLIB_libwork.x198 = 0;
    sflib_InitErr(&SFLIB_libwork.err);
    SFTIM_Init(SFTIM_LIBWK, prm->prm1);
    SFBUF_Init(&SFLIB_libwork.buf);
    sflib_InitResetPara(&SFLIB_libwork);
    for (i = 0; i < SFD_HN_MAX; i++) {
        SFLIB_libwork.hn[i] = NULL;
    }
    err = SFTRN_Init(&SFLIB_libwork.trif, prm->trif_tbl);
    ret = 0;
    if (err != 0) {
        ret = err;
    }
    return ret;
}

static void sflib_InitResetPara(SFLIB_WORK *work) {
    SFLIB_RESETPARA *para = &work->resetpara;

    para->flg = 0;
    para->adxt = NULL;
}

Sint32 SFD_Finish(void) {
    SFD *hn;
    Sint32 err;
    Sint32 trnerr;
    Sint32 ret;
    Sint32 i;

    hn = SFLIB_libwork.hn;
    err = 0;
    for (i = 0; i < SFD_HN_MAX; i++) {
        if (hn[i] != NULL) {
            err = SFD_Destroy(hn[i]);
        }
    }
    SFTIM_Finish(SFTIM_LIBWK);
    SFBUF_Finish(&SFLIB_libwork.buf);
    trnerr = SFTRN_Finish(&SFLIB_libwork.trif);
    sflib_FinishCs();
    sflib_FinishSub();
    sflib_FinishBaseLib();
    if (trnerr != 0) {
        return trnerr;
    }
    ret = 0;
    if (err != 0) {
        ret = err;
    }
    return ret;
}

static void sflib_InitErr(SFLIB_ERRINF *err) {
    SFLIB_InitErrInf(err);
}

void SFLIB_InitErrInf(SFLIB_ERRINF *err) {
    err->fn = NULL;
    err->obj = NULL;
    err->code = 0;
    err->errcnt = 0;
    err->rcvcnt = 0;
}

/* Reports an error of a handle, or of the library when sfd is NULL, and returns the code. A handle
 * with an error has a negative state. */
Sint32 SFLIB_SetErr(SFD sfd, Sint32 code) {
    if (code == 0) {
        return 0;
    }
    if (sfd == NULL) {
        sflib_SetErrSub(&SFLIB_libwork.err, code);
    } else {
        sflib_SetErrSub(&sfd->err, code);
        if (sfd->stat > SFD_STAT_NONE) {
            sfd->stat = -sfd->stat;
        }
    }
    return code;
}

/* Only the first error is kept. */
static void sflib_SetErrSub(SFLIB_ERRINF *err, Sint32 code) {
    if (err->code == 0) {
        err->code = code;
    }
    if (code != 0 && err->fn != NULL) {
        err->fn(err->obj, code);
    }
}

/* sfd is NULL for errors that belong to no handle. */
Sint32 SFD_SetErrFn(SFD sfd, void (*fn)(void *obj, Sint32 code), void *obj) {
    if (sfd == NULL) {
        sflib_SetErrFnSub(&SFLIB_libwork.err, fn, obj);
    } else {
        if (SFLIB_CheckHn(sfd) != 0) {
            return SFLIB_SetErr(NULL, 0xFF000101);
        }
        sflib_SetErrFnSub(&sfd->err, fn, obj);
    }
    return 0;
}

static void sflib_SetErrFnSub(SFLIB_ERRINF *err, void (*fn)(void *obj, Sint32 code), void *obj) {
    err->fn = fn;
    err->obj = obj;
}

/* 0 when the handle exists. The clock of the time stabiliser (sfd_tmr.c) uses sfd_hn_last. */
Sint32 SFLIB_CheckHn(SFD sfd) {
    if (sfd == NULL) {
        return -1;
    }
    if (sfd->stat == SFD_STAT_NONE) {
        return -1;
    }
    sfd_hn_last = sfd;
    return 0;
}

static void sflib_InitBaseLib(void) {
    SJRBF_Init();
}

static void sflib_FinishBaseLib(void) {
    SJRBF_Finish();
}

static void sflib_InitSub(void) {
    SFPLY_Init();
    SFHDS_Init();
}

static void sflib_FinishSub(void) {
    SFHDS_Finish();
}

static void sflib_InitCs(void) {}

static void sflib_FinishCs(void) {}

void SFLIB_LockCs(Sint32 *cs) {
    SVM_Lock();
}

void SFLIB_UnlockCs(Sint32 *cs) {
    SVM_Unlock();
}
