/* RenderWare free lists, which allocate fixed size entries in blocks, and the engine's memory
 * functions. */
#include "rw/rwcore.h"
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include <stdlib.h>

#define rwMEMHINTDUR_MASK 0xFF0000

/* free list flags (inferred) */
#define rwFREELISTFLAG_STATIC 0x1     /* the free list is not allocated by its creator */
#define rwFREELISTFLAG_FREEBLOCKS 0x2 /* blocks are freed when their last entry is */

/* The alignment of entries when a free list is created with none */
#define rwFREELISTDEFAULTALIGNMENT 32

/* The free list of free lists: its entries per block and alignment */
#define rwFREELISTFREELISTENTRIES 16
#define rwFREELISTFREELISTALIGNMENT 32

/* value rounded up to a multiple of alignment, which is a power of two */
#define rwFREELISTALIGN(value, alignment) (((value) + ((alignment) - 1)) & ~((alignment) - 1))

/* Round a byte pointer down, keeping the mask as wide as the address. */
#define rwFREELISTALIGNDOWN(ptr, alignment)                                                        \
    ((RwUInt8 *)((uintptr_t)(ptr) & ~((uintptr_t)(alignment) - 1)))

/* A block's bitmap follows its link */
#define rwFREELISTBLOCKBITMAP(block) ((RwUInt8 *)(block) + sizeof(RwLLLink))

/* The free list a link in the list of all free lists belongs to */
#define FREELISTFROMLINK(link) ((RwFreeList *)((RwUInt8 *)(link) - offsetof(RwFreeList, link)))

static RwFreeList _masterFreeList;

static RwBool FreeListsEnabled = TRUE; /* whether free lists preallocate blocks */

static RwLinkList _freeListList;       /* all free lists */
static RwFreeList *_masterFreeListPtr; /* the free list of free lists, while it is open */
static RwBool _freeListModuleOpen;     /* whether free lists are open */

void _rwFreeListEnable(RwBool enabled) {
    FreeListsEnabled = enabled;
}

/* Opens free lists: the list of them and the free list of free lists, which is not in that list */
static RwBool _rwFreeListModuleOpen(void) {
    rwLinkListInitialize(&_freeListList);
    _freeListModuleOpen = TRUE;
    _masterFreeListPtr = RwFreeListCreateAndPreallocateSpace(
        sizeof(RwFreeList), rwFREELISTFREELISTENTRIES, rwFREELISTFREELISTALIGNMENT, 0,
        &_masterFreeList, rwMEMHINTDUR_GLOBAL);
    if (_masterFreeListPtr == NULL) {
        _freeListModuleOpen = FALSE;
        return FALSE;
    }
    rwLinkListRemoveLLLink(&_masterFreeListPtr->link);
    return TRUE;
}

/* Destroys all free lists, then the free list of free lists */
static void _rwFreeListModuleClose(void) {
    RwFreeList *freeList;
    RwLLLink *link = _freeListList.link.next;
    RwLLLink *lastLink = &_freeListList.link;

    while (link != lastLink) {
        freeList = FREELISTFROMLINK(link);
        RwFreeListDestroy(freeList);
        link = _freeListList.link.next;
        lastLink = &_freeListList.link;
    }
    RwFreeListDestroy(_masterFreeListPtr);
    _masterFreeListPtr = NULL;
    _freeListModuleOpen = FALSE;
}

static void _RwFreeListFree(RwFreeList *freeList);

/* Creates a free list, or initializes freeList when it is not NULL, with blocks
 * blocks */
static RwFreeList *FreeListCreate(RwUInt32 entrySize, RwUInt32 entriesPerBlock, RwUInt32 alignment,
                                  RwUInt32 blocks, RwFreeList *freeList, RwUInt32 hint) {
    RwUInt32 alignedBlockSize;
    RwUInt32 heapSize;

    if (!FreeListsEnabled) {
        blocks = 0;
    }
    if (alignment == 0) {
        alignment = rwFREELISTDEFAULTALIGNMENT;
    } else if (sizeof(void *) > 4 && alignment == 4) {
        /* Many lists request four bytes for entries that contain pointers. A short bitmap
         * can leave the first entry aligned to just four bytes. */
        alignment = sizeof(void *);
    }

    if (freeList == NULL) {
        if (_masterFreeListPtr != NULL) {
            freeList = RwFreeListAlloc(_masterFreeListPtr, hint & rwMEMHINTDUR_MASK);
        } else {
            freeList = RwMalloc(sizeof(RwFreeList), hint & rwMEMHINTDUR_MASK);
        }
        if (freeList == NULL) {
            return NULL;
        }
        freeList->flags = rwFREELISTFLAG_FREEBLOCKS;
    } else {
        freeList->flags = rwFREELISTFLAG_STATIC | rwFREELISTFLAG_FREEBLOCKS;
    }

    alignedBlockSize = rwFREELISTALIGN(entrySize, alignment);
    /* a bit per entry, in whole bytes */
    heapSize = rwFREELISTALIGN(entriesPerBlock, 8);
    heapSize >>= 3;
    freeList->entrySize = alignedBlockSize;
    freeList->entriesPerBlock = entriesPerBlock;
    freeList->alignment = alignment;
    freeList->heapSize = heapSize;
    rwLinkListInitialize(&freeList->blockList);

    while (blocks != 0) {
        void *block = RwMalloc(
            sizeof(RwLLLink) + heapSize + entriesPerBlock * alignedBlockSize + alignment - 1, hint);
        RwLLLink *link;

        if (block == NULL) {
            _RwFreeListFree(freeList);
            return NULL;
        }
        link = (RwLLLink *)block;
        link->prev = NULL;
        link->next = NULL;
        rwLinkListAddLLLink(&freeList->blockList, link);
        memset(rwFREELISTBLOCKBITMAP(link), 0, heapSize);
        blocks--;
    }

    rwLinkListAddLLLink(&_freeListList, &freeList->link);
    return freeList;
}

