/* UnkVertexFormats_800144C8 (see Game/UnkVertexFormats_800144C8.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/UnkVertexFormats_800144C8.h"
#include <dolphin/gx/GXEnum.h>

static RpAtomic *AttachFormat(RpAtomic *atomic, void *format);

UnkVertexFormats_800144C8::UnkVertexFormats_800144C8() {
    RpGameCubeVertexFormat *format = &m_formats[0];
    RpGameCubeVtxFmtInit(format);
    RpGameCubeVtxFmtSetPosition(format, rpF32, 6);
    RpGameCubeVtxFmtSetNormal(format, rpS8, 0);
    RpGameCubeVtxFmtSetTexCoord(format, rwTEXTURECOORDINATEINDEX0, rpF32, 6);
    RpGameCubeVtxFmtSetPreLight(format, rpRGBA4);

    format = &m_formats[1];
    RpGameCubeVtxFmtInit(format);
    RpGameCubeVtxFmtSetPosition(format, rpF32, 0);
    RpGameCubeVtxFmtSetNormal(format, rpS8, 0);
    RpGameCubeVtxFmtSetTexCoord(format, rwTEXTURECOORDINATEINDEX0, rpF32, 6);
    RpGameCubeVtxFmtSetPreLight(format, rpRGBA4);
}

UnkVertexFormats_800144C8::~UnkVertexFormats_800144C8() {}

void UnkVertexFormats_800144C8::AttachToClump(RpClump *clump, int index) {
    if (clump != 0) {
        RpClumpForAllAtomics(clump, AttachFormat, &m_formats[index]);
    }
}

/* The atomic callback of AttachToClump: attaches format to the atomic's geometry, which it does
 * not check for null (name inferred). */
static RpAtomic *AttachFormat(RpAtomic *atomic, void *format) {
    RpGameCubeGeometrySetVtxFmt(atomic->geometry, static_cast<RpGameCubeVertexFormat *>(format));
    return atomic;
}
