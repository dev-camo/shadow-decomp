/* RenderWare pipeline library: the pipeline heap, a scratch heap for packet data that is reset
 * before each pipeline execution. Its memory comes in superblocks; each superblock holds a chain
 * of blocks, every block starting with a header, and the free blocks are listed in a table that
 * grows as needed. */
#include "rw/rwcore.h"

/* The free block table grows by this many entries */
#define rxHEAPFREEBLOCKGROWTH 32

/* The smallest heap, and the smallest superblock */
#define rxHEAPMINSIZE 0x400
#define rxHEAPMINSUPERBLOCKSIZE 0x80

/* Block data is aligned to this, and superblocks to rxHEAPSUPERBLOCKALIGNMENT */
#define rxHEAPALIGNMENT 32
#define rxHEAPSUPERBLOCKALIGNMENT 128

/* Takes a new entry from the heap's free block table, growing the table when it is full; NULL if
 * it cannot grow */
static inline rxHeapFreeBlock *HeapFreeBlocksNewEntry(RxHeap *heap) {
    rxHeapFreeBlock *freeBlocks = heap->freeBlocks;
    RwUInt32 entriesUsed = heap->entriesUsed;

    if (heap->entriesAlloced <= entriesUsed) {
        RwUInt32 entriesAlloced = heap->entriesAlloced + rxHEAPFREEBLOCKGROWTH;

        heap->entriesAlloced = entriesAlloced;
        freeBlocks = RwRealloc(freeBlocks, entriesAlloced * sizeof(rxHeapFreeBlock),
                               rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_EVENT | rwID_PIPEMODULE);
        if (freeBlocks == NULL) {
            RWERRORCORE((E_RW_NOMEM, heap->entriesAlloced * sizeof(rxHeapFreeBlock)));
            heap->entriesAlloced -= rxHEAPFREEBLOCKGROWTH;
        } else {
            /* the table moved: point each free block at its entry again */
            if (freeBlocks != heap->freeBlocks) {
                rxHeapFreeBlock *iter;

                if (entriesUsed != 0) {
                    iter = freeBlocks;
                    do {
                        iter->ptr->freeEntry = iter;
                        iter++;
                    } while (--entriesUsed != 0);
                }
            }
            heap->freeBlocks = freeBlocks;
        }
    }

    if (freeBlocks != NULL) {
        freeBlocks += heap->entriesUsed++;
    }
    return freeBlocks;
}

/* Makes a superblock one free block between an empty header at its start and one at its end,
 * and chains it after the previous superblock's end header */
static inline RwBool HeapSuperBlockReset(RxHeap *superBlock,
                                         rxHeapSuperBlockDescriptor *attach2SuperBlock,
                                         rxHeapSuperBlockDescriptor *heap) {
    rxHeapFreeBlock *freeEntry = HeapFreeBlocksNewEntry(superBlock);

    if (freeEntry != NULL) {
        rxHeapBlockHeader *blockHdrBeg = attach2SuperBlock->start;
        rxHeapBlockHeader *blockHdrPrincipal = blockHdrBeg + 1;
        rxHeapBlockHeader *blockHdrEnd =
            (rxHeapBlockHeader *)((RwUInt8 *)blockHdrBeg + attach2SuperBlock->size -
                                  sizeof(rxHeapBlockHeader));

        blockHdrBeg->prev = NULL;
        blockHdrBeg->next = NULL;
        blockHdrBeg->size = 0;
        blockHdrBeg->freeEntry = NULL;
        *blockHdrEnd = *blockHdrBeg;

        blockHdrBeg->next = blockHdrPrincipal;
        blockHdrPrincipal->prev = blockHdrBeg;
        blockHdrPrincipal->next = blockHdrEnd;
        blockHdrEnd->prev = blockHdrPrincipal;
        blockHdrPrincipal->size = (RwUInt8 *)blockHdrEnd - (RwUInt8 *)(blockHdrPrincipal + 1);
        blockHdrPrincipal->freeEntry = freeEntry;
        freeEntry->ptr = blockHdrPrincipal;
        freeEntry->size = blockHdrPrincipal->size;

        if (heap != NULL) {
            rxHeapBlockHeader *blockHdrAttach2 =
                (rxHeapBlockHeader *)((RwUInt8 *)heap->start + heap->size -
                                      sizeof(rxHeapBlockHeader));

            blockHdrAttach2->next = blockHdrBeg;
            blockHdrBeg->prev = blockHdrAttach2;
        }
        return TRUE;
    }
    return FALSE;
}

