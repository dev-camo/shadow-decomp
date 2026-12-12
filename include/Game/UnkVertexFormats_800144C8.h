#ifndef GAME_UNKVERTEXFORMATS_800144C8_H
#define GAME_UNKVERTEXFORMATS_800144C8_H

#include <rw/rpworld.h>
#include "Game/Singleton.h"
#include "layout_check.h"

/* Two GameCube vertex formats that the game attaches to the geometries of some clumps
 * (placeholder name, after its accessor at USA (GUPE8P) 0x800144C8; no RTTI). Its only instance
 * is the static object that the accessor, a Singleton<T, CreateStatic<T> >::Instance copy in
 * Game/ResourceOneFile.cpp, creates on first use. Both formats have 32-bit float positions,
 * signed 8-bit normals, one set of 32-bit float texture coordinates with 6 fractional bits and
 * RGBA4 colours; the first
 * also gives its positions 6 fractional bits (the GX types are inferred, as in Rw). */
class UnkVertexFormats_800144C8 {
  public:
    UnkVertexFormats_800144C8();
    /* Does nothing: the formats are not released. */
    ~UnkVertexFormats_800144C8();

    /* Attaches format index to the geometry of every atomic of clump; nothing when clump is null
     * (name inferred). index is not checked: the kept callers pass 0. */
    void AttachToClump(RpClump *clump, int index);

  private:
    /* 0x00 */ RpGameCubeVertexFormat m_formats[2];
};
CHECK_SIZEOF(UnkVertexFormats_800144C8, 0x30);

typedef Sonicteam::System::Singleton<UnkVertexFormats_800144C8,
                                     Sonicteam::System::CreateStatic<UnkVertexFormats_800144C8> >
    UnkVertexFormatsSingleton_800144C8;

#endif
