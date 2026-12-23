/* RenderWare 2D object free list management. */
#include "rw/rt2d.h"

static RwFreeList _rt2dObjectFreeList;            /* the free list of 0x100-byte objects */
static RwInt32 _rt2dObjectFreeListBlockSize = 32; /* entries per block of the 0x100-byte objects */
/* blocks to preallocate of the 0x100-byte objects */
static RwInt32 _rt2dObjectFreeListPreallocBlocks = 1;

void _rt2dObjectClose(void) {
    RwFreeListDestroy(Rt2dGlobals.field_0x16C);
    Rt2dGlobals.field_0x16C = NULL;
}

RwBool _rt2dObjectOpen(void) {
    Rt2dGlobals.field_0x16C = RwFreeListCreateAndPreallocateSpace(
        0x100, _rt2dObjectFreeListBlockSize, 16, _rt2dObjectFreeListPreallocBlocks,
        &_rt2dObjectFreeList, rwMEMHINTDUR_GLOBAL | rwID_2DOBJECT);
    return TRUE;
}
