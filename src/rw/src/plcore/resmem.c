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

/* Initializes a heap of size bytes at heap: one free block fills the aligned buffer */
RwBool _rwResHeapInit(void *heap, RwUInt32 size) {
    rwResHeapHeader *resHeap = (rwResHeapHeader *)heap;
    rwResHeapBlockHeader *block =
        (rwResHeapBlockHeader *)(((RwUInt32)heap + sizeof(rwResHeapHeader) + rwRESHEAPALIGNMENT -
                                  1) &
                                 ~(rwRESHEAPALIGNMENT - 1));
    RwInt32 blockSize = (((RwUInt32)heap + size) & ~(rwRESHEAPALIGNMENT - 1)) - (RwUInt32)block -
                        sizeof(rwResHeapBlockHeader);

    if (blockSize < rwRESHEAPALIGNMENT) {
        return FALSE;
    }
    block->heap = resHeap;
    block->next = NULL;
    block->prev = NULL;
    block->flags = 0;
    block->size = blockSize;
    resHeap->firstBlock = block;
    resHeap->firstFreeBlock = block;
    return TRUE;
}

RwBool _rwResHeapClose(void *heap) {
    return TRUE;
}

/* Frees a block, merging it with free neighbours */
void _rwResHeapFree(void *mem) {
    rwResHeapBlockHeader *block = (rwResHeapBlockHeader *)mem - 1;
    rwResHeapHeader *heap;
    rwResHeapBlockHeader *prev;
    rwResHeapBlockHeader *next;

    block->flags = 0;
    heap = block->heap;
    prev = block->prev;
    next = block->next;
    if (heap->firstFreeBlock == NULL || block < heap->firstFreeBlock) {
        heap->firstFreeBlock = block;
    }

    if (prev != NULL && (~prev->flags & rwRESHEAP_BLOCKUSED)) {
        prev->next = next;
        if (next != NULL) {
            next->prev = prev;
        }
        prev->size += block->size + sizeof(rwResHeapBlockHeader);
        block = prev;
    }
    if (next != NULL && (~next->flags & rwRESHEAP_BLOCKUSED)) {
        block->next = next->next;
        if (next->next != NULL) {
            next->next->prev = block;
        }
        block->size += next->size + sizeof(rwResHeapBlockHeader);
    }
}

/* Allocates the first free block of at least size bytes, rounded up to the alignment, splitting
 * off what is left */
void *_rwResHeapAlloc(void *heap, RwUInt32 size) {
    rwResHeapHeader *resHeap = (rwResHeapHeader *)heap;
    rwResHeapBlockHeader *cur = resHeap->firstFreeBlock;
    rwResHeapBlockHeader *block = NULL;

    size = (size + rwRESHEAPALIGNMENT - 1) & ~(rwRESHEAPALIGNMENT - 1);
    while (cur != NULL && block == NULL) {
        if ((~cur->flags & rwRESHEAP_BLOCKUSED) && cur->size >= size) {
            block = cur;
        }
        cur = cur->next;
    }
    if (block == NULL) {
        return NULL;
    }

    /* Splits the block when what is left can hold a header and a block */
    if (block->size > size + 2 * sizeof(rwResHeapBlockHeader)) {
        rwResHeapBlockHeader *next = block->next;
        rwResHeapBlockHeader *rest =
            (rwResHeapBlockHeader *)((RwUInt8 *)block + size + sizeof(rwResHeapBlockHeader));

        if (next != NULL && (~next->flags & rwRESHEAP_BLOCKUSED)) {
            /* The rest takes in the free block after it */
            rest->next = next->next;
            rest->size = block->next->size + (block->size - size);
        } else {
            rest->next = next;
            rest->size = block->size - size - sizeof(rwResHeapBlockHeader);
        }
        block->next = rest;
        rest->flags = 0;
        rest->prev = block;
        if (rest->next != NULL) {
            rest->next->prev = rest;
        }
        block->size = size;
        rest->heap = block->heap;
    }

    if (block == resHeap->firstFreeBlock) {
        do {
            resHeap->firstFreeBlock = resHeap->firstFreeBlock->next;
        } while (resHeap->firstFreeBlock != NULL &&
                 (resHeap->firstFreeBlock->flags & rwRESHEAP_BLOCKUSED));
    }
    block->flags = rwRESHEAP_BLOCKUSED;
    return block + 1;
}
