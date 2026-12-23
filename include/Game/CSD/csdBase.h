/* csdBase.h (original name from the library's allocation calls, which pass __FILE__): CBase, the
 * base class of the library's heap objects. Other Chao::CSD base services are assumed declared
 * here.
 *
 * Matching workaround: the library's allocations write out the line that the original passed as
 * __LINE__. The numbers come from the game's code (the 40 below from USA (GUPE8P) 0x8003E790, for
 * example). The allocations stand on other lines here than in the original files, so __LINE__
 * would give other numbers. Revisit if the original's layout is recovered. */
#ifndef GAME_CSD_CSDBASE_H
#define GAME_CSD_CSDBASE_H

#include <cstddef>
#include "Game/CSD/CMemoryAlloc.h"
#include "layout_check.h"

namespace Chao {
namespace CSD {

/* Drawing and message output for the target system (see CPlatform.h). */
class CPlatform;

/* The current allocator. SetMemoryAlloc ignores null, returns the previous one (names inferred). */
CMemoryAlloc *GetMemoryAlloc();
CMemoryAlloc *SetMemoryAlloc(CMemoryAlloc *alloc);

/* Buffer allocation through the current allocator; callers pass their file and line. */
void *Alloc(size_t size, const char *file, int line);
void Free(void *ptr);

/* The current platform (names inferred). */
CPlatform *GetPlatform();
void SetPlatform(CPlatform *platform);

/* Set up and tear down the matrix stack and the registry of texture-list types (names
 * inferred). */
void InitLibrary();
void TermLibrary();

/* Formats a printf-style message and passes it to the platform's Print (name inferred). */
void PrintError(const char *format, ...);

/* As PrintError, then never returns (name inferred). */
void PrintFatalError(const char *format, ...);

/* Heap objects of the library allocate through the current allocator (CMemoryAlloc's object
 * slots). */
class CBase {
  public:
    static void *operator new(size_t size) {
        return GetMemoryAlloc()->AllocObject(size, __FILE__, 40);
    }
    static void operator delete(void *ptr) {
        GetMemoryAlloc()->FreeObject(ptr);
    }

    /* An empty constructor: with it the constructors of derived classes are emitted out of line,
     * as in the original. */
    CBase() {}

    /* An allocation that records the source file and line of its caller (see CSD_NEW). */
    static void *operator new(size_t size, const char *file, int line) {
        return GetMemoryAlloc()->AllocObject(size, file, line);
    }
    static void operator delete(void *ptr, const char *file, int line) {
        GetMemoryAlloc()->FreeObject(ptr);
    }
};
CHECK_SIZEOF(Chao::CSD::CBase, 0x1);

/* Allocates a heap object of the library recording the file and line of the allocation, as the
 * csdm* files' objects do (their AllocObject calls pass the file that holds the expression). */
#define CSD_NEW(line) new (__FILE__, line)

} // namespace CSD
} // namespace Chao

/* Shuts the library down through TermLibrary (behaviour from its body; placeholder name, USA
 * (GUPE8P) 0x80361CF8). TCsdSystem's destructor calls it. */
extern "C" void fn_80361CF8(void);

#endif
