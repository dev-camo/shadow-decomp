/* CRI SVM (svm.c, SVM/GC Ver.1.58): runs the functions that the other parts of the library
 * register, up to six for each type of server, and has the lock and the error callback that all of
 * them use. */
#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "CRI/svm.h"
#include "layout_check.h"

#define SVM_MAX_SVTYPE 8
#define SVM_MAX_SVR_FUNC 6
#define SVM_ERR_MSG_LEN 128

/* What the lock is taken for. The library has further types (up to 5, and 1000), but this game has
 * only the functions for this one. The name is inferred. */
#define SVM_LOCK_TYPE_DEFAULT 1

typedef struct {
    Sint32 (*func)(void *obj); /* 0x00 */
    void *obj;                 /* 0x04 */
    const Char8 *name;         /* 0x08 */
} SvmSvrFunc;

CHECK_SIZEOF(SvmSvrFunc, 0xC);

typedef struct {
    void (*func)(void *obj); /* 0x00 */
    void *obj;               /* 0x04 */
} SvmVoidFunc;

CHECK_SIZEOF(SvmVoidFunc, 0x8);

typedef struct {
    void (*func)(void *obj, Char8 *msg); /* 0x00 */
    void *obj;                           /* 0x04 */
} SvmErrFunc;

CHECK_SIZEOF(SvmErrFunc, 0x8);

/* Version string, kept by its pointer in .rodata. */
const Char8 *const svm_build = "\nSVM/GC Ver.1.58 Build:Feb 28 2005 15:48:25\n";

/* volatile: SVM_Finish and svm_unlock load the new value again before they test it, in the
 * PlayStation 2 release (0x159B40 and 0x158E98) as well. */
volatile Sint32 svm_init_level = 0;
volatile Sint32 svm_lock_level = 0;
volatile Sint32 svm_locking_type = 0;

Sint32 svm_exec_cnt[SVM_MAX_SVTYPE];
Sint32 svm_svr_exec_flag[SVM_MAX_SVTYPE];
static SvmSvrFunc svm_svr_ftbl[SVM_MAX_SVTYPE][SVM_MAX_SVR_FUNC];
static SvmVoidFunc svm_goto_border_func[SVM_MAX_SVTYPE];
static SvmVoidFunc svm_lock_func;
static SvmVoidFunc svm_unlock_func;
static SvmErrFunc svm_err_func;
Char8 svmerr_msg[SVM_ERR_MSG_LEN];
static Sint32 (*svm_tas_fptr)(Sint32 *flag);
static SvmVoidFunc svm_pre_waitv_func;
static SvmVoidFunc svm_post_waitv_func;

static Sint32 svm_SetCbSvr(Sint32 svtype, Sint32 (*func)(void *obj), void *obj, const Char8 *name);
static void svm_DelCbSvr(Sint32 svtype, Sint32 id);
static void svm_SetCbSvrId(Sint32 svtype, Sint32 id, Sint32 (*func)(void *obj), void *obj,
                           const Char8 *name);

/* Takes the lock and notes, at the first level, what it is taken for. */
void svm_lock(Sint32 type) {
    if (svm_lock_func.func != NULL) {
        svm_lock_func.func(svm_lock_func.obj);
        if (svm_lock_level == 0) {
            svm_locking_type = type;
        }
        svm_lock_level++;
    }
}

/* Releases the lock. The last level has to name the same type as the first. */
void svm_unlock(Sint32 type) {
    if (svm_unlock_func.func != NULL) {
        svm_lock_level--;
        if (svm_lock_level == 0) {
            if (svm_locking_type != type) {
                SVM_CallErr(
                    "2103102:SVM:svm_unlock:lock type miss match.(type org=%d, type now=%d)",
                    svm_locking_type, type);
            }
            svm_locking_type = 0;
        }
        svm_unlock_func.func(svm_unlock_func.obj);
    }
}

void SVM_Lock(void) {
    svm_lock(SVM_LOCK_TYPE_DEFAULT);
}

void SVM_Unlock(void) {
    svm_unlock(SVM_LOCK_TYPE_DEFAULT);
}

/* Reports an error; the arguments are those of printf. */
void SVM_CallErr(const Char8 *fmt, ...) {
    va_list ap;

    memset(svmerr_msg, 0, sizeof(svmerr_msg));
    va_start(ap, fmt);
    vsprintf(svmerr_msg, fmt, ap);
    va_end(ap);
    if (svm_err_func.func != NULL) {
        svm_err_func.func(svm_err_func.obj, svmerr_msg);
    }
}

/* Reports a fixed message, cut to the length of the buffer. */
void SVM_CallErr1(const Char8 *msg) {
    strncpy(svmerr_msg, msg, SVM_ERR_MSG_LEN - 1);
    if (svm_err_func.func != NULL) {
        svm_err_func.func(svm_err_func.obj, svmerr_msg);
    }
}

