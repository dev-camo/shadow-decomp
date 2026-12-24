/* CRI ADXT (adx_inis.c): starts and ends the library and has its servers called by the server
 * manager (svm.c).
 */
#include <string.h>

#include "CRI/adx.h"
#include "CRI/adx_f.h"
#include "CRI/adx_rna.h"
#include "CRI/adx_stm.h"
#include "CRI/adx_t.h"
#include "CRI/lsc.h"
#include "CRI/sj.h"
#include "CRI/svm.h"

const Char8 adxt_build[] =
    "\nADXT/GC Ver.9.44 Build:Feb 28 2005 15:48:49\n\0Append: MW2407 GC20Apr2004Patch2\n";

/* ADXT_Init calls without ADXT_Finish */
Sint32 adxt_init_cnt = 0;

/* unused in this game */
Sint32 adxt_svr_id = 0;

/* what the server manager calls the servers adxt_exec_main_thrd and, below, adxt_exec_fssvr */
Sint32 adxt_svr_main_id = 0;

/* ADXT_SetOutputMono */
Sint32 adxt_output_mono_flag = 0;

Sint32 adxt_svr_fs_id = 0;

/* number of refreshes of the screen */
Sint32 adxt_vsync_cnt = 0;

static const Char8 *cri_verstr_ptr;

ADX_TALK adxt_obj[ADXT_MAX_OBJ];

void adxini_rnaerr_cbfn(void *obj, Char8 *msg) {
    ADXERR_CallErrFunc1(msg);
}

void adxini_lscerr_cbfn(void *obj, Char8 *msg) {
    ADXERR_CallErrFunc1(msg);
}

static Sint32 adxt_exec_main_thrd(void *obj) {
    ADXT_ExecLscSvr();
    return 0;
}

Sint32 adxt_exec_tsvr(void *obj) {
    ADXT_ExecServer();
    return 0;
}

Sint32 adxt_exec_fssvr(void *obj) {
    ADXT_ExecFsSvr();
    return 0;
}

void ADXT_Init(void) {
    cri_verstr_ptr = adxt_build;
    if (adxt_init_cnt == 0) {
        ADXCRS_Init();
        ADXCRS_Lock();
        SJUNI_Init();
        SJRBF_Init();
        SJMEM_Init();
        ADXERR_Init();
        ADXSTM_Init();
        ADXSJD_Init();
        ADXF_Init();
        ADXRNA_Init();
        LSC_Init();
        SVM_Init();
        ADXRNA_EntryErrFunc(adxini_rnaerr_cbfn, NULL);
        LSC_EntryErrFunc(adxini_lscerr_cbfn, NULL);
        memset(adxt_obj, 0, sizeof(adxt_obj));
        SVM_SetCbSvrIdWithString(SVM_SVTYPE_VSYNC, 1, adxt_exec_tsvr, NULL, "adxt_exec_tsvr");
        adxt_svr_fs_id =
            SVM_SetCbSvrWithString(SVM_SVTYPE_FS, adxt_exec_fssvr, NULL, "adxt_exec_fssvr");
        adxt_svr_main_id = SVM_SetCbSvrWithString(SVM_SVTYPE_MAIN, adxt_exec_main_thrd, NULL,
                                                  "adxt_exec_main_thrd");
        adxt_vsync_cnt = 0;
        adxt_output_mono_flag = 0;
        ADXT_SetDefSvrFreq(ADXT_DEF_SVRFREQ);
        ADXCRS_Unlock();
    }
    adxt_init_cnt++;
}

void ADXT_Finish(void) {
    if (--adxt_init_cnt == 0) {
        ADXT_DestroyAll();
        ADXRNA_Finish();
        ADXF_Finish();
        ADXSTM_Finish();
        LSC_Finish();
        ADXCRS_Lock();
        SVM_DelCbSvr(SVM_SVTYPE_VSYNC, 1);
        SVM_DelCbSvr(SVM_SVTYPE_FS, adxt_svr_fs_id);
        SVM_DelCbSvr(SVM_SVTYPE_MAIN, adxt_svr_main_id);
        SVM_Finish();
        ADXSJD_Finish();
        ADXERR_Finish();
        SJMEM_Finish();
        SJRBF_Finish();
        SJUNI_Finish();
        ADXCRS_Unlock();
        ADXCRS_Finish();
    }
}
