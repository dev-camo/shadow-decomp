#ifndef GAME_HEAP_H
#define GAME_HEAP_H

#include <cstdint>
#include <dolphin/types.h>
#include "layout_check.h"

namespace Sonicteam {
namespace System {

/* Interface of the allocators (class name from RTTI). */
class IHeap {
  public:
    /* Allocates size bytes and returns them, or 0 (name inferred). */
    virtual void *Alloc(u32 size) = 0;
    /* Allocates size bytes at an address that is a multiple of alignment (name inferred). */
    virtual void *AllocAligned(u32 alignment, u32 size) = 0;
    /* Allocates size bytes and clears them (name inferred). */
    virtual void *AllocZeroed(u32 size) = 0;
    /* Unknown no-op in the interface (behaviour inferred from its empty body). It is defined out
     * of line, in the file of USA (GUPE8P) 0x80045F9C: that file holds IHeap's vtable and type
     * record, which this compiler emits with the first virtual function that is neither inline
     * nor pure. */
    virtual void Unknown3();
    /* Returns a block from Alloc to the heap (name inferred). */
    virtual void Free(void *block) = 0;
    /* Returns the size of the largest free block (name inferred). */
    virtual u32 GetLargestFreeSize() = 0;
    /* Resizes a block, moving it when necessary (name inferred). */
    virtual void *Realloc(void *block, u32 size) = 0;
    /* Returns the total size of all free blocks (name inferred). */
    virtual u32 GetFreeSize() = 0;
};
CHECK_SIZEOF(IHeap, 0x4);

/* Every block starts with this header. A free block heads a list sorted by address; the header of
 * an allocated block keeps its size (header included) at the same place. The block's data follows
 * the header. */
struct HeapBlock {
    /* Returns the address that lies the given number of bytes after this block. */
    inline HeapBlock *Offset(u32 bytes) {
        return reinterpret_cast<HeapBlock *>(reinterpret_cast<char *>(this) + bytes);
    }

    /* Returns the number of bytes from this block to a later one. */
    inline u32 BytesTo(HeapBlock *later) {
        return reinterpret_cast<char *>(later) - reinterpret_cast<char *>(this);
    }

    /* 0x00 */ HeapBlock *next;
    /* 0x04 */ u32 size;
};
CHECK_SIZEOF(HeapBlock, 0x8);

/* First-fit allocator over the buffer it is given (class name from RTTI). */
class Heap : public IHeap {
  public:
    Heap(void *buffer, u32 size);

    virtual void *Alloc(u32 size);
    virtual void *AllocAligned(u32 alignment, u32 size);
    virtual void *AllocZeroed(u32 size);
    virtual void Unknown3();
    virtual void Free(void *block);
    virtual u32 GetLargestFreeSize();
    virtual void *Realloc(void *block, u32 size);
    virtual u32 GetFreeSize();

    /* 0x04 */ HeapBlock *m_freeList; /* sentinel of size 0 whose next is the first free block */
};
CHECK_SIZEOF(Heap, 0x8);

} // namespace System
} // namespace Sonicteam

/* Rounds value up to a multiple of the power-of-two alignment (name inferred). It aligns both
 * sizes and addresses, so it takes std::uintptr_t, which is the same unsigned long as u32 here (the
 * symbol is AlignUp__FUlUl). Defined in the file of IHeap::Unknown3. */
std::uintptr_t AlignUp(std::uintptr_t value, std::uintptr_t alignment);

#endif