/* The same function as ADXERR_ItoA (adx_errs.c), with the same mistakes: str always ends up empty.
 * Nothing in this game calls it or SVM_ItoA2, so the linker dropped both. (PS2 0x1591C0) */
void SVM_ItoA(Sint32 val, Char8 *str, Sint32 len) {
    static Char8 buf[32];
    Sint32 i;
    Sint32 n;
    Sint32 l;

    for (i = 0; i < 32; i++) {
        str[i] = val % 10;
        val /= 10;
        if (val == 0) {
            str[i] = '\0';
            break;
        }
    }
    l = strlen(buf);
    n = len - 1;
    if (l < n) {
        n = l;
    }
    for (i = 0; i < n; i++) {
        str[i] = buf[n - 1 - i];
    }
    str[i] = '\0';
}

/* Two numbers with a space between them. The size given for the second one is that of the pointer,
 * not that of the buffer. (PS2 0x1592D0) */
void SVM_ItoA2(Sint32 val, Sint32 val2, Char8 *str, Sint32 len) {
    SVM_ItoA(val, str, len);
    strncat(str, " ", len - strlen(str) - 1);
    SVM_ItoA(val2, str + strlen(str), sizeof(str) - strlen(str));
}

/* Registers a function for a type of server in the first free place. Returns its number, which
 * SVM_DelCbSvr takes, or -1. */
Sint32 SVM_SetCbSvrWithString(Sint32 svtype, Sint32 (*func)(void *obj), void *obj,
                              const Char8 *name) {
    Sint32 id;

    SVM_Lock();
    id = svm_SetCbSvr(svtype, func, obj, name);
    SVM_Unlock();
    return id;
}

static Sint32 svm_SetCbSvr(Sint32 svtype, Sint32 (*func)(void *obj), void *obj, const Char8 *name) {
    SvmSvrFunc *p;
    Sint32 i;

    if (svtype < 0 || svtype >= SVM_MAX_SVTYPE) {
        /* (sic) the message names SVM_SetCbSvrId */
        SVM_CallErr1("1071205:SVM_SetCbSvrId:illegal svtype");
        return -1;
    }
    p = svm_svr_ftbl[svtype];
    for (i = 0; i < SVM_MAX_SVR_FUNC; i++) {
        if (p->func == NULL) {
            p->func = func;
            p->obj = obj;
            if (name != NULL) {
                p->name = name;
            } else {
                p->name = "Unknown";
            }
            break;
        }
        p++;
    }
    if (i == SVM_MAX_SVR_FUNC) {
        SVM_CallErr1("1051001:SVM_SetCbSvr:too many server function");
        return -1;
    }
    return i;
}

/* Removes a function again. */
void SVM_DelCbSvr(Sint32 svtype, Sint32 id) {
    SVM_Lock();
    svm_DelCbSvr(svtype, id);
    SVM_Unlock();
}

static void svm_DelCbSvr(Sint32 svtype, Sint32 id) {
    if (id < 0 || id >= SVM_MAX_SVR_FUNC) {
        SVM_CallErr1("1051002:SVM_DelCbSvr:illegal id");
        return;
    }
    if (svtype < 0 || svtype >= SVM_MAX_SVTYPE) {
        /* (sic) the message names SVM_SetCbSvrId */
        SVM_CallErr1("1071206:SVM_SetCbSvrId:illegal svtype");
        return;
    }
    svm_svr_ftbl[svtype][id].func = NULL;
    svm_svr_ftbl[svtype][id].obj = NULL;
    svm_svr_ftbl[svtype][id].name = NULL;
}

/* Registers a function in a place that the caller chooses. */
void SVM_SetCbSvrIdWithString(Sint32 svtype, Sint32 id, Sint32 (*func)(void *obj), void *obj,
                              const Char8 *name) {
    SVM_Lock();
    svm_SetCbSvrId(svtype, id, func, obj, name);
    SVM_Unlock();
}

static void svm_SetCbSvrId(Sint32 svtype, Sint32 id, Sint32 (*func)(void *obj), void *obj,
                           const Char8 *name) {
    SvmSvrFunc *p;

    if (id < 0 || id >= SVM_MAX_SVR_FUNC) {
        SVM_CallErr1("1071201:SVM_SetCbSvrId:illegal id");
        return;
    }
    if (svtype < 0 || svtype >= SVM_MAX_SVTYPE) {
        SVM_CallErr1("1071202:SVM_SetCbSvrId:illegal svtype");
        return;
    }
    p = &svm_svr_ftbl[svtype][id];
    if (p->func != NULL) {
        SVM_CallErr1("2100801:SVM_SetCbSvrId:over write callback function.");
    }
    p->func = func;
    p->obj = obj;
    if (name != NULL) {
        p->name = name;
    } else {
        p->name = "Unknown";
    }
}

