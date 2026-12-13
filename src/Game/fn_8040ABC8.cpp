/* Sonicteam::System::IHeap and Sonicteam::System::Heap (class names from RTTI): a first-fit
 * allocator over one buffer, and a small tick-count source that precedes it in the binary. The
 * original file name is unknown.
 * Method names marked "(name inferred)" are not original. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include <algorithm>
#include <cstdint>
#include <cstring>

#include <dolphin/os.h>
#include <dolphin/types.h>
#include "layout_check.h"
#include "Game/Heap.h"
#include "Game/UnkTickSource_8040ABC8.h"

/* Rounds value up to a multiple of the power-of-two alignment (name inferred). The behaviour comes
 * from its code; the parameter types are unverified, since its own unit is not decompiled. It
 * aligns both sizes and addresses, so it takes std::uintptr_t, which is the same unsigned long as
 * u32 here (the symbol is AlignUp__FUlUl). */
std::uintptr_t AlignUp(std::uintptr_t value, std::uintptr_t alignment);

namespace Sonicteam {
namespace System {

Heap::Heap(void *buffer, u32 size) {
    m_freeList = static_cast<HeapBlock *>(buffer);

    HeapBlock *firstFree = m_freeList + 1;
    m_freeList->next = firstFree;
    m_freeList->size = 0;
    firstFree->next = 0;
    firstFree->size = size - sizeof(HeapBlock);
}

void *Heap::Alloc(u32 size) {
    u32 blockSize = AlignUp(size + sizeof(HeapBlock), 8);

    HeapBlock *previous;
    HeapBlock *block;
    for (previous = m_freeList; (block = previous->next) != 0; previous = block) {
        if (block->size >= blockSize) {
            if (blockSize == block->size) {
                previous->next = block->next;
            } else {
                // Matching workaround: not block->Offset(). That form gives the registers a
                // different allocation here; revisit if the registers are matched another way.
                HeapBlock *rest =
                    reinterpret_cast<HeapBlock *>(reinterpret_cast<char *>(block) + blockSize);
                rest->next = block->next;
                rest->size = block->size - blockSize;
                block->size = blockSize;
                previous->next = rest;
            }
            return block + 1;
        }
    }
    return 0;
}

void *Heap::AllocAligned(u32 alignment, u32 size) {
    u32 blockSize = AlignUp(size + sizeof(HeapBlock), 8);

    HeapBlock *previous = m_freeList;
    HeapBlock *block;
    // Room for the block plus the padding that aligning its data may need.
    u32 searchSize = alignment + blockSize;
    for (; (block = previous->next) != 0; previous = block) {
        if (block->size >= searchSize) {
            std::uintptr_t alignedData =
                AlignUp(reinterpret_cast<std::uintptr_t>(block + 1), alignment);
            HeapBlock *allocated = reinterpret_cast<HeapBlock *>(alignedData) - 1;
            if (searchSize == block->size) {
                if (allocated == block) {
                    previous->next = block->next;
                } else {
                    block->size = block->BytesTo(allocated);
                    allocated->size = searchSize - block->size;
                }
            } else {
                HeapBlock *rest = block->Offset(searchSize);
                rest->next = block->next;
                rest->size = block->size - searchSize;
                if (allocated == block) {
                    block->size = searchSize;
                    previous->next = rest;
                } else {
                    block->size = block->BytesTo(allocated);
                    block->next = rest;
                    allocated->size = searchSize - block->size;
                }
            }
            return allocated + 1;
        }
    }
    return 0;
}

void *Heap::AllocZeroed(u32 size) {
    void *block = Alloc(size);
    if (block != 0) {
        memset(block, 0, size);
    }
    return block;
}

void Heap::Unknown3() {}

void Heap::Free(void *block) {
    if (block == 0) {
        return;
    }

    HeapBlock *freed = static_cast<HeapBlock *>(block) - 1;

    // Find the free blocks on either side of the returned one.
    HeapBlock *previous;
    HeapBlock *next;
    for (previous = m_freeList; (next = previous->next) < freed && next != 0; previous = next) {
    }

    // Merge with the following free block when they touch.
    if (next != 0) {
        if (freed->Offset(freed->size) == next) {
            freed->next = next->next;
            freed->size += next->size;
        } else {
            freed->next = next;
        }
    } else {
        freed->next = 0;
    }

    // Merge with the preceding free block when they touch.
    if (previous->Offset(previous->size) == freed) {
        previous->next = freed->next;
        previous->size += freed->size;
    } else {
        previous->next = freed;
    }
}

u32 Heap::GetLargestFreeSize() {
    u32 largest = 0;
    for (HeapBlock *block = m_freeList->next; block != 0; block = block->next) {
        if (largest < block->size) {
            largest = block->size;
        }
    }
    return largest;
}

void *Heap::Realloc(void *block, u32 size) {
    if (block == 0) {
        return Alloc(size);
    }

    HeapBlock *header = static_cast<HeapBlock *>(block) - 1;
    if (header->size == size) {
        return block;
    }

    void *moved = Alloc(size);
    if (moved == 0) {
        return 0;
    }

    u32 oldSize = header->size - sizeof(HeapBlock);
    memcpy(moved, block, std::min(oldSize, size));
    Free(block);
    return moved;
}

u32 Heap::GetFreeSize() {
    u32 total = 0;
    for (HeapBlock *block = m_freeList->next; block != 0; block = block->next) {
        total += block->size;
    }
    return total;
}

} // namespace System
} // namespace Sonicteam

UnkTickSource_8040ABC8::UnkTickSource_8040ABC8() {}

UnkTickSource_8040ABC8::~UnkTickSource_8040ABC8() {}

UnkTick UnkTickSource_8040ABC8::GetTick() {
    return UnkTick(OSGetTick());
}
