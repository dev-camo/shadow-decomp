/* CRI Sofdec MW player (mwsfdlib.c, MWSFD/GC Ver.3.50): starts and ends the library. mwPlyInitSfdFx
 * starts ADXT, the stream joints, the decoder with its drivers, the load scheduler and the
 * converter, and enters the player's functions into the server manager. The file also has the
 * library's work with the eight players, and the callback that turns the error codes of the decoder
 * into messages. */
#include <stdio.h>
#include <string.h>

#include "CRI/adx_t.h"
#include "CRI/lsc.h"
#include "CRI/mwsfd.h"
#include "CRI/mwsfdsvm.h"
#include "CRI/mwstm.h"
#include "CRI/sfd.h"
#include "CRI/sj.h"

#define MWSFD_MAX_ERRCODE 16

const Char8 mwsfd_ver_str[] = "\nMWSFD/GC Ver.3.50 Build:Feb 28 2005 19:36:03\n\0"
                              "Append: MW2407 GC20Apr2004Patch2\n";

/* driver table of the SFD core, in driver order (the unused slots are 0) */
static const SFTRN_TRIF_TBL mwsfd_trentry = {{
    &SFD_tr_in_mem,
    &SFD_tr_sd_mps,
    &SFD_tr_vd_mpv,
    &SFD_tr_vo_manu,
    &SFD_tr_ad_adxt,
    &SFD_tr_ao_auto_p,
    &SFD_tr_uo,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
    NULL,
}};

/* The start parameters of the decoder: the drivers, and the refresh rate in 1/1000 Hz (59.94 Hz),
 * which mwPlySfdInit replaces with the caller's. The cast is there because the member of the record
 * is not const. */
static const SFD_INIT_PRM mwsfd_initsfdpara = {(SFTRN_TRIF_TBL *)&mwsfd_trentry, 59940};

const Sint32 mwsfd_siz_mwplyhn = sizeof(MWPLY_OBJ);

Sint32 mwsfd_init_cnt = 0;
Sint32 mwsfd_init_flag = 0;
static const Char8 *cri_verstr_ptr;
MWSFD_LIBWORK mwsfd_libwork;
static Sint32 mwg_sfd_errcode[MWSFD_MAX_ERRCODE];
static Sint32 mwg_sfd_errcnt;
static Char8 mwg_sfd_errstr[0x100];
MWPLY mwsfd_err_mwsfdhn;
SFD mwsfd_err_sfdhn;

static void mwsflib_LscErrFunc(void *obj, Char8 *msg);
static void mwsflib_SetSvrFunc(void);
static void mwsflib_InitLibWork(MwsfdInitPrm *iprm);
static void mwsflib_SetDefCond(MwsfdInitPrm *iprm);
static Sint32 mwPlySfdInit(Sint32 vhz1000);
static Sint32 mwPlySfdFinish(void);

/* The library work: the initialisation parameters, the user's callbacks and the player handles.
 * (PS2 0x19D568) */
MWSFD_LIBWORK *MWSFLIB_GetLibWorkPtr(void) {
    return &mwsfd_libwork;
}

/* Passes an error message of the load scheduler on. (PS2 0x19D578) */
static void mwsflib_LscErrFunc(void *obj, Char8 *msg) {
    MWSFSVM_Error(msg);
}

/* Sets up the library, the first time with all modules below it. It changes a copy of the caller's
 * record; the older version in Sonic Heroes still changes the record itself. (PS2 0x19D590) */