/* Sets the function that SVM_GotoSvrBorder calls for a type of server. */
void SVM_SetCbBdr(Sint32 svtype, void (*func)(void *obj), void *obj) {
    SVM_Lock();
    svm_goto_border_func[svtype].func = func;
    svm_goto_border_func[svtype].obj = obj;
    SVM_Unlock();
}

void SVM_GotoSvrBorder(Sint32 svtype) {
    if (svm_goto_border_func[svtype].func != NULL) {
        svm_goto_border_func[svtype].func(svm_goto_border_func[svtype].obj);
    }
}

/* Only ADXERR_EntryErrFunc calls this function, and nothing calls that one, so the linker dropped
 * both. (PS2 0x1597A0) */
void SVM_SetCbErr(void (*func)(void *obj, Char8 *msg), void *obj) {
    SVM_Lock();
    svm_err_func.func = func;
    svm_err_func.obj = obj;
    SVM_Unlock();
}

void SVM_SetCbLock(void (*func)(void *obj), void *obj) {
    svm_lock_func.func = func;
    svm_lock_func.obj = obj;
}

void SVM_SetCbUnlock(void (*func)(void *obj), void *obj) {
    svm_unlock_func.func = func;
    svm_unlock_func.obj = obj;
}

/* Runs the functions of a type of server and returns their results combined. */
Sint32 SVM_ExecSvrFunc(Sint32 svtype) {
    SvmSvrFunc *p;
    Sint32 (*func)(void *obj);
    void *obj;
    Sint32 i;
    Sint32 ret;

    ret = 0;
    p = svm_svr_ftbl[svtype];
    for (i = 0; i < SVM_MAX_SVR_FUNC; i++) {
        func = p->func;
        obj = p->obj;
        if (func != NULL) {
            svm_svr_exec_flag[svtype] = 1;
            ret |= func(obj);
            svm_svr_exec_flag[svtype] = 0;
        }
        p++;
    }
    svm_exec_cnt[svtype]++;
    return ret;
}

/* Runs one of them. Nothing in this game calls this function, so the linker dropped it, but its two
 * messages are still there. (PS2 0x1598D8) */
Sint32 SVM_ExecSvrFuncId(Sint32 svtype, Sint32 id) {
    SvmSvrFunc *p;
    Sint32 ret = 0;

    if (id < 0 || id >= SVM_MAX_SVR_FUNC) {
        SVM_CallErr1("1071301:SVM_ExecSvrFuncId:illegal id");
        return 0;
    }
    if (svtype < 0 || svtype >= SVM_MAX_SVTYPE) {
        SVM_CallErr1("1071302:SVM_ExecSvrFuncId:illegal svtype");
        return 0;
    }
    p = &svm_svr_ftbl[svtype][id];
    if (p->func != NULL) {
        ret = p->func(p->obj);
    }
    return ret;
}

Sint32 SVM_ExecSvrVsync(void) {
    return SVM_ExecSvrFunc(SVM_SVTYPE_VSYNC);
}

Sint32 SVM_ExecSvrFs(void) {
    return SVM_ExecSvrFunc(SVM_SVTYPE_FS);
}

Sint32 SVM_ExecSvrMain(void) {
    return SVM_ExecSvrFunc(SVM_SVTYPE_MAIN);
}

Sint32 SVM_ExecSvrMwIdle(void) {
    return SVM_ExecSvrFunc(SVM_SVTYPE_MWIDLE);
}

void svm_reset_variable(void) {
    Sint32 i;
    Sint32 *p;

    memset(svm_svr_exec_flag, 0, sizeof(svm_svr_exec_flag));
    memset(&svm_lock_func, 0, sizeof(svm_lock_func));
    memset(&svm_unlock_func, 0, sizeof(svm_unlock_func));
    memset(&svm_pre_waitv_func, 0, sizeof(svm_pre_waitv_func));
    memset(&svm_post_waitv_func, 0, sizeof(svm_post_waitv_func));
    /* only six of the eight counters: the original has the number of functions here, not that of
     * types */
    p = svm_exec_cnt;
    for (i = 0; i < SVM_MAX_SVR_FUNC; i++) {
        *p++ = 0;
    }
    svm_tas_fptr = NULL;
}

void SVM_Init(void) {
    if (svm_init_level == 0) {
        svm_reset_variable();
    }
    svm_init_level++;
}

void SVM_Finish(void) {
    svm_init_level--;
    if (svm_init_level == 0) {
        svm_reset_variable();
        memset(&svm_err_func, 0, sizeof(svm_err_func));
    }
}

/* Sets *flag to 1. Returns whether it was not set before. */
Sint32 SVM_TestAndSet(Sint32 *flag) {
    Sint32 ret;
    Sint32 old;

    if (svm_tas_fptr != NULL) {
        ret = svm_tas_fptr(flag);
    } else {
        SVM_Lock();
        old = *flag;
        *flag = 1;
        ret = (old != 1);
        SVM_Unlock();
    }
    return ret;
}
