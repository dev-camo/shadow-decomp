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
    g_csdTextureListChunkTag = 'NGTL';
    g_csdObjectChunkTag = 'NGOB';
    g_csdMotionChunkTag = 'NGMO';
    g_csdMorphMotionChunkTag = 'NGMM';
    g_csdCameraMotionChunkTag = 'NGMC';
    g_csdLightMotionChunkTag = 'NGML';
    g_csdMaterialMotionChunkTag = 'NGMA';
    g_csdLightChunkTag = 'NGLI';
    g_csdCameraChunkTag = 'NGCA';
    g_csdMorphTargetChunkTag = 'NGMT';
    g_csdNodeNameChunkTag = 'NGNN';
    g_csdOffsetListChunkTag = 'NOF0';
    g_csdEndChunkTag = 'NEND';
}

int CPlatformRWDerived::IsBigEndian() {
    return 1;
}

CPlatformRWDerived::~CPlatformRWDerived() {}

} // namespace CSD
} // namespace Chao
