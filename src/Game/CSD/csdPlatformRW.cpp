/* RenderWare drawing for Chao::CSD (file name inferred from the platform assertion). */
#include "Game/CSD/CPlatformRW.h"
#include "Game/CSD/MotionPalette.h"
#include "Game/CSD/Screen.h"
#include "Game/CSD/csdBase.h"

namespace Chao {
namespace CSD {

void CPlatformRW::SetBlendMode(int blendMode, const std::int32_t *values, int valueCount) {
    int srcBlend;
    int destBlend;

    //! @bug An unsupported first element can leave the mode at -1. Both state calls then
    //! read unset blend factors. Portable builds default to normal alpha blending (mode 1).
#ifndef SHADOW_MATCHING
    srcBlend = rwBLENDSRCALPHA;
    destBlend = rwBLENDINVSRCALPHA;
#endif
    switch (blendMode) {
    case 0:
        srcBlend = rwBLENDSRCALPHA;
        destBlend = rwBLENDONE;
        break;
    case 1:
        srcBlend = rwBLENDSRCALPHA;
        destBlend = rwBLENDINVSRCALPHA;
        break;
    }
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)destBlend);
}

void CPlatformRW::fn_803632A0(int mode, const std::int32_t *values, int valueCount) {
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)(mode == 1 ? 1 : 0));
}

void CPlatformRW::DrawPrimitive2D(const Vertex *vertices, int vertexCount,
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
        out.emissiveColor.red = in.color >> 24;
        out.emissiveColor.green = in.color >> 16;
        out.emissiveColor.blue = in.color >> 8;
        out.emissiveColor.alpha = in.color;
        out.u = in.texCoord.u;
        out.v = in.texCoord.v;
    }
    RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, vertexCount);
}

void CPlatformRW::fn_80363198(int mode, const std::int32_t *values, int valueCount) {
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)(mode == 1 ? 1 : 0));
}

void CPlatformRW::fn_803630C8(const PlainVertex *vertices, int vertexCount,
                              const std::int32_t *values, int valueCount) {
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
    if (vertexCount > VERTEX_BUFFER_SIZE) {
        return;
    }
    /* Matching workaround: use the validated RenderWare count for the loop and draw call.
     * With vertexCount directly or a mutable count, fn_803630C8 moves the count to r5 after
     * the loop instead of before it (27 words differ). Revisit if the draw signature changes. */
    const RwInt32 count = vertexCount;
    for (int i = 0; i < count; i++) {
        RwIm2DVertex &out = m_vertices[i];
        const PlainVertex &in = vertices[i];
        out.x = in.position.x;
        out.y = in.position.y;
        out.emissiveColor.red = in.color >> 24;
        out.emissiveColor.green = in.color >> 16;
        out.emissiveColor.blue = in.color >> 8;
        out.emissiveColor.alpha = in.color;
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
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)0);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)0);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
    /* The original keeps an empty counted loop of four whose body compiled to nothing. */
    for (int i = 0; i < 4; i++) {
    }
}

void CPlatformRW::OnEnd() {
    RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)m_savedSrcBlend);
    RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)m_savedDestBlend);
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)m_savedVertexAlpha);
    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)m_savedZWrite);
    RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)m_savedZTest);
    RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)m_savedCullMode);
    RwTexDictionarySetCurrent(m_savedDictionary);
}

} // namespace CSD
} // namespace Chao
