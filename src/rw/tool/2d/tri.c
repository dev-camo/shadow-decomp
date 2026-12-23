/* RenderWare 2D plugin free list management. */
#include "rw/rt2d.h"

static RwFreeList _rt2dTriVertFreeList;            /* the free list of 8-byte objects */
static RwFreeList _rt2dTriPolyFreeList;            /* the free list of 0x14-byte objects */
static RwInt32 _rt2dTriPolyFreeListBlockSize = 32; /* entries per block of the 0x14-byte objects */
/* blocks to preallocate of the 0x14-byte objects */
static RwInt32 _rt2dTriPolyFreeListPreallocBlocks = 1;
static RwInt32 _rt2dTriVertFreeListBlockSize = 32; /* entries per block of the 8-byte objects */
/* blocks to preallocate of the 8-byte objects */
static RwInt32 _rt2dTriVertFreeListPreallocBlocks = 1;

void _rt2dTriangulateClose(void) {
    RwFreeListDestroy(Rt2dGlobals.field_0x174);
    RwFreeListDestroy(Rt2dGlobals.field_0x178);
    Rt2dGlobals.field_0x174 = NULL;
    Rt2dGlobals.field_0x178 = NULL;
}

RwBool _rt2dTriangulateOpen(void) {
    Rt2dGlobals.field_0x174 = RwFreeListCreateAndPreallocateSpace(
        8, _rt2dTriVertFreeListBlockSize, 4, _rt2dTriVertFreeListPreallocBlocks,
        &_rt2dTriVertFreeList, rwMEMHINTDUR_GLOBAL | rwID_2DPLUGIN);
    Rt2dGlobals.field_0x178 = RwFreeListCreateAndPreallocateSpace(
        0x14, _rt2dTriPolyFreeListBlockSize, 4, _rt2dTriPolyFreeListPreallocBlocks,
        &_rt2dTriPolyFreeList, rwMEMHINTDUR_GLOBAL | rwID_2DPLUGIN);
    return TRUE;
}