void mwPlyInitSfdFx(MwsfdInitPrm *usr_iprm) {
    MwsfdInitPrm prm;
    MwsfdInitPrm *iprm;
    Sint32 err;

    if (usr_iprm == NULL) {
        MWSFSVM_Error("E1122611 mwPlyInitSfdFx: iprm is NULL.");
        return;
    }
    memset(&prm, 0, sizeof(prm));
    iprm = &prm;
    iprm->vhz = usr_iprm->vhz;
    iprm->disp_cycle = usr_iprm->disp_cycle;
    iprm->disp_latency = usr_iprm->disp_latency;
    iprm->dec_svr = usr_iprm->dec_svr;
    iprm->rsv[0] = usr_iprm->rsv[0];
    iprm->rsv[1] = usr_iprm->rsv[1];
    iprm->rsv[2] = usr_iprm->rsv[2];
    iprm->rsv[3] = usr_iprm->rsv[3];
    cri_verstr_ptr = mwsfd_ver_str;
    MWSFSVM_Init();
    iprm->disp_latency -= 2;
    if (iprm->disp_latency < 0) {
        iprm->disp_latency = 0;
    }
    if (mwsfd_init_cnt == 0) {
        ADXT_Init();
        SJRBF_Init();
        SJMEM_Init();
        SJUNI_Init();
        err = MWSTM_InitStatic();
        if (err != 0) {
            MWSFLIB_SetErrCode(-0x65);
            MWSFSVM_Error("E2005 mwPlyInitSfdFx: can't init GSC");
        }
        mwsflib_InitLibWork(iprm);
        mwg_vcnt = 0;
        err = mwPlySfdInit((Sint32)(iprm->vhz * 1000.0f + 0.5f));
        if (err != 0) {
            MWSFSVM_Error("ERR20010421A : mwPlyInitSfdFx");
        }
        mwsfd_init_flag = TRUE;
        mwsflib_SetDefCond(iprm);
        LSC_Init();
        LSC_EntryErrFunc(mwsflib_LscErrFunc, NULL);
        MWSFSFX_Init();
        mwsflib_SetSvrFunc();
    }
    mwsfd_init_cnt++;
}

/* Registers the player's servers with the SVM. (PS2 0x19D748) */
static void mwsflib_SetSvrFunc(void) {
    MWSFSVM_EntryIdVfunc(2, MWSFSVR_VsyncThrdProc, NULL, "MWSFSVR_VsyncThrdProc");
    MWSFSVM_EntryMainFunc(MWSFSVR_MainThrdProc, NULL, "MWSFSVR_MainThrdProc");
    MWSFSVM_EntryIdleFunc(MWSFSVR_IdleThrdProc, NULL, "MWSFSVR_IdleThrdProc");
}

/* Clears the library work and stores the initialisation parameters, or the defaults without any.
 * (PS2 0x19D7A8) */
static void mwsflib_InitLibWork(MwsfdInitPrm *iprm) {
    MWSFD_LIBWORK *lw = MWSFLIB_GetLibWorkPtr();
    MwsfdInitPrm *lprm;

    memset(lw, 0, sizeof(MWSFD_LIBWORK));
    MWSFSVR_SetMwsfdSvrFlg(FALSE);
    lw->vsync_flg = FALSE;
    lprm = &lw->iprm;
    if (iprm != NULL) {
        lprm->vhz = iprm->vhz;
        lprm->disp_cycle = iprm->disp_cycle;
        lprm->disp_latency = iprm->disp_latency;
        lprm->dec_svr = iprm->dec_svr;
    } else {
        lprm->vhz = 59.94f;
        lprm->disp_cycle = 1;
        lprm->disp_latency = 1;
        lprm->dec_svr = MWSFD_DEC_SVR_IDLE;
    }
    lw->use_picusr = TRUE;
    lw->pause_bdr = FALSE;
}

/* Whether the player keeps the user data of the pictures. (PS2 0x19D878) */
Sint32 MWSFD_GetUsePicUsr(void) {
    return MWSFLIB_GetLibWorkPtr()->use_picusr;
}

/* Whether a pause waits for the server border. (PS2 0x19D8C0) */
Sint32 MWSFD_GetPauseBdr(void) {
    return MWSFLIB_GetLibWorkPtr()->pause_bdr;
}

/* (PS2 0x19D8E0) */
static void mwsflib_SetDefCond(MwsfdInitPrm *iprm) {
    MWSFD_SetCond(NULL, SFD_COND_SVRFREQ, (Sint32)iprm->vhz);
    MWSFD_SetCond(NULL, SFD_COND_DEC_EMPTY_BPIC, 1);
}

/* Undoes mwPlyInitSfdFx, the last time with all modules: destroys the handles still in use, or
 * waits for the server border if there are none. (PS2 0x19D948) */
void mwPlyFinishSfdFx(void) {
    MWSFD_LIBWORK *lw = MWSFLIB_GetLibWorkPtr();
    MWPLY_OBJ *mwply;
    Sint32 i;
    Sint32 ndestroyed;

    mwsfd_init_cnt--;
    if (mwsfd_init_cnt == 0) {
        ndestroyed = 0;
        for (i = 0; i < MWSFD_MAX_HN; i++) {
            mwply = &lw->hn[i];
            if (mwply->used == TRUE) {
                mwPlyDestroy(mwply);
                ndestroyed++;
            }
        }
        if (ndestroyed == 0) {
            MWSFD_SetReqSvrBdrHn(NULL, TRUE);
            MWSFSVM_GotoIdleBorder();
            MWSFD_SetReqSvrBdrHn(NULL, FALSE);
        }
        MWSFSVM_DeleteVfunc();
        MWSFSVM_DeleteMainFunc();
        MWSFSVM_DeleteIdleFunc();
        MWSFSFX_Finish();
        LSC_Finish();
        mwPlySfdFinish();
        ADXT_Finish();
        MWSTM_FinishStatic();
        SJUNI_Finish();
        SJMEM_Finish();
        SJRBF_Finish();
        MWSFSVM_Finish();
    }
}

