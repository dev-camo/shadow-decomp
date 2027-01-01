#ifndef _VA_LIST_STRUCT_H_
#define _VA_LIST_STRUCT_H_
#include "layout_check.h"

#ifdef __cplusplus
extern "C" {
#endif

#ifdef PLATFORM_PS2
/* The address of the next argument. The arguments behind the last named one lie in slots of 8
 * bytes, first those from the registers, which the function saves, then those from the stack. */
typedef char *__va_list;
#else
/* The PowerPC EABI variable argument record, shared by the C library facade (stdarg.h) and MSL
 * (va_list), and the runtime function that fetches the next argument (Runtime/Src/__va_arg.c). */
typedef struct __va_list_struct {
    char gpr; /* general registers used */
    char fpr; /* floating-point registers used */
    char reserved[2];
    char *input_arg_area; /* the arguments passed on the stack */
    char *reg_save_area;  /* the argument registers saved by the callee */
} _va_list_struct;
CHECK_SIZEOF(_va_list_struct, 0xC);

typedef _va_list_struct __va_list[1];

/* type is the argument's class from _var_arg_typeof */
void *__va_arg(_va_list_struct *list, int type);
#endif

#ifdef __cplusplus
}
#endif

#endif
