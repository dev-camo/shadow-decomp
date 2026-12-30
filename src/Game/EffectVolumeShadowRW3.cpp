/* RW3 VolumeShadow rendering routines (file name inferred from Effect::RW3::VolumeShadow). */
/* Matching workaround: <cmath> is included as in EffectBlurRW3.cpp. */
#include <cmath>
#include "Game/EffectVolumeShadowRW3.h"
#include "Game/EffectSystemRW3.h"
#include <dolphin/gx/GXPixel.h>
#include <cstdint>

namespace Effect {
namespace RW3 {

void EffectManagerRW3::DrawVolumeShadow(RpClump *clump, bool add, int overlapMax,
                                        const RwRGBA &color) {
    if (m_volumeShadow != 0) {
        m_volumeShadow->Draw(clump, add, overlapMax, color);
    }
}

void VolumeShadow::BeginFrontFacePass() {
    if (m_shadowRaster == 0) {
        return;
    }
    if (m_sceneRaster == 0) {
        return;
    }
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (system == 0) {
        return;
    }
    m_camera = system->GetCamera();
    if (m_camera == 0) {
        return;
    }
    m_cameraRaster = m_camera->frameBuffer;
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &m_srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &m_dstBlend);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &m_vertexAlpha);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &m_zTest);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &m_zWrite);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE, &m_fog);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &m_filter);
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &m_shadeMode);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &m_cullMode);

    RwInt16 xOffset;
    RwInt16 yOffset;
    RwRasterGetOffset(m_cameraRaster, &xOffset, &yOffset);
    RwRect rect;
    rect.x = xOffset;
    rect.y = yOffset;
    rect.w = m_cameraRaster->width;
    rect.h = m_cameraRaster->height;
    RwRasterSubRaster(m_shadowRaster, m_shadowRaster->parent, &rect);
    RwRasterSubRaster(m_sceneRaster, m_sceneRaster->parent, &rect);

    RwRaster *parent = m_cameraRaster->parent;
    unsigned int parentWidth = parent->width;
    unsigned int parentHeight = parent->height;
    float u[2] = {0.0f, 0.0f};
    u[0] = (0.5f + static_cast<float>(xOffset)) / parentWidth;
    u[1] = (0.5f + static_cast<float>(xOffset + rect.w)) / parentWidth;
    float v[2] = {0.0f, 0.0f};
    v[0] = (0.5f + static_cast<float>(yOffset)) / parentHeight;
    v[1] = (0.5f + static_cast<float>(yOffset + rect.h)) / parentHeight;

    m_vertices[0].x = 0.0f;
    m_vertices[0].y = 0.0f;
    m_vertices[0].u = u[0];
    m_vertices[0].v = v[0];
    m_vertices[1].x = 0.0f;
    m_vertices[1].y = rect.h;
    m_vertices[1].u = u[0];
    m_vertices[1].v = v[1];
    m_vertices[2].x = rect.w;
    m_vertices[2].y = 0.0f;
    m_vertices[2].u = u[1];
    m_vertices[2].v = v[0];
    m_vertices[3].x = rect.w;
    m_vertices[3].y = rect.h;
    m_vertices[3].u = u[1];
    m_vertices[3].v = v[1];

    RwGameCubeCameraTextureFlush(m_sceneRaster, FALSE);
    RwRGBA clearColor = {0, 0, 0, 0};
    RwCameraClear(m_camera, &clearColor, rwCAMERACLEARIMAGE);
    if (RwCameraBeginUpdate(m_camera) != 0) {
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));
        RwRenderStateSet(rwRENDERSTATESHADEMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwSHADEMODEFLAT)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLBACK)));
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwCameraEndUpdate(m_camera);
    }
}

void VolumeShadow::BeginBackFacePass() {
    if (m_camera == 0) {
        return;
    }
    if (m_shadowRaster == 0) {
        return;
    }
    if (m_sceneRaster == 0) {
        return;
    }
    if (RwCameraBeginUpdate(m_camera) != 0) {
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLFRONT)));
        if (m_debug) {
            RwRenderStateSet(rwRENDERSTATESRCBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
            RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        } else {
            GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_SET);
        }
        RwCameraEndUpdate(m_camera);
    }
}

void VolumeShadow::EndPass(bool add, int overlapMax, const RwRGBA &color) {
    if (m_camera == 0) {
        return;
    }
    if (m_shadowRaster == 0) {
        return;
    }
    if (m_sceneRaster == 0) {
        return;
    }
    for (int i = 0; i < 4; ++i) {
        m_vertices[i].r = 255;
        m_vertices[i].g = 255;
        m_vertices[i].b = 255;
        m_vertices[i].a = 255;
    }
    RwGameCubeCameraTextureFlush(m_shadowRaster, FALSE);
    if (RwCameraBeginUpdate(m_camera) != 0) {
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_shadowRaster->parent);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        if (!m_debug) {
            for (int i = overlapMax; i != 0; i /= 2) {
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
            }
        }
        RwCameraEndUpdate(m_camera);
    }
    RwGameCubeCameraTextureFlush(m_shadowRaster, FALSE);
    if (RwCameraBeginUpdate(m_camera) != 0) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_sceneRaster->parent);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
        RwCameraEndUpdate(m_camera);
    }
    int alpha = color.alpha;
    for (int i = 0; i < 4; ++i) {
        m_vertices[i].r = color.red;
        m_vertices[i].g = color.green;
        m_vertices[i].b = color.blue;
        m_vertices[i].a = alpha;
    }
    if (RwCameraBeginUpdate(m_camera) != 0) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_shadowRaster->parent);
        if (add || m_debug) {
            RwRenderStateSet(rwRENDERSTATESRCBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
            RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        } else {
            GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_SET);
        }
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
        // A failed begin-update leaves the earlier state changes unrestored in the original.
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(m_srcBlend)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(m_dstBlend)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(m_vertexAlpha)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(m_zTest)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(m_zWrite)));
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(m_fog)));
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(m_filter)));
        RwRenderStateSet(rwRENDERSTATESHADEMODE,
                         reinterpret_cast<void *>(std::uintptr_t(m_shadeMode)));
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(m_cullMode)));
        RwCameraEndUpdate(m_camera);
    }
}

void VolumeShadow::Draw(RpClump *clump, bool add, int overlapMax, const RwRGBA &color) {
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (system == 0) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (camera == 0) {
        return;
    }
    BeginFrontFacePass();
    if (RwCameraBeginUpdate(camera) != 0) {
        RpClumpRender(clump);
        RwCameraEndUpdate(camera);
    }
    BeginBackFacePass();
    if (RwCameraBeginUpdate(camera) != 0) {
        RpClumpRender(clump);
        RwCameraEndUpdate(camera);
    }
    EndPass(add, overlapMax, color);
}

} // namespace RW3
} // namespace Effect
