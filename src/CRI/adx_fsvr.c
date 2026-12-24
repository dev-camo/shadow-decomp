/* CRI ADXT (adx_fsvr.c): the server that loads the files. */
#include "CRI/adx.h"
#include "CRI/adx_f.h"
#include "CRI/adx_stm.h"
#include "CRI/adx_t.h"

/* the part of ADXT_ExecFsSvr that is running */
Sint32 adxt_fssvr_enter_cnt = 0;

/* unused in this game; the name is inferred */
Sint32 adxt_fssvr_exec_cnt = 0;

static void adxt_ExecFsSvr(void);

void ADXT_ExecFsSvr(void) {
    ADXCRS_Enter();
    adxt_ExecFsSvr();
    ADXCRS_Leave();
}

/* Does nothing when a callback calls it. The PlayStation 2 release (SLUS-21261) has parts 2 and 8
 * as well, for its own file system. */
static void adxt_ExecFsSvr(void) {
    ADXCRS_Lock();
    if (adxt_fssvr_enter_cnt != 0) {
        ADXCRS_Unlock();
        return;
    }
    adxt_fssvr_enter_cnt = 1;
    ADXCRS_Unlock();
    adxt_fssvr_enter_cnt = 3;
    ADXSTM_ExecFsSvr();
    adxt_fssvr_enter_cnt = 4;
    ADXSTM_ExecServer();
    adxt_fssvr_enter_cnt = 5;
    ADXF_ExecServer();
    adxt_fssvr_enter_cnt = 6;
    ADXSTM_ExecServer();
    adxt_fssvr_enter_cnt = 7;
    ADXSTM_ExecFsSvr();
    adxt_fssvr_enter_cnt = 0;
}
