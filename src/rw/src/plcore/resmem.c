/* RenderWare's resources heap: blocks in a fixed buffer, each after a 32-byte header, merged with
 * free neighbours when freed. */
#include "rw/rwcore.h"
#include "layout_check.h"
#include <stdint.h>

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

/* Cuts a block down to size bytes; the rest becomes a free block, together with the block after it
 * when that is free */
static void splitBlock(rwResHeapBlockHeader *block, RwUInt32 size) {
    rwResHeapBlockHeader *newBlock =
        (rwResHeapBlockHeader *)((RwUInt8 *)block + size + sizeof(rwResHeapBlockHeader));

    if (block->next != NULL && (~block->next->flags & rwRESHEAP_BLOCKUSED)) {
        newBlock->next = block->next->next;
        newBlock->size = block->next->size + (block->size - size);
    } else {
        newBlock->next = block->next;
        newBlock->size = block->size - size - sizeof(rwResHeapBlockHeader);
    }
    block->next = newBlock;
    newBlock->flags = 0;
    newBlock->prev = block;
    if (newBlock->next != NULL) {
        newBlock->next->prev = newBlock;
    }
    block->size = size;
    newBlock->heap = block->heap;
}

/* Initializes a heap of size bytes at resHeap: one free block fills the aligned buffer */
RwBool _rwResHeapInit(void *resHeap, RwUInt32 size) {
    rwResHeapHeader *heapInfo = (rwResHeapHeader *)resHeap;
    rwResHeapBlockHeader *firstBlock;
    uintptr_t start;
    uintptr_t end;
    RwInt32 blockSize;

    /* The blocks begin and end at multiples of the alignment */
    start = ((uintptr_t)resHeap + sizeof(rwResHeapHeader) + rwRESHEAPALIGNMENT - 1) &
            ~(uintptr_t)(rwRESHEAPALIGNMENT - 1);
    end = ((uintptr_t)resHeap + size) & ~(uintptr_t)(rwRESHEAPALIGNMENT - 1);
    firstBlock = (rwResHeapBlockHeader *)start;
    blockSize = end - start - sizeof(rwResHeapBlockHeader);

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
    rwResHeapBlockHeader *prevBlock;
    rwResHeapBlockHeader *nextBlock;

    block->flags = 0;
    prevBlock = block->prev;
    nextBlock = block->next;
    if (block->heap->firstFreeBlock == NULL || block < block->heap->firstFreeBlock) {
        block->heap->firstFreeBlock = block;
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
        splitBlock(targetBlock, size);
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
