/* CRI RNA, the sound output for the GameCube (rna_err.c): its error messages. ADXT_Init passes a
 * function that hands them on to those of the ADX library. */
#include <string.h>

#include "CRI/adx_rna.h"

void (*rnaerr_func)(void *obj, Char8 *msg) = NULL;
void *rnaerr_obj = NULL;
Char8 rnaerr_msg[256];

void RNAERR_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj) {
    rnaerr_func = func;
    rnaerr_obj = obj;
}

void RNAERR_CallErrFunc(Char8 *msg) {
    strncpy(rnaerr_msg, msg, sizeof(rnaerr_msg) - 1);
    if (rnaerr_func != NULL) {
        rnaerr_func(rnaerr_obj, rnaerr_msg);
    }
}
