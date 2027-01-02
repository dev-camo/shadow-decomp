/* RW3 VolumeShadow rendering routines (file name inferred from Effect::RW3::VolumeShadow). */
/* Matching workaround: <cmath> is included as in EffectBlurRW3.cpp. */
#include <cmath>
#include "Game/Effect/EffectVolumeShadowRW3.h"
#include "Game/Effect/EffectSystemRW3.h"
#ifndef PLATFORM_PS2
#include <dolphin/gx/GXPixel.h>
#endif
#include <cstdint>

namespace Effect {
namespace RW3 {

void EffectManagerRW3::DrawVolumeShadow(RpClump *clump, bool add, int overlapMax,
                                        const RwRGBA &color) {
    if (m_volumeShadow) {
        m_volumeShadow->Draw(clump, add, overlapMax, color);
    }
}

void VolumeShadow::BeginFrontFacePass() {
    if (!m_shadowRaster) {
        return;
    }
#ifndef PLATFORM_PS2
    if (!m_sceneRaster) {
        return;
    }
#endif
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    m_camera = system->GetCamera();
    if (!m_camera) {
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
#ifdef PLATFORM_PS2
    RwRaster *parent = GetSkyDisplayRaster();
#else
    RwRasterSubRaster(m_sceneRaster, m_sceneRaster->parent, &rect);
    RwRaster *parent = m_cameraRaster->parent;
#endif
    unsigned int parentWidth = parent->width;
    unsigned int parentHeight = parent->height;
    float u[2] = {(0.5f + xOffset) / parentWidth, (0.5f + (xOffset + rect.w)) / parentWidth};
    float v[2] = {(0.5f + yOffset) / parentHeight, (0.5f + (yOffset + rect.h)) / parentHeight};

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

#ifdef PLATFORM_PS2
    m_camera->frameBuffer = m_shadowRaster;
    RpSkyTexCacheRasterLock(m_shadowRaster->parent, TRUE);
#else
    RwGameCubeCameraTextureFlush(m_sceneRaster, FALSE);
#endif
    RwRGBA clearColor = {0, 0, 0, 0};
    RwCameraClear(m_camera, &clearColor, rwCAMERACLEARIMAGE);
    if (RwCameraBeginUpdate(m_camera)) {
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
    if (!m_camera) {
        return;
    }
    if (!m_shadowRaster) {
        return;
    }
#ifdef PLATFORM_PS2
    m_camera->frameBuffer = m_shadowRaster;
#else
    if (!m_sceneRaster) {
        return;
    }
#endif
    if (RwCameraBeginUpdate(m_camera)) {
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLFRONT)));
        if (m_debug) {
            RwRenderStateSet(rwRENDERSTATESRCBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
            RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        } else {
#ifdef PLATFORM_PS2
            /* PS2 GS ALPHA_1 value 0x800000A1 subtracts the back-face pass from the shadow
             * raster: (Cd - Cs) * 1.0 + 0 (SLUS_212.61 0x5C8264..0x5C8270). */
            RpSkyRenderStateSet(2, reinterpret_cast<void *>(std::uintptr_t(0x800000A1)));
#else
            GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_SET);
#endif
        }
        RwCameraEndUpdate(m_camera);
    }
}

void VolumeShadow::EndPass(bool add, int overlapMax, const RwRGBA &color) {
    if (!m_camera) {
        return;
    }
    if (!m_shadowRaster) {
        return;
    }
#ifndef PLATFORM_PS2
    if (!m_sceneRaster) {
        return;
    }
#endif
    int i;
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&m_vertices[i], 255, 255, 255, 255);
    }
#ifndef PLATFORM_PS2
    RwGameCubeCameraTextureFlush(m_shadowRaster, FALSE);
#endif
    if (RwCameraBeginUpdate(m_camera)) {
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_shadowRaster->parent);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        if (!m_debug) {
            for (i = overlapMax; i != 0; i /= 2) {
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
            }
        }
        RwCameraEndUpdate(m_camera);
    }
#ifdef PLATFORM_PS2
    m_camera->frameBuffer = m_cameraRaster;
#else
    RwGameCubeCameraTextureFlush(m_shadowRaster, FALSE);
    if (RwCameraBeginUpdate(m_camera)) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_sceneRaster->parent);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
        RwCameraEndUpdate(m_camera);
    }
#endif
    unsigned int alpha = color.alpha;
    for (i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&m_vertices[i], color.red, color.green, color.blue, alpha);
    }
    if (RwCameraBeginUpdate(m_camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_shadowRaster->parent);
        if (add || m_debug) {
            RwRenderStateSet(rwRENDERSTATESRCBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
            RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        } else {
#ifdef PLATFORM_PS2
            /* PS2 GS ALPHA_1 value 0x800000A1 subtracts the shadow raster from the framebuffer:
             * (Cd - Cs) * 1.0 + 0 (SLUS_212.61 0x5C8864..0x5C8870). */
            RpSkyRenderStateSet(2, reinterpret_cast<void *>(std::uintptr_t(0x800000A1)));
#else
            GXSetBlendMode(GX_BM_SUBTRACT, GX_BL_ONE, GX_BL_ONE, GX_LO_SET);
#endif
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
#ifdef PLATFORM_PS2
    RpSkyTexCacheRasterLock(m_shadowRaster->parent, FALSE);
#endif
}

void VolumeShadow::Draw(RpClump *clump, bool add, int overlapMax, const RwRGBA &color) {
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (!camera) {
        return;
    }
    BeginFrontFacePass();
    if (RwCameraBeginUpdate(camera)) {
        RpClumpRender(clump);
        RwCameraEndUpdate(camera);
    }
    BeginBackFacePass();
    if (RwCameraBeginUpdate(camera)) {
        RpClumpRender(clump);
        RwCameraEndUpdate(camera);
    }
    EndPass(add, overlapMax, color);
}

} // namespace RW3
} // namespace Effect