/* Stores the code of the last error and returns it. (PS2 0x19DA88) */
Sint32 MWSFLIB_SetErrCode(Sint32 code) {
    MWSFLIB_GetLibWorkPtr()->errcode = code;
    if (code == 0) {
        return 0;
    }
    return code;
}

/* Sets up the decoder core for the refresh rate in 1/1000 Hz. Returns 0 or an error code.
 * (PS2 0x19DAD8) */
static Sint32 mwPlySfdInit(Sint32 vhz1000) {
    SFD_INIT_PRM sfdprm = mwsfd_initsfdpara;
    Sint32 err;

    sfdprm.prm1 = vhz1000;
    if (SFD_IsVersionCompatible("1.958", sizeof(SFD_OBJ)) != TRUE) {
        MWSFSVM_Error("E011081 mwPlySfdInit: Not compatible SFD Version.");
        return -1;
    }
    err = SFD_Init(&sfdprm);
    if (err != 0) {
        return MWSFLIB_SetErrCode(-0x12D);
    }
    err = SFD_SetErrFn(NULL, MWSFLIB_SfdErrFunc, NULL);
    if (err != 0) {
        return MWSFLIB_SetErrCode(-0x12F);
    }
    return 0;
}

/* (PS2 0x19DB80) */
static Sint32 mwPlySfdFinish(void) {
    SFD_Finish();
    return 0;
}

/* The decoder's error callback: remembers the handles and the code (the first 15, then the latest
 * in the last slot) and reports a message for the code. (PS2 0x19DBA0) */
void MWSFLIB_SfdErrFunc(void *obj, Sint32 code) {
    MWPLY_OBJ *mwply = obj;
    SFD sfd;

    if (mwply != NULL) {
        sfd = mwPlyGetSfdHn(mwply);
        mwsfd_err_mwsfdhn = mwply;
        mwsfd_err_sfdhn = sfd;
    } else {
        mwsfd_err_mwsfdhn = NULL;
        mwsfd_err_sfdhn = NULL;
    }
    if (code != 0) {
        mwg_sfd_errcode[mwg_sfd_errcnt] = code;
        if (mwg_sfd_errcnt < MWSFD_MAX_ERRCODE - 1) {
            mwg_sfd_errcnt++;
        }
    }
    switch (code) {
    case -3:
    case -2:
        sprintf(mwg_sfd_errstr, "DATA ERROR(%08X)", code);
        break;
    case 0xFF000F17:
    case 0xFF000F18:
        sprintf(mwg_sfd_errstr,
                "SFD ERROR(%08X): 'max_width, max_height' of creation parameter is small. "
                "Increase this value.",
                code);
        break;
    case 0xFF000408:
    case 0xFF00040C:
    case 0xFF000F1C:
        sprintf(mwg_sfd_errstr,
                "SFD ERROR(%08X): Read buffer is small. Increase 'max_bps' of creation "
                "parameter.",
                code);
        break;
    case 0xFF000F15:
        sprintf(mwg_sfd_errstr,
                "SFD ERROR(%08X): Frame pool size is incorrect. Set positive integer to "
                "'nfrm_pool_wk' of creation parameter.",
                code);
        break;
    case 0xFF000C04:
        sprintf(mwg_sfd_errstr,
                "SFD ERROR(%08X): Number of ADXT handles exceeds its maximum number. MWPLY "
                "handle uses one ADXT handle(stereo) for MWSFD_FTYPE_SFD.",
                code);
        break;
    case 0xFF000F1F:
        sprintf(mwg_sfd_errstr,
                "SFD ERROR(%08X): mwPlyRelFrm() was called twice to the same frame ID.", code);
        break;
    default:
        sprintf(mwg_sfd_errstr, "SFD ERROR(%08X)", code);
        break;
    }
    MWSFSVM_Error(mwg_sfd_errstr);
}

/* The player of the last error, NULL when it had none. (PS2 0x19DE38) */
MWPLY MWSFD_GetErrMwplyHn(void) {
    return mwsfd_err_mwsfdhn;
}
