/* csdPlatformRW.cpp (original name from the assertions of the PS2 release (SLUS-21261)): the
 * library's drawing with RenderWare. */
#include "Game/CSD/csdPlatformRW.h"
#include <cstdint>
#include "Game/CSD/csdMotionPalette.h"
#include "Game/CSD/Screen.h"
#include "Game/CSD/csdBase.h"

namespace Chao {
namespace CSD {

void CPlatformRW::SetBlendMode(int blendMode, const std::int32_t *values, int valueCount) {
    int srcBlend;
    int destBlend;

    //! @bug An unsupported first element can leave the mode at -1. Both state calls then
    //! read unset blend factors. Portable builds default to normal alpha blending
    //! (BLEND_MODE_ALPHA).
#ifndef SHADOW_MATCHING
    srcBlend = rwBLENDSRCALPHA;
    destBlend = rwBLENDINVSRCALPHA;
#endif
    switch (blendMode) {
    case BLEND_MODE_ADD:
        srcBlend = rwBLENDSRCALPHA;
        destBlend = rwBLENDONE;
        break;
    case BLEND_MODE_ALPHA:
        srcBlend = rwBLENDSRCALPHA;
        destBlend = rwBLENDINVSRCALPHA;
        break;
    }
    RwRenderStateSet(rwRENDERSTATESRCBLEND, reinterpret_cast<void *>(std::uintptr_t(srcBlend)));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, reinterpret_cast<void *>(std::uintptr_t(destBlend)));
}

void CPlatformRW::BeginDrawPrimitive2D(int mode, const std::int32_t *values, int valueCount) {
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(mode == 1 ? TRUE : FALSE)));
}

void CPlatformRW::DrawPrimitive2D(const Vertex *vertices, std::int32_t vertexCount,
                                  const std::int32_t *values, int valueCount) {
    if (vertexCount > VERTEX_BUFFER_SIZE) {
        PrintError("libcsd_rw ASSERT: CPlatformRW::DrawPrimitive2D VERTEX_BUFFER_SIZE over\n");
        return;
    }
    for (int i = 0; i < vertexCount; i++) {
        RwIm2DVertex &out = m_vertices[i];
        const Vertex &in = vertices[i];
        out.x = in.position.x;
        out.y = in.position.y;
        out.r = in.color >> 24;
        out.g = in.color >> 16;
        out.b = in.color >> 8;
        out.a = in.color;
        out.u = in.texCoord.u;
        out.v = in.texCoord.v;
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, vertexCount);
}

void CPlatformRW::BeginDrawPlainPrimitive2D(int mode, const std::int32_t *values, int valueCount) {
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(mode == 1 ? TRUE : FALSE)));
}

void CPlatformRW::DrawPlainPrimitive2D(const PlainVertex *vertices, std::int32_t vertexCount,
                                       const std::int32_t *values, int valueCount) {
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    if (vertexCount > VERTEX_BUFFER_SIZE) {
        return;
    }
    /* The original converts the count to RenderWare's integer type once, before the loop (USA
     * (GUPE8P) 0x80363134). */
    RwInt32 count = vertexCount;
    for (int i = 0; i < count; i++) {
        RwIm2DVertex &out = m_vertices[i];
        const PlainVertex &in = vertices[i];
        out.x = in.position.x;
        out.y = in.position.y;
        out.r = in.color >> 24;
        out.g = in.color >> 16;
        out.b = in.color >> 8;
        out.a = in.color;
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, count);
}

void CPlatformRW::OnBegin() {
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &m_savedSrcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &m_savedDestBlend);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &m_savedVertexAlpha);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &m_savedZWrite);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &m_savedZTest);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &m_savedCullMode);
    m_savedDictionary = RwTexDictionaryGetCurrent();
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
    /* On the GameCube the macro is empty, but the loop stays. The North American Xbox release
     * (0x2B2940) and the PS2 release (SLUS-21261, 0x162540) store 1.0 in each vertex here. */
    for (int i = 0; i < VERTEX_BUFFER_SIZE; i++) {
        RwIm2DVertexSetRecipCameraZ(&m_vertices[i], 1.0f);
    }
}

void CPlatformRW::OnEnd() {
    RwRenderStateSet(rwRENDERSTATESRCBLEND,
                     reinterpret_cast<void *>(std::uintptr_t(m_savedSrcBlend)));
    RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                     reinterpret_cast<void *>(std::uintptr_t(m_savedDestBlend)));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(m_savedVertexAlpha)));
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(m_savedZWrite)));
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(m_savedZTest)));
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     reinterpret_cast<void *>(std::uintptr_t(m_savedCullMode)));
    RwTexDictionarySetCurrent(m_savedDictionary);
}

} // namespace CSD
} // namespace Chao
