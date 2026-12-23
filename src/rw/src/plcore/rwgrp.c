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
    (RWPLUGINOFFSET(rwChunkGroupGlobals, lbl_805F15B4, lbl_805F15A0.globalsOffset)->var)

static RwFreeList lbl_805E2AF8; /* the chunk group free list */

static RwInt32 lbl_805EDEC8 = 16; /* entries per free list block */
static RwInt32 lbl_805EDECC = 1;  /* free list blocks to preallocate */

static RwModuleInfo lbl_805F15A0; /* the chunk group module */

void *fn_80482BC4(void *instance, RwInt32 offset, RwInt32 size) {
    lbl_805F15A0.globalsOffset = offset;
    RWCHUNKGROUPGLOBAL(freeList) =
        fn_8047FC04(rwCHUNKGROUPENTRYSIZE, lbl_805EDEC8, 4, lbl_805EDECC, &lbl_805E2AF8,
                    rwMEMHINTDUR_GLOBAL | rwID_CHUNKGROUPMODULE);
    if (RWCHUNKGROUPGLOBAL(freeList) == NULL) {
        return NULL;
    }
    lbl_805F15A0.numInstances++;
    return instance;
}

void *fn_80482C50(void *instance, RwInt32 offset, RwInt32 size) {
    if (RWCHUNKGROUPGLOBAL(freeList) != NULL) {
        fn_8047FCDC(RWCHUNKGROUPGLOBAL(freeList));
    }
    lbl_805F15A0.numInstances--;
    return instance;
}
