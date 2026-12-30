#ifndef GAME_CSD_CSDMEMORYALLOC_H
#define GAME_CSD_CSDMEMORYALLOC_H

#include <cstddef>
#include "layout_check.h"

namespace Chao {
namespace CSD {

/* The allocator behind every allocation of the library (class name from RTTI). The game derives its
 * own allocator from it; the library supplies one for RenderWare. Slot names are inferred. Alloc
 * gets the file and the line too: in the North American Xbox release AllocObject and AllocBuffer
 * jump on to it with their parameters (0x16C740), and the game's override removes three words from
 * the stack (0x184C0). The destructor and the default slots are inline; the copies kept in the game
 * are the game's own. */
class CMemoryAlloc {
  public:
    virtual ~CMemoryAlloc() {}
    virtual void *Alloc(size_t size, const char *file, int line) = 0;
    virtual void Free(void *ptr) = 0;
    /* Object allocations (CBase's operator new and others) go through it. */
    virtual void *AllocObject(size_t size, const char *file, int line) {
        return Alloc(size, file, line);
    }
    virtual void FreeObject(void *ptr) {
        Free(ptr);
    }
    /* Used by the library's other allocations (Chao::CSD::Alloc and Free). */
    virtual void *AllocBuffer(size_t size, const char *file, int line) {
        return Alloc(size, file, line);
    }
    virtual void FreeBuffer(void *ptr) {
        Free(ptr);
    }
};
CHECK_SIZEOF(Chao::CSD::CMemoryAlloc, 0x4);

} // namespace CSD
} // namespace Chao

#endif
