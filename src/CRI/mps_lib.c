/* CRI MPS (mps_lib.c, MPS/GC Ver.1.924): the handles of the decoder for MPEG-1 system streams. */
#include <stddef.h>

#include "CRI/cri_xpt.h"
#include "CRI/mps.h"
#include "CRI/uty.h"

const Char8 MPSLIB_version_str[] =
    "\nCRI MPS/GC Ver.1.924 Build:Feb 28 2005 19:36:08\n\0Append: MW2407 GC20Apr2004Patch2\n";

MPSLIB_WORK *MPSLIB_libwork;
static const Char8 *cri_verstr_ptr;
static MPS mpslib_hn_last;

static Sint32 mpslib_InitLibWork(Sint32 num_hn, void *work);
static void mpslib_InitErr(MPS_ERRINF *errinf);
static void mpslib_SetErrSub(MPS_ERRINF *errinf, Sint32 code);
static void mpslib_SetErrFnSub(MPS_ERRINF *errinf, void (*func)(void *obj, Sint32 code), void *obj);
static MPS mpslib_SearchFreeHn(void);
static MPS mpslib_InitHn(MPS mps);
static void mpslib_InitPack(MPS_PACKHD *packhd);
static void mpslib_InitSys(MPS_SYSHD *syshd);
static void mpslib_InitPket(MPS_PKETHD *pkethd);

/* (PS2 0x195590) */
const Char8 *MPS_GetVersionStr(void) {
    return MPSLIB_version_str;
}

/* Starts the library with a work area for num_hn handles. Never returns on a machine with the other
 * byte order. */
Sint32 MPS_Init(Sint32 num_hn, void *work) {
    static const Uint32 test_wrok = 0x01020304;
    Sint32 ret;

    cri_verstr_ptr = MPS_GetVersionStr();
    if (*(const Uint8 *)&test_wrok != 1) {
        for (;;) {
            ((void (*)(void))-1)();
        }
    }
    ret = mpslib_InitLibWork(num_hn, work);
    if (ret != 0) {
        return ret;
    }
    MPSDEC_Init();
    MPSGET_Init();
    return 0;
}

/* (PS2 0x195618) */
static Sint32 mpslib_InitLibWork(Sint32 num_hn, void *work) {
    MPS mps;
    Sint32 i;

    MPSLIB_libwork = (MPSLIB_WORK *)work;
    UTY_MemsetDword(work, 0, (sizeof(MPSLIB_WORK) + (num_hn - 1) * sizeof(MPS_OBJ)) / 4);
    mpslib_InitErr(&MPSLIB_libwork->errinf);
    MPSLIB_libwork->num_hn = num_hn;
    mps = MPSLIB_libwork->hn;
    for (i = 0; i < num_hn; i++) {
        mps[i].used = MPS_HN_FREE;
    }
    return 0;
}

/* Destroys the handles that are in use. */
void MPS_Finish(void) {
    MPSLIB_WORK *lw;
    MPS mps;
    Sint32 i;
    Sint32 num;

    lw = MPSLIB_libwork;
    num = lw->num_hn;
    mps = lw->hn;
    for (i = 0; i < num; i++) {
        if (mps->used != MPS_HN_FREE) {
            MPS_Destroy(mps);
        }
        mps++;
    }
    MPSDEC_Finish();
    MPSGET_Finish();
}

/* (PS2 0x195720) */
static void mpslib_InitErr(MPS_ERRINF *errinf) {
    MPSLIB_InitErrInf(errinf);
}

/* (PS2 0x195738) */
void MPSLIB_InitErrInf(MPS_ERRINF *errinf) {
    errinf->func = NULL;
    errinf->obj = NULL;
    errinf->code = 0;
}

/* Notes an error of the handle, or of the library when mps is NULL, and calls the callback. Returns
 * the code. */
Sint32 MPSLIB_SetErr(MPS mps, Sint32 code) {
    if (mps == NULL) {
        mpslib_SetErrSub(&MPSLIB_libwork->errinf, code);
    } else {
        mpslib_SetErrSub(&mps->errinf, code);
    }
    return code;
}

