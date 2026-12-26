/* Library support code at 0x804211CC-0x8042166C, the end of the library code at
 * 0x80410630-0x8042166C (the original file name is unknown; every name here is inferred from the
 * code): the byte-order setting, the transfers between ARAM and main memory, and a first-fit
 * allocator for the 6 MB of ARAM that the library reserves. Definitions are in address order, with
 * automatic inlining one level deep (see configure.py). */
#include <dolphin/ar.h>
#include <dolphin/os/OSCache.h>

#include "Game/fn_804110EC_allocator_hooks.h"
#include "Game/fn_8042_name_registry.h"
#include "layout_check.h"

/* The size of the ARAM area that MotionAramStartup reserves. */
#define ARAM_AREA_SIZE 0x600000

/* A block of the ARAM area. The blocks form a list in the order of their addresses. The first
 * block has size 0 and stands for the start of the area, and the previous pointer of every other
 * block is the block before it. MotionAramStartup points the first block's previous at itself and
 * MotionAramRemoveBlock sets it to the block before a removed last block. Appending does not
 * update it (original behaviour), so after appends with no removal of a last block,
 * MotionAramShutdown releases only the first block. */
typedef struct AramBlock {
    /* 0x00 */ struct AramBlock *next;
    /* 0x04 */ struct AramBlock *previous;
    /* 0x08 */ unsigned int address;
    /* 0x0C */ unsigned int size;
} AramBlock;
CHECK_SIZEOF(AramBlock, 0x10);

/* The uninitialised globals are laid out last-defined first, so they are listed from the highest
 * address down. The second word of g_motionByteOrder and of g_motionAramTransferDone is not read
 * or written by any code in the executable; dtk sizes these symbols 8 bytes from the gaps after
 * them (the shape is unknown).
 *
 * Matching workaround: g_motionByteOrder and g_motionAramTransferDone are 8-byte arrays of which
 * only the first word is used. The .sbss holes at 0x805F13EC and 0x805F13FC are inside this unit,
 * and scalars close them (the other globals then move). Revisit when another reader of these
 * objects or a use of the second word is found.
 *
 * g_motionAramTransferDone[0] is set to 1 by the completion callback MotionAramTransferCallback
 * while the transfer functions wait for it, so it is volatile: the original's wait loops load it
 * again on every pass. */
volatile int g_motionAramTransferDone[2];
/* The first block of the ARAM area, or null before MotionAramStartup and after
 * MotionAramShutdown. */
AramBlock *g_motionAramHead;
/* The address of the ARAM area. MotionAramShutdown does not clear it when it releases the area
 * (original behaviour), so MotionAramStartup reuses the old address without allocating again. */
unsigned int g_motionAramBase;
/* [0] is the byte-order setting that MotionGetByteOrder returns and MotionSetByteOrder sets. */
int g_motionByteOrder[2];

/* Defined below. */
void MotionAramTransferCallback(u32 request);
AramBlock *MotionAramRemoveBlock(AramBlock *block, short deleteFlag);

int MotionGetByteOrder(void) {
    return g_motionByteOrder[0];
}

int MotionSetByteOrder(int byteOrder) {
    int previous = g_motionByteOrder[0];

    g_motionByteOrder[0] = byteOrder;
    return previous;
}

void MotionAramRead(void *destination, unsigned int aramAddress, int size) {
    ARQRequest request;

    DCInvalidateRange(destination, size);
    g_motionAramTransferDone[0] = 0;
    ARQPostRequest(&request, 0, ARQ_TYPE_ARAM_TO_MRAM, ARQ_PRIORITY_HIGH, aramAddress,
                   (unsigned int)destination, size, MotionAramTransferCallback);
    DCInvalidateRange(destination, size);
    while (g_motionAramTransferDone[0] != 1) {
    }
    DCInvalidateRange(destination, size);
}