RwFreeList *RwFreeListCreate(RwInt32 entrySize, RwInt32 entriesPerBlock, RwInt32 alignment,
                             RwUInt32 hint) {
    return FreeListCreate(entrySize, entriesPerBlock, alignment, 1, NULL, hint);
}

RwFreeList *RwFreeListCreateAndPreallocateSpace(RwInt32 entrySize, RwInt32 entriesPerBlock,
                                                RwInt32 alignment, RwInt32 numBlocksToPreallocate,
                                                RwFreeList *inPlaceSpaceForFreeListStruct,
                                                RwUInt32 hint) {
    return FreeListCreate(entrySize, entriesPerBlock, alignment, numBlocksToPreallocate,
                          inPlaceSpaceForFreeListStruct, hint);
}

/* Frees a free list's blocks, and the free list unless it is static */
static void _RwFreeListFree(RwFreeList *freeList) {
    RwLLLink *link = freeList->blockList.link.next;
    RwLLLink *lastLink = &freeList->blockList.link;

    while (link != lastLink) {
        rwLinkListRemoveLLLink(link);
        RwFree(link);
        link = freeList->blockList.link.next;
        lastLink = &freeList->blockList.link;
    }

    if (!(freeList->flags & rwFREELISTFLAG_STATIC)) {
        if (_masterFreeListPtr == freeList || _masterFreeListPtr == NULL) {
            RwFree(freeList);
        } else {
            RwFreeListFree(_masterFreeListPtr, freeList);
        }
    }
}

RwBool RwFreeListDestroy(RwFreeList *freeList) {
    rwLinkListRemoveLLLink(&freeList->link);
    _RwFreeListFree(freeList);
    return TRUE;
}

void *_rwFreeListAllocReal(RwFreeList *freeList, RwUInt32 hint) {
    RwUInt8 heapElement;
    RwUInt8 mask;
    void *freeEntry = NULL;
    RwUInt32 i;
    RwUInt32 j;
    RwUInt32 heapEntries;
    RwUInt8 *heap;
    RwLLLink *link;
    RwLLLink *lastLink;
    RwUInt32 checkEntries;

    heapEntries = freeList->heapSize;
    link = freeList->blockList.link.next;
    lastLink = &freeList->blockList.link;

    /* The first entry not in use */
    while (link != lastLink && freeEntry == NULL) {
        heap = rwFREELISTBLOCKBITMAP(link);
        checkEntries = freeList->entriesPerBlock;

        for (i = 0; i < heapEntries; i++) {
            heapElement = heap[i];

            if (heapElement != 0xFF) {
                j = 0;
                while (j < 8 && checkEntries > 0) {
                    mask = 0x80 >> j;
                    if ((heapElement & mask) == 0) {
                        RwUInt8 *aligned;
                        void *dataBlock;

                        heap[i] = heap[i] | mask;
                        aligned =
                            rwFREELISTBLOCKBITMAP(link) + heapEntries + freeList->alignment - 1;
                        aligned = rwFREELISTALIGNDOWN(aligned, freeList->alignment);
                        dataBlock = aligned;
                        freeEntry = (RwUInt8 *)dataBlock + ((i << 3) + j) * freeList->entrySize;
                        break;
                    }
                    j++;
                    checkEntries--;
                }
            } else {
                checkEntries -= 8;
            }
            if (freeEntry != NULL) {
                break;
            }
        }
        link = link->next;
    }

    /* Otherwise a new block */
    if (freeEntry == NULL) {
        RwLLLink *link =
            RwMalloc(sizeof(RwLLLink) + heapEntries +
                         freeList->entriesPerBlock * freeList->entrySize + freeList->alignment - 1,
                     hint);
        RwUInt8 *aligned;

        if (link == NULL) {
            return NULL;
        }
        memset(rwFREELISTBLOCKBITMAP(link), 0, heapEntries);
        rwLinkListAddLLLink(&freeList->blockList, link);
        *rwFREELISTBLOCKBITMAP(link) = 0x80;
        aligned = rwFREELISTBLOCKBITMAP(link) + heapEntries + freeList->alignment - 1;
        aligned = rwFREELISTALIGNDOWN(aligned, freeList->alignment);
        freeEntry = aligned;
    }
    return freeEntry;
}

