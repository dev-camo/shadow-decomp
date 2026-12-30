#ifndef GAME_CSD_CSDTEXLISTRW_H
#define GAME_CSD_CSDTEXLISTRW_H

#include <cstdint>
#include <dolphin/types.h>
#include "Game/CSD/csdTexList.h"
#include "Game/CSD/csdBase.h"
#include "rw/rwcore.h"
#include "layout_check.h"

namespace Chao {
namespace CSD {

/* The rasters of a texture dictionary's textures in the order the dictionary lists them (class name
 * inferred). The array is allocated through the library's allocator. The constructor and the
 * destructor are defined in csdTexListRW.cpp. */
class TexArray {
  public:
    TexArray(RwTexDictionary *dict);
    ~TexArray();

    /* The raster of the texture with the number, or null if there is none. */
    RwRaster *Get(int index) const {
        if (index < m_count && m_count != 0) {
            return m_rasters[index];
        }
        return NULL;
    }

    /* 0x0 */ RwRaster **m_rasters;
    /* 0x4 */ int m_count;
};
CHECK_SIZEOF(Chao::CSD::TexArray, 0x8);

/* The texture list of the RenderWare renderer (class name inferred from csdTexListRW.cpp). It loads
 * the texture dictionary of a ".RWT" stream; the texture numbers of the project data index the
 * dictionary's textures.
 *
 * GetType and Create are defined in the two classes. The North American Xbox release has all four
 * (0x2B1B30, 0x2B1BB0, 0x2B1B70 and 0x2B1C30) in front of InitLibraryRW (0x2B1D00), away from Load
 * (0x2B2EC0). The compiler makes the release policy object of each Create in every file that
 * includes this header, and the linker keeps those that are used: one in csdTexListRW.cpp (USA
 * (GUPE8P) 0x80585A28), one in csdTexListRW2.cpp (0x80585B40) and both in csdInitRW.cpp (the 8
 * bytes at 0x80585A30), because InitLibraryRW addresses that file's .bss as one block. */
class CTexListRW : public CTexList {
  public:
    CTexListRW() : m_dict(NULL), m_textures(NULL) {}
    virtual ~CTexListRW();
    virtual u32 GetType() {
        return '.RWT';
    }
    virtual RCPtr<CTexList> Create() {
        return RCPtr<CTexList>(new CTexListRW, RCPtr<CTexList>::DeleteRelease());
    }
    virtual int Load(const void *data, u32 size);
    virtual void SetTexture(int texture, const std::int32_t *values, int valueCount);
    virtual void SetFilter(int texture, int filter, const std::int32_t *values, int valueCount);
    virtual void SetAddressing(int addressU, int addressV, const std::int32_t *values,
                               int valueCount);

    /* 0x08 */ RwTexDictionary *m_dict;
    /* 0x0C */ TexArray *m_textures;
};
CHECK_SIZEOF(Chao::CSD::CTexListRW, 0x10);

/* A second texture list type, registered under the key ".RW2" (class name inferred). Its Load
 * takes a texture dictionary the caller already has (the data argument is the dictionary itself,
 * not a stream) and its destructor leaves the dictionary alone. */
class CTexListRW2 : public CTexListRW {
  public:
    CTexListRW2() {}
    virtual ~CTexListRW2();
    virtual u32 GetType() {
        return '.RW2';
    }
    virtual RCPtr<CTexList> Create() {
        return RCPtr<CTexList>(new CTexListRW2, RCPtr<CTexList>::DeleteRelease());
    }
    virtual int Load(const void *data, u32 size);
};
CHECK_SIZEOF(Chao::CSD::CTexListRW2, 0x10);

/* Sets the library up for RenderWare with a screen of width by height (name from the game's
 * symbol; parameter names inferred). */
void InitLibraryRW(f32 width, f32 height);

} // namespace CSD
} // namespace Chao

#endif
