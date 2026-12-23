/* RenderWare 2D plugin free list management. The original file name is unknown. */
#include "rw/rt2d.h"

static RwFreeList lbl_805E26F8;   /* the free list of 8-byte objects */
static RwFreeList lbl_805E271C;   /* the free list of 0x14-byte objects */
static RwInt32 lbl_805EDE60 = 32; /* entries per block of the 0x14-byte objects */
static RwInt32 lbl_805EDE64 = 1;  /* blocks to preallocate of the 0x14-byte objects */
static RwInt32 lbl_805EDE68 = 32; /* entries per block of the 8-byte objects */
static RwInt32 lbl_805EDE6C = 1;  /* blocks to preallocate of the 8-byte objects */

void fn_8047726C(void) {
    fn_8047FCDC(lbl_805E1950.field_0x174);
    fn_8047FCDC(lbl_805E1950.field_0x178);
    lbl_805E1950.field_0x174 = NULL;
    lbl_805E1950.field_0x178 = NULL;
}

RwBool fn_804772C4(void) {
    lbl_805E1950.field_0x174 = fn_8047FC04(8, lbl_805EDE68, 4, lbl_805EDE6C, &lbl_805E26F8,
                                           rwMEMHINTDUR_GLOBAL | rwID_2DPLUGIN);
    lbl_805E1950.field_0x178 = fn_8047FC04(0x14, lbl_805EDE60, 4, lbl_805EDE64, &lbl_805E271C,
                                           rwMEMHINTDUR_GLOBAL | rwID_2DPLUGIN);
    return TRUE;
}
