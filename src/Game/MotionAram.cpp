/* The motion library's part of ARAM (the original file name is unknown; the names are inferred). */
#include <cstddef>
#include <cstdint>
#include <dolphin/ar.h>
#include <dolphin/os/OSCache.h>

#include "Game/MotionAram.h"
#include "Game/fn_804110EC_allocator_hooks.h"
#include "layout_check.h"

#define ARAM_AREA_SIZE 0x600000

/* A block of the area. The blocks form a list in the order of their addresses. The first one has
 * the size 0 and stands for the start of the area; its m_previous is meant to be the last block. */
class AramBlock {
  public:
    AramBlock(AramBlock *previous, unsigned int size);
    ~AramBlock();

    void *operator new(size_t size) {
        return MotionCalloc(1, size);
    }
    void operator delete(void *block) {
        MotionFree(block);
    }

    /* 0x00 */ AramBlock *m_next;
    /* 0x04 */ AramBlock *m_previous;
    /* 0x08 */ unsigned int m_address;
    /* 0x0C */ unsigned int m_size;
};
CHECK_SIZEOF(AramBlock, 0x10);

static unsigned int s_areaAddress;
static AramBlock *s_firstBlock;
/* The callback of a transfer sets it while the functions wait. */
static volatile int s_transferDone;

/* Makes the block that follows the previous one, or the first one without a previous. */
AramBlock::AramBlock(AramBlock *previous, unsigned int size) {
    if (previous != 0) {
        m_next = previous->m_next;
        if (m_next != 0) {
            m_next->m_previous = this;
        }
        //! @bug A new last block does not become the m_previous of the first one, which only the
        //! destructor changes. MotionAramShutdown then frees no more than the first block, as long
        //! as no last block was removed before.
        previous->m_next = this;
        m_previous = previous;
        m_address = previous->m_address + previous->m_size;
        m_size = size;
    } else {
        m_next = 0;
        m_previous = this;
        m_address = s_areaAddress;
        m_size = size;
    }
}

AramBlock::~AramBlock() {
    if (s_firstBlock == this) {
        m_previous = 0;
        m_next = 0;
        m_address = 0;
        m_size = 0;
        s_firstBlock = 0;
    } else {
        if (m_next != 0) {
            m_next->m_previous = m_previous;
        } else {
            s_firstBlock->m_previous = m_previous;
        }
        m_previous->m_next = m_next;
        m_next = 0;
        m_previous = 0;
        m_address = 0;
        m_size = 0;
    }
}

void MotionAramStartup() {
    /* The shut-down frees the area, but the address stays, so that a second start uses it again. */
    if (s_areaAddress == 0) {
        s_areaAddress = ARAlloc(ARAM_AREA_SIZE);
    }
    s_firstBlock = new AramBlock(0, 0);
}

void MotionAramShutdown() {
    if (s_firstBlock != 0) {
        while (s_firstBlock != 0 && s_firstBlock->m_previous != 0) {
            delete s_firstBlock->m_previous;
        }
        delete s_firstBlock;
    }
    ARFree(0);
}

unsigned int MotionAramAlloc(unsigned int size) {
    unsigned int alignedSize;
    AramBlock *block;

    if (size == 0) {
        return 0;
    }
    if (s_firstBlock == 0) {
        return 0;
    }

    alignedSize = (size + 31) & ~31;
    block = s_firstBlock;
    while (block != 0 && block->m_next != 0) {
        AramBlock *next = block->m_next;

        if (next->m_address - (block->m_address + block->m_size) >= alignedSize) {
            AramBlock *created = new AramBlock(block, alignedSize);

            return created->m_address;
        }
        block = next;
    }

    //! @bug The test takes the size that is not rounded up yet. The memory for a new block is not
    //! checked either, here and above.
    if (block->m_address + block->m_size + size <= s_areaAddress + ARAM_AREA_SIZE) {
        AramBlock *created = new AramBlock(block, alignedSize);

        return created->m_address;
    }
    return 0;
}

void MotionAramFree(unsigned int address) {
    AramBlock *block;

    if (address == 0) {
        return;
    }
    if (s_firstBlock == 0) {
        return;
    }

    block = s_firstBlock;
    while (block->m_address != address || block->m_size == 0) {
        block = block->m_next;
        if (block == 0) {
            return;
        }
    }
    delete block;
}

static void TransferCallback(u32 request) {
    s_transferDone = 1;
}

void MotionAramWrite(unsigned int address, const void *source, int size) {
    ARQRequest request;

    DCFlushRange(const_cast<void *>(source), size);
    s_transferDone = 0;
    ARQPostRequest(&request, 0, ARQ_TYPE_MRAM_TO_ARAM, ARQ_PRIORITY_HIGH,
                   reinterpret_cast<std::uintptr_t>(source), address, size, TransferCallback);
    while (s_transferDone != 1) {
    }
    DCInvalidateRange(const_cast<void *>(source), size);
}

void MotionAramRead(void *destination, unsigned int address, int size) {
    ARQRequest request;

    DCInvalidateRange(destination, size);
    s_transferDone = 0;
    ARQPostRequest(&request, 0, ARQ_TYPE_ARAM_TO_MRAM, ARQ_PRIORITY_HIGH, address,
                   reinterpret_cast<std::uintptr_t>(destination), size, TransferCallback);
    DCInvalidateRange(destination, size);
    while (s_transferDone != 1) {
    }
    DCInvalidateRange(destination, size);
}
