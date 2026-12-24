/* CRI Sofdec MW player server-manager glue (mwsfdsvm.c): registers the player's servers with the
 * SVM (main, idle and vsync types), removes them again, and routes the player's error messages
 * (MWSFSVM_Error) to the SVM error callback.
 *
 * Names and structure follow the RE4 GameCube decompilation of the same file. This version has an
 * extra name argument on every registration and an unregistration function for each server type and
 * for the SVM itself. The names of these four functions are from an unstripped PS2 binary of Sonic
 * Heroes. That game has an older version of this file with these functions in the same order.
 */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "CRI/mwsfdsvm.h"
#include "CRI/svm.h"

/* ids of the registered servers */
Sint32 mwg_main_fid;
Sint32 mwg_idle_fid;
Sint32 mwg_vsync_fid;
Sint32 mwg_vbin_fid;

/* Waits for the idle-type server border (SVM mwidle type). */
void MWSFSVM_GotoIdleBorder(void) {
    SVM_GotoSvrBorder(SVM_SVTYPE_MWIDLE);
}

/* printf-style error of the MW player: formats into a 256-byte static and reports it through
 * SVM_CallErr1. */
void MWSFSVM_Error(const Char8 *fmt, ...) {
    static Char8 errstr[256];
    va_list ap;

    memset(errstr, 0, sizeof(errstr));
    va_start(ap, fmt);
    vsprintf(errstr, fmt, ap);
    va_end(ap);
    SVM_CallErr1(errstr);
}

/* Re-entry guard for the server flags. */
Sint32 MWSFSVM_TestAndSet(Sint32 *flag) {
    return SVM_TestAndSet(flag);
}

/* Unregisters the main-type server. */
void MWSFSVM_DeleteMainFunc(void) {
    SVM_DelCbSvr(SVM_SVTYPE_MAIN, mwg_main_fid);
}

/* Registers the player's server as an SVM main server. */
void MWSFSVM_EntryMainFunc(Sint32 (*func)(void *obj), void *obj, const Char8 *name) {
    mwg_main_fid = SVM_SetCbSvrWithString(SVM_SVTYPE_MAIN, func, obj, name);
}

/* Unregisters the idle-type server. */
void MWSFSVM_DeleteIdleFunc(void) {
    SVM_DelCbSvr(SVM_SVTYPE_MWIDLE, mwg_idle_fid);
}

/* Registers the idle-thread server (SVM mwidle type). */
void MWSFSVM_EntryIdleFunc(Sint32 (*func)(void *obj), void *obj, const Char8 *name) {
    mwg_idle_fid = SVM_SetCbSvrWithString(SVM_SVTYPE_MWIDLE, func, obj, name);
}

/* Unregisters the vsync-type server. */
void MWSFSVM_DeleteVfunc(void) {
    SVM_DelCbSvr(SVM_SVTYPE_VSYNC, mwg_vsync_fid);
}

/* Registers the vsync server in the fixed slot `id`. */
void MWSFSVM_EntryIdVfunc(Sint32 id, Sint32 (*func)(void *obj), void *obj, const Char8 *name) {
    SVM_SetCbSvrIdWithString(SVM_SVTYPE_VSYNC, id, func, obj, name);
    mwg_vsync_fid = id;
}

/* Shuts the SVM down. */
void MWSFSVM_Finish(void) {
    SVM_Finish();
}

/* SVM init and cleared server ids. */
void MWSFSVM_Init(void) {
    SVM_Init();
    mwg_vbin_fid = 0;
    mwg_vsync_fid = 0;
    mwg_idle_fid = 0;
    mwg_main_fid = 0;
}