/* Frees a block, merging it with free neighbours */
void RxHeapFree(RxHeap *heap, void *block) {
    rxHeapBlockHeader *blockHdr = (rxHeapBlockHeader *)block - 1;
    RwBool mergeBack = blockHdr->prev != NULL && blockHdr->prev->freeEntry != NULL;
    RwBool mergeFwd = blockHdr->next != NULL && blockHdr->next->freeEntry != NULL;

    if (mergeBack) {
        if (mergeFwd) {
            /* the three become the previous block: drop the next block's table entry by moving
             * the last entry into its place */
            rxHeapFreeBlock *lastEntry = &heap->freeBlocks[heap->entriesUsed - 1];
            rxHeapFreeBlock *nextEntry = blockHdr->next->freeEntry;

            if (lastEntry != nextEntry) {
                *nextEntry = heap->freeBlocks[heap->entriesUsed - 1];
                nextEntry->ptr->freeEntry = nextEntry;
            }
            heap->entriesUsed--;

            blockHdr->prev->size +=
                blockHdr->size + blockHdr->next->size + 2 * sizeof(rxHeapBlockHeader);
            blockHdr->prev->freeEntry->size = blockHdr->prev->size;
            blockHdr->prev->next = blockHdr->next->next;
            if (blockHdr->next->next != NULL) {
                blockHdr->next->next->prev = blockHdr->prev;
            }
        } else {
            blockHdr->prev->size += blockHdr->size + sizeof(rxHeapBlockHeader);
            blockHdr->prev->freeEntry->size = blockHdr->prev->size;
            blockHdr->prev->next = blockHdr->next;
            if (blockHdr->next != NULL) {
                blockHdr->next->prev = blockHdr->prev;
            }
        }
    } else if (mergeFwd) {
        blockHdr->size += blockHdr->next->size + sizeof(rxHeapBlockHeader);
        blockHdr->freeEntry = blockHdr->next->freeEntry;
        blockHdr->next->freeEntry->ptr = blockHdr;
        blockHdr->next->freeEntry->size = blockHdr->size;
        blockHdr->next = blockHdr->next->next;
        if (blockHdr->next != NULL) {
            blockHdr->next->prev = blockHdr;
        }
    } else {
        rxHeapFreeBlock *freeEntry = HeapFreeBlocksNewEntry(heap);

        if (freeEntry != NULL) {
            freeEntry->ptr = blockHdr;
            freeEntry->size = blockHdr->size;
            blockHdr->freeEntry = freeEntry;
        }
    }
}

/* Frees every block of a heap: each superblock becomes one free block again, the ones after the
 * first in their list order and the first last */
RwBool _rxHeapReset(RxHeap *heap) {
    rxHeapSuperBlockDescriptor *prev = NULL;
    rxHeapSuperBlockDescriptor *iter;

    heap->entriesUsed = 0;
    for (iter = heap->head->next; iter != NULL; iter = iter->next) {
        if (!HeapSuperBlockReset(heap, iter, prev)) {
            return FALSE;
        }
        if (prev == NULL) {
            heap->headBlock = iter->start;
        }
        prev = iter;
    }

    iter = heap->head;
    if (!HeapSuperBlockReset(heap, iter, prev)) {
        return FALSE;
    }
    if (prev == NULL) {
        heap->headBlock = iter->start;
    }
    heap->dirty = FALSE;
    return TRUE;
}

/* Frees a superblock, whose descriptor is at the start of its memory */
static inline void HeapSuperBlockDestroy(rxHeapSuperBlockDescriptor *superBlock) {
    if (superBlock != NULL) {
        RwFree(superBlock);
    }
}

/* Destroys a heap and frees its memory */
void RxHeapDestroy(RxHeap *heap) {
    if (heap != NULL) {
        rxHeapSuperBlockDescriptor *superBlock;

        if (heap->freeBlocks != NULL) {
            RwFree(heap->freeBlocks);
            heap->freeBlocks = NULL;
        }
        superBlock = heap->head;
        while (superBlock != NULL) {
            rxHeapSuperBlockDescriptor *next = superBlock->next;

            HeapSuperBlockDestroy(superBlock);
            superBlock = next;
        }
        RwFree(heap);
    }
}

/* Allocates a superblock of size bytes; its descriptor sits before its aligned start */
static inline rxHeapSuperBlockDescriptor *HeapSuperBlockCreate(RwUInt32 size) {
    rxHeapSuperBlockDescriptor *superBlock =
        RwMalloc(size + sizeof(rxHeapSuperBlockDescriptor) + rxHEAPSUPERBLOCKALIGNMENT - 1,
                 rwMEMHINTFLAG_RESIZABLE | rwMEMHINTDUR_GLOBAL | rwID_PIPEMODULE);

    if (superBlock != NULL) {
        superBlock->start = (void *)(((RwUInt32)superBlock + sizeof(rxHeapSuperBlockDescriptor) +
                                      rxHEAPSUPERBLOCKALIGNMENT - 1) &
                                     ~(rxHEAPSUPERBLOCKALIGNMENT - 1));
        superBlock->size = size;
        superBlock->next = NULL;
    }
    return superBlock;
}

/* Creates a heap of at least size bytes; NULL on failure */
RxHeap *RxHeapCreate(RwUInt32 size) {
    RxHeap *heap;

    if (size < rxHEAPMINSIZE) {
        size = rxHEAPMINSIZE;
    }
    heap = RwMalloc(sizeof(RxHeap), rwMEMHINTDUR_GLOBAL | rwID_PIPEMODULE);
    if (heap != NULL) {
        rxHeapSuperBlockDescriptor *superBlock;

        size = (size + rxHEAPALIGNMENT - 1) & ~(rxHEAPALIGNMENT - 1);
        if (size < rxHEAPMINSUPERBLOCKSIZE) {
            size = rxHEAPMINSUPERBLOCKSIZE;
        }
        superBlock = HeapSuperBlockCreate(size);
        if (superBlock != NULL) {
            heap->superBlockSize = size;
            heap->head = superBlock;
            heap->freeBlocks = NULL;
            heap->entriesAlloced = 0;
            heap->entriesUsed = 0;
            heap->dirty = TRUE;
            if (RxHeapReset(heap)) {
                return heap;
            }
            HeapSuperBlockDestroy(superBlock);
        }
        RwFree(heap);
    }
    return NULL;
}
