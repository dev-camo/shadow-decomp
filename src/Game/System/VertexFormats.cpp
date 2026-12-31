/* VertexFormats (USA (GUPE8P) 0x802E2A2C..0x802E2B98). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/System/VertexFormats.h"

static RpAtomic *AttachFormat(RpAtomic *atomic, void *format);

VertexFormats::VertexFormats() {
    RpGameCubeVtxFmt *format = &m_formats[0];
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

VertexFormats::~VertexFormats() {}

void VertexFormats::AttachToClump(RpClump *clump, int index) {
    if (clump) {
        RpClumpForAllAtomics(clump, AttachFormat, &m_formats[index]);
    }
}

/* The atomic callback of AttachToClump: attaches format to the atomic's geometry, which it does
 * not check for null (name inferred). */
static RpAtomic *AttachFormat(RpAtomic *atomic, void *format) {
    RpGameCubeGeometrySetVtxFmt(atomic->geometry, static_cast<RpGameCubeVtxFmt *>(format));
    return atomic;
}
