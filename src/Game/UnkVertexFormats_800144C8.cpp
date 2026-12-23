/* UnkVertexFormats_800144C8 (see Game/UnkVertexFormats_800144C8.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/UnkVertexFormats_800144C8.h"
#include <dolphin/gx/GXEnum.h>

static RpAtomic *AttachFormat(RpAtomic *atomic, void *format);

UnkVertexFormats_800144C8::UnkVertexFormats_800144C8() {
    RpGameCubeVertexFormat *format = &m_formats[0];
    fn_80462FAC(format);
    fn_80462F7C(format, rpF32, 6);
    fn_80462F88(format, rpS8, 0);
    fn_80462F94(format, rwTEXTURECOORDINATEINDEX0, rpF32, 6);
    fn_80462FA4(format, rpRGBA4);

    format = &m_formats[1];
    fn_80462FAC(format);
    fn_80462F7C(format, rpF32, 0);
    fn_80462F88(format, rpS8, 0);
    fn_80462F94(format, rwTEXTURECOORDINATEINDEX0, rpF32, 6);
    fn_80462FA4(format, rpRGBA4);
}

UnkVertexFormats_800144C8::~UnkVertexFormats_800144C8() {}

void UnkVertexFormats_800144C8::AttachToClump(RpClump *clump, int index) {
    if (clump != 0) {
        fn_80456C54(clump, AttachFormat, &m_formats[index]);
    }
}

/* The atomic callback of AttachToClump: attaches format to the atomic's geometry, which it does
 * not check for null (name inferred). */
static RpAtomic *AttachFormat(RpAtomic *atomic, void *format) {
    fn_80463104(atomic->geometry, static_cast<RpGameCubeVertexFormat *>(format));
    return atomic;
}
