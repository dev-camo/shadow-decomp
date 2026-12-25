/* RenderWare errors: the pending error kept in the engine globals, setting and taking it, and
 * forming error codes. */
#include "rw/rwcore.h"
#include <stdarg.h>
#include "layout_check.h"

/* The engine globals of the error module */
typedef struct rwErrorGlobals {
    /* 0x0 */ RwError errEr; /* the pending error */
} rwErrorGlobals;
CHECK_SIZEOF(rwErrorGlobals, 0x8);

#define RWERRORGLOBAL(var)                                                                         \
    (RWPLUGINOFFSET(rwErrorGlobals, RwEngineInstance, errorModule.globalsOffset)->var)

static RwModuleInfo errorModule;

/* Opens the error module with its globals at offset, with no error pending */
void *_rwErrorOpen(void *object, RwInt32 offset, RwInt32 size) {
    errorModule.globalsOffset = offset;
    errorModule.numInstances++;
    RWERRORGLOBAL(errEr.pluginID) = 0;
    RWERRORGLOBAL(errEr.errorCode) = E_RW_NOERROR;
    return object;
}

void *_rwErrorClose(void *object, RwInt32 offset, RwInt32 size) {
    errorModule.numInstances--;
    return object;
}

/* Sets the pending error, unless one is pending already; core errors (with the top bit of their
 * code set) are kept without a plugin */
RwError *RwErrorSet(const RwError *code) {
    if (RWERRORGLOBAL(errEr.pluginID) == 0 && RWERRORGLOBAL(errEr.errorCode) == E_RW_NOERROR) {
        if (code->errorCode & 0x80000000) {
            RWERRORGLOBAL(errEr.pluginID) = 0;
        } else {
            RWERRORGLOBAL(errEr.pluginID) = code->pluginID;
        }
        RWERRORGLOBAL(errEr.errorCode) = code->errorCode;
    }
    return (RwError *)code;
}

/* Takes the pending error, leaving none pending */
RwError *RwErrorGet(RwError *code) {
    *code = RWERRORGLOBAL(errEr);
    RWERRORGLOBAL(errEr.pluginID) = 0;
    RWERRORGLOBAL(errEr.errorCode) = E_RW_NOERROR;
    return code;
}

/* Forms an error code; the arguments after it describe the error and are not kept */
RwInt32 _rwerror(RwInt32 code, ...) {
    va_list ap;

    va_start(ap, code);
    va_end(ap);
    return code;
}