/* (PS2 0x195798) */
static void mpslib_SetErrSub(MPS_ERRINF *errinf, Sint32 code) {
    errinf->code = code;
    if (code != 0 && errinf->func != NULL) {
        errinf->func(errinf->obj, code);
    }
}

/* Sets the error callback of a handle, or of the library when mps is NULL. */
Sint32 MPS_SetErrFn(MPS mps, void (*func)(void *obj, Sint32 code), void *obj) {
    if (mps == NULL) {
        mpslib_SetErrFnSub(&MPSLIB_libwork->errinf, func, obj);
    } else {
        if (MPSLIB_CheckHn(mps) != 0) {
            return MPSLIB_SetErr(NULL, 0xFF020101);
        }
        mpslib_SetErrFnSub(&mps->errinf, func, obj);
    }
    return 0;
}

static void mpslib_SetErrFnSub(MPS_ERRINF *errinf, void (*func)(void *obj, Sint32 code),
                               void *obj) {
    errinf->func = func;
    errinf->obj = obj;
}

/* Returns -1 for NULL and for a handle that is not in use. */
Sint32 MPSLIB_CheckHn(MPS mps) {
    mpslib_hn_last = mps;
    if (mps == NULL) {
        return -1;
    }
    if (mps->used == MPS_HN_FREE) {
        return -1;
    }
    return 0;
}

MPS MPS_Create(void) {
    MPS mps;

    mps = mpslib_SearchFreeHn();
    if (mps == NULL) {
        return NULL;
    }
    return mpslib_InitHn(mps);
}

/* (PS2 0x195978) */
static MPS mpslib_SearchFreeHn(void) {
    MPSLIB_WORK *lw;
    MPS mps;
    Sint32 i;

    lw = MPSLIB_libwork;
    mps = lw->hn;
    for (i = 0; i < lw->num_hn; i++) {
        if (mps->used == MPS_HN_FREE) {
            return mps;
        }
        mps++;
    }
    return NULL;
}

/* A new handle has no headers yet and decodes those of MPEG-1. (PS2 0x1959D0) */
static MPS mpslib_InitHn(MPS mps) {
    Sint32 i;

    UTY_MemsetDword(mps, 0, sizeof(MPS_OBJ) / 4);
    mps->used = MPS_HN_USED;
    mpslib_InitErr(&mps->errinf);
    mps->pketlen_field = 2;
    mpslib_InitPack(&mps->packhd);
    mpslib_InitSys(&mps->last_syshd);
    for (i = 0; i < 3; i++) {
        mpslib_InitSys(&mps->syshd[i]);
    }
    mpslib_InitPket(&mps->pkethd);
    mps->xd0 = 0;
    mps->dechd_func = MPSDEC_DecHdMpeg1;
    mps->xd8 = 0;
    mps->xdc = 0;
    mps->xe0 = 0;
    mps->sysfn = NULL;
    mps->sysobj = NULL;
    return mps;
}

/* -1 in the headers: none seen (PS2 0x195A70) */
static void mpslib_InitPack(MPS_PACKHD *packhd) {
    packhd->scr = -1;
    packhd->mpeg1 = -1;
    packhd->mux_rate = -1;
}

/* (PS2 0x195A88) */
static void mpslib_InitSys(MPS_SYSHD *syshd) {
    syshd->header_length = -1;
    syshd->rate_bound = -1;
    syshd->audio_bound = -1;
    syshd->video_bound = -1;
    syshd->fixed_flag = -1;
    syshd->CSPS_flag = -1;
    syshd->system_audio_lock_flag = -1;
    syshd->system_video_lock_flag = -1;
}

/* (PS2 0x195AB0) */
static void mpslib_InitPket(MPS_PKETHD *pkethd) {
    pkethd->pts = -1;
    pkethd->dts = -1;
    pkethd->stream_id = -1;
    pkethd->type = -1;
    pkethd->idx = -1;
    pkethd->packet_length = -1;
    pkethd->STD_buffer_size = -1;
    pkethd->datalen = -1;
}

Sint32 MPS_Destroy(MPS mps) {
    if (MPSLIB_CheckHn(mps) != 0) {
        return MPSLIB_SetErr(NULL, 0xFF020103);
    }
    mps->used = MPS_HN_FREE;
    return 0;
}
