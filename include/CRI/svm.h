#ifndef CRI_SVM_H
#define CRI_SVM_H

/* CRI SVM, the server manager (svm.c). */
#include "CRI/cri_xpt.h"

/* Types of servers. The names follow those of the functions that run them (SVM_ExecSvrVsync and so
 * on); the library has such functions for 1 (UsrVsync), 3 (Uhigh) and 7 (UsrIdle) as well. */
#define SVM_SVTYPE_VINT 0
#define SVM_SVTYPE_VSYNC 2
#define SVM_SVTYPE_FS 4
#define SVM_SVTYPE_MAIN 5
#define SVM_SVTYPE_MWIDLE 6

#ifdef __cplusplus
extern "C" {
#endif

void SVM_Lock(void);
void SVM_Unlock(void);
void SVM_Init(void);
void SVM_Finish(void);
Sint32 SVM_TestAndSet(Sint32 *flag);

void SVM_CallErr(const Char8 *fmt, ...);
void SVM_CallErr1(const Char8 *msg);
void SVM_ItoA(Sint32 val, Char8 *str, Sint32 len);
void SVM_ItoA2(Sint32 val, Sint32 val2, Char8 *str, Sint32 len);

Sint32 SVM_SetCbSvrWithString(Sint32 svtype, Sint32 (*func)(void *obj), void *obj,
                              const Char8 *name);
void SVM_DelCbSvr(Sint32 svtype, Sint32 id);
void SVM_SetCbSvrIdWithString(Sint32 svtype, Sint32 id, Sint32 (*func)(void *obj), void *obj,
                              const Char8 *name);
void SVM_SetCbBdr(Sint32 svtype, void (*func)(void *obj), void *obj);
void SVM_GotoSvrBorder(Sint32 svtype);
void SVM_SetCbErr(void (*func)(void *obj, Char8 *msg), void *obj);
void SVM_SetCbLock(void (*func)(void *obj), void *obj);
void SVM_SetCbUnlock(void (*func)(void *obj), void *obj);
Sint32 SVM_ExecSvrFunc(Sint32 svtype);
Sint32 SVM_ExecSvrFuncId(Sint32 svtype, Sint32 id);

Sint32 SVM_ExecSvrVsync(void);
Sint32 SVM_ExecSvrFs(void);
Sint32 SVM_ExecSvrMain(void);
Sint32 SVM_ExecSvrMwIdle(void);

#ifdef __cplusplus
}
#endif

#endif