/* Whether no entry of a block is in use */
static RwBool FreeListBlockIsEmpty(RwUInt8 *heap, RwUInt32 heapEntries) {
    RwUInt32 i;
    RwUInt32 sum = 0;

    for (i = 0; i < heapEntries; i++) {
        sum += heap[i];
    }
    return sum == 0;
}

RwFreeList *_rwFreeListFreeReal(RwFreeList *freeList, void *entry) {
    RwUInt32 heapEntries;
    void *dataBlock;
    RwLLLink *link;
    RwLLLink *lastLink;
    RwUInt8 *heap;
    RwUInt32 entryIndex;
    RwUInt32 heapElement;
    RwUInt8 mask;

    heapEntries = freeList->heapSize;
    link = freeList->blockList.link.next;
    lastLink = &freeList->blockList.link;

    while (link != lastLink) {
        /* The entries start here before alignment; the index below is taken from this address */
        dataBlock = rwFREELISTBLOCKBITMAP(link) + heapEntries;

        /* The entry can belong to another block. Compare addresses across allocations. */
        if ((uintptr_t)entry >= (uintptr_t)dataBlock &&
            (uintptr_t)entry <=
                (uintptr_t)dataBlock + freeList->entriesPerBlock * freeList->entrySize) {
            entryIndex = ((RwUInt8 *)entry - (RwUInt8 *)dataBlock) / freeList->entrySize;
            heapElement = entryIndex >> 3;
            mask = (RwUInt8)(0x80 >> (entryIndex - (heapElement << 3)));
            heap = rwFREELISTBLOCKBITMAP(link);
            heap[heapElement] &= (RwUInt8)~mask;

            if (freeList->flags & rwFREELISTFLAG_FREEBLOCKS) {
                if (FreeListBlockIsEmpty(heap, heapEntries)) {
                    rwLinkListRemoveLLLink(link);
                    RwFree(link);
                }
            }
            return freeList;
        }
        link = link->next;
    }
    return NULL;
}

/* Calls fpCallBack on each entry in use */
RwFreeList *RwFreeListForAllUsed(RwFreeList *freeList, void (*fpCallBack)(void *mem, void *data),
                                 void *pData) {
    RwUInt32 heapEntries;
    RwLLLink *link;
    RwLLLink *lastLink;
    RwLLLink *nextLink;

    heapEntries = freeList->heapSize;
    link = freeList->blockList.link.next;
    lastLink = &freeList->blockList.link;

    while (link != lastLink) {
        RwUInt8 *heap;
        RwUInt8 *heapCopy;
        RwUInt32 heapElement;
        RwUInt8 mask;
        RwUInt32 i;

        heap = rwFREELISTBLOCKBITMAP(link);

        /* The callback may free entries, so a copy of the bitmap is walked */
        heapCopy = RwMalloc(heapEntries, rwMEMHINTDUR_FUNCTION);
        if (heapCopy == NULL) {
            return NULL;
        }
        memcpy(heapCopy, heap, heapEntries);
        nextLink = link->next;

        for (i = 0; i < heapEntries; i++) {
            heapElement = heapCopy[i];
            if (heapElement != 0) {
                RwUInt32 j;

                for (j = 0; j < 8; j++) {
                    mask = (RwUInt8)(0x80 >> j);
                    if ((heapElement & mask) != 0) {
                        RwUInt8 *aligned;
                        RwUInt8 *entry;

                        aligned =
                            rwFREELISTBLOCKBITMAP(link) + heapEntries + freeList->alignment - 1;
                        aligned = rwFREELISTALIGNDOWN(aligned, freeList->alignment);
                        entry = aligned + ((i << 3) + j) * freeList->entrySize;
                        fpCallBack(entry, pData);
                    }
                }
            }
        }
        RwFree(heapCopy);
        link = nextLink;
    }
    return freeList;
}

static void *HMalloc(size_t size, RwUInt32 hint) {
    return malloc(size);
}

static void *HRealloc(void *mem, size_t newSize, RwUInt32 hint) {
    return realloc(mem, newSize);
}

static void *HCalloc(size_t numObj, size_t sizeObj, RwUInt32 hint) {
    return calloc(numObj, sizeObj);
}

/* Opens free lists and sets the engine's memory functions */
RwBool _rwMemoryOpen(const RwMemoryFunctions *memFuncs) {
    if (!_rwFreeListModuleOpen()) {
        return FALSE;
    }

    if (memFuncs != NULL) {
        RwEngineInstance->memoryFuncs = *memFuncs;
    } else {
        RwEngineInstance->memoryFuncs.rwmalloc = HMalloc;
        RwEngineInstance->memoryFuncs.rwfree = free;
        RwEngineInstance->memoryFuncs.rwrealloc = HRealloc;
        RwEngineInstance->memoryFuncs.rwcalloc = HCalloc;
    }
    return TRUE;
}

/* Closes free lists */
void _rwMemoryClose(void) {
    _rwFreeListModuleClose();
}

RwMemoryFunctions *RwOsGetMemoryInterface(void) {
    return &RwEngineInstance->memoryFuncs;
}
