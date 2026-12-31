#ifndef GAME_SYSTEM_VERTEXFORMATS_H
#define GAME_SYSTEM_VERTEXFORMATS_H

#include <rw/rpworld.h>
#include "Game/System/Singleton.h"
#include "layout_check.h"

/* Two GameCube vertex formats that the game attaches to the geometries of some clumps (name
 * inferred; no RTTI). Its only instance is the static object that the accessor, a Singleton<T,
 * CreateStatic<T> >::Instance copy in ResourceOneFile.cpp, creates on first use. Both formats
 * have 32-bit float positions, signed 8-bit normals, one set of 32-bit float texture coordinates
 * with 6 fractional bits and RGBA4 colours; the first also gives its positions 6 fractional
 * bits. */
class VertexFormats {
  public:
    VertexFormats();
    /* Does nothing: the formats are not released. */
    ~VertexFormats();

    /* Attaches format index to the geometry of every atomic of clump; nothing when clump is null
     * (name inferred). index is not checked: the kept callers pass 0. */
    void AttachToClump(RpClump *clump, int index);

  private:
    /* 0x00 */ RpGameCubeVtxFmt m_formats[2];
};
CHECK_SIZEOF(VertexFormats, 0x30);

typedef Sonicteam::System::Singleton<VertexFormats, Sonicteam::System::CreateStatic<VertexFormats> >
    VertexFormatsSingleton;

#endif
