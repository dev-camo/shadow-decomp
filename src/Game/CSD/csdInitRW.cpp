/* Installs the RenderWare implementations for Chao::CSD (file name inferred). */
#include "Game/CSD/csdFileSystemRW.h"
#include "Game/CSD/csdMemoryAlloc.h"
#include "Game/CSD/csdPlatformRW.h"
#include "Game/CSD/csdTexListRW.h"
#include "Game/CSD/Screen.h"
#include "Game/CSD/csdBase.h"
#include "Game/CSD/csdChunkTags.h"

namespace Chao {
namespace CSD {

/* The class derived from CPlatformRW that supplies the slot it leaves pure (name inferred). */
class CPlatformRWDerived : public CPlatformRW {
  public:
    virtual ~CPlatformRWDerived();
    virtual int IsBigEndian();
};

/* The RenderWare implementation of the library's allocator: its memory comes from RenderWare's
 * allocation functions. */
class CMemoryAllocRW : public CMemoryAlloc {
  public:
    virtual ~CMemoryAllocRW() {}
    virtual void *Alloc(size_t size, const char *, int) {
        return RwMalloc(size, rwMEMHINTDUR_EVENT);
    }
    virtual void Free(void *ptr) {
        RwFree(ptr);
    }
};

/* Installs the RenderWare implementations (behaviour inferred), sets the screen size and fills in
 * the project file's tags. */
void InitLibraryRW(f32 width, f32 height) {
    static CPlatformRWDerived platform;
    SetPlatform(&platform);
    static CMemoryAllocRW memoryAlloc;
    SetMemoryAlloc(&memoryAlloc);
    InitLibrary();
    static CFileSystemRW fileSystem;
    SetFileSystem(&fileSystem);
    static CTexListRW texListRW;
    static CTexListRW2 texListRW2;
    RegisterTexList(&texListRW);
    RegisterTexList(&texListRW2);
    SetScreenSize(width, height);

    g_csdFileHeaderTag = 'NGIF';
    lbl_805859E4 = 'NGTL';
    lbl_805859E8 = 'NGOB';
    lbl_805859EC = 'NGMO';
    lbl_805859F0 = 'NGMM';
    lbl_805859F4 = 'NGMC';
    lbl_805859F8 = 'NGML';
    lbl_805859FC = 'NGMA';
    lbl_80585A00 = 'NGLI';
    lbl_80585A04 = 'NGCA';
    lbl_80585A08 = 'NGMT';
    lbl_80585A0C = 'NGNN';
    lbl_80585A10 = 'NOF0';
    g_csdEndChunkTag = 'NEND';
}

int CPlatformRWDerived::IsBigEndian() {
    return 1;
}

CPlatformRWDerived::~CPlatformRWDerived() {}

} // namespace CSD
} // namespace Chao
