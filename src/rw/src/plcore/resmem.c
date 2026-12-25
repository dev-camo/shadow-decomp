/* RenderWare's resources heap: blocks in a fixed buffer, each after a 32-byte header, merged with
 * free neighbours when freed. */
#include "rw/rwcore.h"
#include "layout_check.h"

/* Blocks and their headers are 32-byte aligned */
#define rwRESHEAPALIGNMENT 32

/* The flags of a block */
typedef enum rwResHeapBlockFlags {
    rwRESHEAP_BLOCKUSED = 0x1,
    rwRESHEAPFLAGFORCEENUMSIZEINT = 0x7FFFFFFF
} rwResHeapBlockFlags;

/* A block's header (0x20 bytes) */
typedef struct rwResHeapBlockHeader {
    /* 0x00 */ struct rwResHeapHeader *heap;
    /* 0x04 */ struct rwResHeapBlockHeader *next;
    /* 0x08 */ struct rwResHeapBlockHeader *prev;
    /* 0x0C */ RwUInt32 size;             /* the bytes after the header */
    /* 0x10 */ rwResHeapBlockFlags flags; /* rwRESHEAP_BLOCKUSED: allocated */
    /* 0x14 */ RwUInt32 pad[3];
} rwResHeapBlockHeader;
CHECK_SIZEOF(rwResHeapBlockHeader, 0x20);

/* A heap, at the start of its buffer */
typedef struct rwResHeapHeader {
    /* 0x0 */ rwResHeapBlockHeader *firstBlock;
    /* 0x4 */ rwResHeapBlockHeader *firstFreeBlock; /* the first block that may be free */
} rwResHeapHeader;
CHECK_SIZEOF(rwResHeapHeader, 0x8);

/* Initializes a heap of size bytes at resHeap: one free block fills the aligned buffer */
RwBool _rwResHeapInit(void *resHeap, RwUInt32 size) {
    rwResHeapHeader *heapInfo = (rwResHeapHeader *)resHeap;
    rwResHeapBlockHeader *firstBlock =
        (rwResHeapBlockHeader *)(((RwUInt32)resHeap + sizeof(rwResHeapHeader) + rwRESHEAPALIGNMENT -
                                  1) &
                                 ~(rwRESHEAPALIGNMENT - 1));
    RwInt32 blockSize = (((RwUInt32)resHeap + size) & ~(rwRESHEAPALIGNMENT - 1)) -
                        (RwUInt32)firstBlock - sizeof(rwResHeapBlockHeader);

    if (blockSize < rwRESHEAPALIGNMENT) {
        return FALSE;
    }
    firstBlock->heap = heapInfo;
    firstBlock->next = NULL;
    firstBlock->prev = NULL;
    firstBlock->flags = 0;
    firstBlock->size = blockSize;
    heapInfo->firstBlock = firstBlock;
    heapInfo->firstFreeBlock = firstBlock;
    return TRUE;
}

RwBool _rwResHeapClose(void *heap) {
    return TRUE;
}

/* Frees a block, merging it with free neighbours */
void _rwResHeapFree(void *memory) {
    rwResHeapBlockHeader *block = (rwResHeapBlockHeader *)memory - 1;
    rwResHeapHeader *heap;
    rwResHeapBlockHeader *prevBlock;
    rwResHeapBlockHeader *nextBlock;

    block->flags = 0;
    heap = block->heap;
    prevBlock = block->prev;
    nextBlock = block->next;
    if (heap->firstFreeBlock == NULL || block < heap->firstFreeBlock) {
        heap->firstFreeBlock = block;
    }

    if (prevBlock != NULL && (~prevBlock->flags & rwRESHEAP_BLOCKUSED)) {
        prevBlock->next = nextBlock;
        if (nextBlock != NULL) {
            nextBlock->prev = prevBlock;
        }
        prevBlock->size += block->size + sizeof(rwResHeapBlockHeader);
        block = prevBlock;
    }
    if (nextBlock != NULL && (~nextBlock->flags & rwRESHEAP_BLOCKUSED)) {
        block->next = nextBlock->next;
        if (nextBlock->next != NULL) {
            nextBlock->next->prev = block;
        }
        block->size += nextBlock->size + sizeof(rwResHeapBlockHeader);
    }
}

/* Allocates the first free block of at least size bytes, rounded up to the alignment, splitting
 * off what is left */
void *_rwResHeapAlloc(void *resHeap, RwUInt32 size) {
    rwResHeapHeader *heapInfo = (rwResHeapHeader *)resHeap;
    rwResHeapBlockHeader *targetBlock = NULL;
    rwResHeapBlockHeader *curBlock = heapInfo->firstFreeBlock;

    size = (size + rwRESHEAPALIGNMENT - 1) & ~(rwRESHEAPALIGNMENT - 1);
    while (curBlock != NULL && targetBlock == NULL) {
        if ((~curBlock->flags & rwRESHEAP_BLOCKUSED) && curBlock->size >= size) {
            targetBlock = curBlock;
        }
        curBlock = curBlock->next;
    }
    if (targetBlock == NULL) {
        return NULL;
    }

    /* Splits the block when what is left can hold a header and a block */
    if (targetBlock->size > size + 2 * sizeof(rwResHeapBlockHeader)) {
        rwResHeapBlockHeader *next = targetBlock->next;
        rwResHeapBlockHeader *rest =
            (rwResHeapBlockHeader *)((RwUInt8 *)targetBlock + size + sizeof(rwResHeapBlockHeader));

        if (next != NULL && (~next->flags & rwRESHEAP_BLOCKUSED)) {
            /* The rest takes in the free block after it */
            rest->next = next->next;
            rest->size = targetBlock->next->size + (targetBlock->size - size);
        } else {
            rest->next = next;
            rest->size = targetBlock->size - size - sizeof(rwResHeapBlockHeader);
        }
        targetBlock->next = rest;
        rest->flags = 0;
        rest->prev = targetBlock;
        if (rest->next != NULL) {
            rest->next->prev = rest;
        }
        targetBlock->size = size;
        rest->heap = targetBlock->heap;
    }

    if (targetBlock == heapInfo->firstFreeBlock) {
        do {
            heapInfo->firstFreeBlock = heapInfo->firstFreeBlock->next;
        } while (heapInfo->firstFreeBlock != NULL &&
                 (heapInfo->firstFreeBlock->flags & rwRESHEAP_BLOCKUSED));
    }
    targetBlock->flags = rwRESHEAP_BLOCKUSED;
    return targetBlock + 1;
}
