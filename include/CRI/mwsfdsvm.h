#ifndef CRI_MWSFDSVM_H
#define CRI_MWSFDSVM_H

/* CRI Sofdec MW player server-manager glue (mwsfdsvm.c). */
#include "CRI/cri_xpt.h"

#ifdef __cplusplus
extern "C" {
#endif

void MWSFSVM_Init(void);
void MWSFSVM_Finish(void);
void MWSFSVM_EntryVint(Sint32 (*func)(void *obj), void *obj, const Char8 *name);
void MWSFSVM_DeleteVint(void);
void MWSFSVM_EntryIdVfunc(Sint32 id, Sint32 (*func)(void *obj), void *obj, const Char8 *name);
void MWSFSVM_DeleteVfunc(void);
void MWSFSVM_EntryIdleFunc(Sint32 (*func)(void *obj), void *obj, const Char8 *name);
void MWSFSVM_DeleteIdleFunc(void);
void MWSFSVM_EntryMainFunc(Sint32 (*func)(void *obj), void *obj, const Char8 *name);
void MWSFSVM_DeleteMainFunc(void);
Sint32 MWSFSVM_TestAndSet(Sint32 *flag);
void MWSFSVM_Error(const Char8 *fmt, ...);
void MWSFSVM_GotoIdleBorder(void);
void mwl_callErrCb(const Char8 *msg);

#ifdef __cplusplus
}
#endif

#endif
