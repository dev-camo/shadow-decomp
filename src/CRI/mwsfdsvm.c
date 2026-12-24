/* CRI Sofdec MW player (mwsfdsvm.c): enters the player's functions into the server manager (svm.c),
 * takes them out again, and hands the player's error messages to the server manager's callback. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "CRI/mwsfdsvm.h"
#include "CRI/svm.h"

/* ids of the registered servers */
static Sint32 mwg_vbin_fid;
static Sint32 mwg_vsync_fid;
static Sint32 mwg_idle_fid;
static Sint32 mwg_main_fid;

/* SVM init and cleared server ids. */
void MWSFSVM_Init(void) {
    SVM_Init();
    mwg_vbin_fid = 0;
    mwg_vsync_fid = 0;
    mwg_idle_fid = 0;
    mwg_main_fid = 0;
}

/* Shuts the SVM down. */
void MWSFSVM_Finish(void) {
    SVM_Finish();
}

/* Registers a server for the vertical blank interrupt. (PS2 0x1A3090) */
void MWSFSVM_EntryVint(Sint32 (*func)(void *obj), void *obj, const Char8 *name) {
    mwg_vbin_fid = SVM_SetCbSvrWithString(SVM_SVTYPE_VINT, func, obj, name);
}

/* Unregisters it. (PS2 0x1A30C8) */
void MWSFSVM_DeleteVint(void) {
    SVM_DelCbSvr(SVM_SVTYPE_VINT, mwg_vbin_fid);
}

/* Registers the vsync server in the fixed slot `id`. */
void MWSFSVM_EntryIdVfunc(Sint32 id, Sint32 (*func)(void *obj), void *obj, const Char8 *name) {
    SVM_SetCbSvrIdWithString(SVM_SVTYPE_VSYNC, id, func, obj, name);
    mwg_vsync_fid = id;
}

/* Unregisters the vsync-type server. */
void MWSFSVM_DeleteVfunc(void) {
    SVM_DelCbSvr(SVM_SVTYPE_VSYNC, mwg_vsync_fid);
}

/* Registers the idle-thread server (SVM mwidle type). */
void MWSFSVM_EntryIdleFunc(Sint32 (*func)(void *obj), void *obj, const Char8 *name) {
    mwg_idle_fid = SVM_SetCbSvrWithString(SVM_SVTYPE_MWIDLE, func, obj, name);
}

/* Unregisters the idle-type server. */
void MWSFSVM_DeleteIdleFunc(void) {
    SVM_DelCbSvr(SVM_SVTYPE_MWIDLE, mwg_idle_fid);
}

/* Registers the player's server as an SVM main server. */
void MWSFSVM_EntryMainFunc(Sint32 (*func)(void *obj), void *obj, const Char8 *name) {
    mwg_main_fid = SVM_SetCbSvrWithString(SVM_SVTYPE_MAIN, func, obj, name);
}

/* Unregisters the main-type server. */
void MWSFSVM_DeleteMainFunc(void) {
    SVM_DelCbSvr(SVM_SVTYPE_MAIN, mwg_main_fid);
}

/* Re-entry guard for the server flags. */
Sint32 MWSFSVM_TestAndSet(Sint32 *flag) {
    return SVM_TestAndSet(flag);
}

/* printf-style error of the MW player: formats into a 256-byte static and reports it to the server
 * manager. */
void MWSFSVM_Error(const Char8 *fmt, ...) {
    static Char8 errstr[256];
    va_list ap;

    memset(errstr, 0, sizeof(errstr));
    va_start(ap, fmt);
    vsprintf(errstr, fmt, ap);
    va_end(ap);
    mwl_callErrCb(errstr);
}

/* Waits for the idle-type server border (SVM mwidle type). */
void MWSFSVM_GotoIdleBorder(void) {
    SVM_GotoSvrBorder(SVM_SVTYPE_MWIDLE);
}

void mwl_callErrCb(const Char8 *msg) {
    SVM_CallErr1(msg);
}