void MotionAramWrite(unsigned int aramAddress, const void *source, int size) {
    ARQRequest request;

    DCFlushRange((void *)source, size);
    g_motionAramTransferDone[0] = 0;
    ARQPostRequest(&request, 0, ARQ_TYPE_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH, (unsigned int)source,
                   aramAddress, size, MotionAramTransferCallback);
    while (g_motionAramTransferDone[0] != 1) {
    }
    DCInvalidateRange((void *)source, size);
}

void MotionAramTransferCallback(u32 request) {
    g_motionAramTransferDone[0] = 1;
}

void MotionAramFree(unsigned int aramAddress) {
    AramBlock *block;

    if (aramAddress == 0) {
        return;
    }
    if (g_motionAramHead == 0) {
        return;
    }

    block = g_motionAramHead;
    while (block->address != aramAddress || block->size == 0) {
        block = block->next;
        if (block == 0) {
            return;
        }
    }
    MotionAramRemoveBlock(block, 1);
}

/* Allocates the record of a block of size bytes of the area and links it after the block (name
 * inferred). When after is null the new block starts the list at the area's address instead.
 * Returns the new record, or null when it cannot be allocated. */
static inline AramBlock *NewAramBlock(AramBlock *after, unsigned int size) {
    AramBlock *block = MotionCalloc(1, sizeof(AramBlock));

    if (block != 0) {
        if (after != 0) {
            block->next = after->next;
            if (block->next != 0) {
                block->next->previous = block;
            }
            after->next = block;
            block->previous = after;
            block->address = after->address + after->size;
            block->size = size;
        } else {
            block->next = 0;
            block->previous = block;
            block->address = g_motionAramBase;
            block->size = size;
        }
    }
    return block;
}

unsigned int MotionAramAlloc(unsigned int size) {
    unsigned int alignedSize;
    AramBlock *block;

    if (size == 0) {
        return 0;
    }
    if (g_motionAramHead == 0) {
        return 0;
    }

    alignedSize = (size + 31) & ~31;
    block = g_motionAramHead;
    while (block != 0 && block->next != 0) {
        AramBlock *next = block->next;

        if (next->address - (block->address + block->size) >= alignedSize) {
            /* Original behaviour: no null check before reading the address. */
            return NewAramBlock(block, alignedSize)->address;
        }
        block = next;
    }

    /* Original behaviour: the end of the area is tested with the unaligned size. */
    /* cppcheck-suppress nullPointerRedundantCheck ; the list is never empty here */
    if (block->address + block->size + size <= g_motionAramBase + ARAM_AREA_SIZE) {
        /* Original behaviour: no null check before reading the address. */
        return NewAramBlock(block, alignedSize)->address;
    }
    return 0;
}

void MotionAramShutdown(void) {
    if (g_motionAramHead != 0) {
        while (g_motionAramHead != 0 && g_motionAramHead->previous != 0) {
            MotionAramRemoveBlock(g_motionAramHead->previous, 1);
        }
        MotionAramRemoveBlock(g_motionAramHead, 1);
    }
    ARFree(0);
}

void MotionAramStartup(void) {
    if (g_motionAramBase == 0) {
        g_motionAramBase = ARAlloc(ARAM_AREA_SIZE);
    }
    g_motionAramHead = NewAramBlock(0, 0);
}

AramBlock *MotionAramRemoveBlock(AramBlock *block, short deleteFlag) {
    if (block != 0) {
        if (g_motionAramHead == block) {
            block->previous = 0;
            block->next = 0;
            block->address = 0;
            block->size = 0;
            g_motionAramHead = 0;
        } else {
            if (block->next != 0) {
                block->next->previous = block->previous;
            } else {
                g_motionAramHead->previous = block->previous;
            }
            block->previous->next = block->next;
            block->next = 0;
            block->previous = 0;
            block->address = 0;
            block->size = 0;
        }
        if (deleteFlag > 0) {
            MotionFree(block);
        }
    }
    return block;
}
