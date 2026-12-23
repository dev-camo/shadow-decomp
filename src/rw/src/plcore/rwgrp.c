/* RenderWare chunk groups: the module, whose only code creates and destroys its free list. */
#include "rw/rwcore.h"
#include "layout_check.h"

/* The size of the entries of the chunk group free list: room for a 32-character group name and its
 * terminator (inferred). Nothing in the game allocates from the list. */
#define rwCHUNKGROUPENTRYSIZE 0x21

/* The engine globals of the chunk group module */
typedef struct rwChunkGroupGlobals {
    /* 0x0 */ RwFreeList *freeList;
} rwChunkGroupGlobals;
CHECK_SIZEOF(rwChunkGroupGlobals, 0x4);

#define RWCHUNKGROUPGLOBAL(var)                                                                    \
    (RWPLUGINOFFSET(rwChunkGroupGlobals, RwEngineInstance, chunkGroupModule.globalsOffset)->var)

static RwFreeList _rwChunkGroupFList; /* the chunk group free list */

static RwInt32 _rwChunkGroupFListBlockSize = 16;     /* entries per free list block */
static RwInt32 _rwChunkGroupFListPreallocBlocks = 1; /* free list blocks to preallocate */

static RwModuleInfo chunkGroupModule;

void *_rwChunkGroupOpen(void *instance, RwInt32 offset, RwInt32 size) {
    chunkGroupModule.globalsOffset = offset;
    RWCHUNKGROUPGLOBAL(freeList) = RwFreeListCreateAndPreallocateSpace(
        rwCHUNKGROUPENTRYSIZE, _rwChunkGroupFListBlockSize, 4, _rwChunkGroupFListPreallocBlocks,
        &_rwChunkGroupFList, rwMEMHINTDUR_GLOBAL | rwID_CHUNKGROUPMODULE);
    if (RWCHUNKGROUPGLOBAL(freeList) == NULL) {
        return NULL;
    }
    chunkGroupModule.numInstances++;
    return instance;
}

void *_rwChunkGroupClose(void *instance, RwInt32 offset, RwInt32 size) {
    if (RWCHUNKGROUPGLOBAL(freeList) != NULL) {
        RwFreeListDestroy(RWCHUNKGROUPGLOBAL(freeList));
    }
    chunkGroupModule.numInstances--;
    return instance;
}
