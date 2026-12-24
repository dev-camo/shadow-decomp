/* CRI LSC (lsc_err.c): the error messages of the load scheduler. */
#include "CRI/lsc.h"
#include <stdarg.h>
#include <stdio.h>

LSC_ERRFN lsc_err_func = NULL;
void *lsc_err_obj = NULL;
Char8 lsc_err_msg[256];

void LSC_EntryErrFunc(LSC_ERRFN errfn, void *obj) {
    if (errfn == NULL) {
        lsc_err_func = NULL;
        lsc_err_obj = NULL;
    } else {
        lsc_err_func = errfn;
        lsc_err_obj = obj;
    }
}

void LSC_CallErrFunc(Char8 *fmt, ...) {
    va_list ap;

    va_start(ap, fmt);
    vsprintf(lsc_err_msg, fmt, ap);
    va_end(ap);
    if (lsc_err_func != NULL) {
        lsc_err_func(lsc_err_obj, lsc_err_msg);
    }
}
