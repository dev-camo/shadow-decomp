/* CRI ADXT (adx_errs.c): the error messages of the library. */
#include <string.h>

#include "CRI/adx.h"
#include "CRI/svm.h"

void (*adxerr_func)(void *obj, Char8 *msg) = NULL;
void *adxerr_obj = NULL;
Char8 adxerr_msg[256];

void ADXERR_Init(void) {
    memset(adxerr_msg, 0, sizeof(adxerr_msg));
    adxerr_func = NULL;
    adxerr_obj = NULL;
}

void ADXERR_Finish(void) {
    memset(adxerr_msg, 0, sizeof(adxerr_msg));
    adxerr_func = NULL;
    adxerr_obj = NULL;
}

/* The only function that sets adxerr_func. Nothing in this game calls it, so the linker dropped it.
 * (PS2 0x138190) */
void ADXERR_EntryErrFunc(void (*func)(void *obj, Char8 *msg), void *obj) {
    adxerr_func = func;
    adxerr_obj = obj;
    SVM_SetCbErr(func, obj);
}

void ADXERR_CallErrFunc1(const Char8 *msg) {
    strncpy(adxerr_msg, msg, sizeof(adxerr_msg) - 1);
    if (adxerr_func != NULL) {
        adxerr_func(adxerr_obj, adxerr_msg);
    }
    SVM_CallErr(adxerr_msg);
}

void ADXERR_CallErrFunc2(const Char8 *msg1, const Char8 *msg2) {
    strncpy(adxerr_msg, msg1, sizeof(adxerr_msg) - 1);
    /* (sic) The limit is the size of the whole buffer, not what the first message leaves of it. */
    strncat(adxerr_msg, msg2, sizeof(adxerr_msg) - 1);
    if (adxerr_func != NULL) {
        adxerr_func(adxerr_obj, adxerr_msg);
    }
    SVM_CallErr(adxerr_msg);
}

/* Meant to write a number as text. (sic) str always ends up empty: the digits go to str instead of
 * buf, as numbers instead of characters, and then buf, which has nothing in it, is copied over them
 * in reverse order. (PS2 0x138280) */
void ADXERR_ItoA(Sint32 val, Char8 *str, Sint32 len) {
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

/* Two numbers with a space between them. (sic) The second one gets the space that is left in a
 * buffer of four characters, the size of a pointer, instead of len. */
void ADXERR_ItoA2(Sint32 val, Sint32 val2, Char8 *str, Sint32 len) {
    ADXERR_ItoA(val, str, len);
    strncat(str, " ", len - strlen(str) - 1);
    ADXERR_ItoA(val2, str + strlen(str), sizeof(str) - strlen(str));
}
