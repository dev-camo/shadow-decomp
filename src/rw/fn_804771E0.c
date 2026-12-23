/* RenderWare 2D object free list management. The original file name is unknown. */
#include "rw/rt2d.h"

static RwFreeList lbl_805E26D0;   /* the free list of 0x100-byte objects */
static RwInt32 lbl_805EDE58 = 32; /* entries per block of the 0x100-byte objects */
static RwInt32 lbl_805EDE5C = 1;  /* blocks to preallocate of the 0x100-byte objects */

void fn_804771E0(void) {
    fn_8047FCDC(lbl_805E1950.field_0x16C);
    lbl_805E1950.field_0x16C = NULL;
}

RwBool fn_8047721C(void) {
    lbl_805E1950.field_0x16C = fn_8047FC04(0x100, lbl_805EDE58, 16, lbl_805EDE5C, &lbl_805E26D0,
                                           rwMEMHINTDUR_GLOBAL | rwID_2DOBJECT);
    return TRUE;
}
