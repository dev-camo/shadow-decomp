/* RW3 ScreenColor screen-effect methods (file name inferred from Effect::RW3::ScreenColor). */
/* Matching workaround: <cmath> is included as in EffectBlurRW3.cpp. */
#include <cmath>
#include "Game/Effect/EffectScreenColorRW3.h"
#include "Game/Effect/EffectSystemRW3.h"
#include <cstdint>

namespace Effect {
namespace RW3 {

void EffectManagerRW3::CreateScreenColor(const ScreenColorParam *parameters) {
    m_screenColor = new ScreenColor(this, parameters);
}

void EffectManagerRW3::DestroyScreenColor() {
    if (m_screenColor) {
        delete m_screenColor;
        m_screenColor = 0;
    }
}

void EffectManagerRW3::DrawScreenColor() {
    if (m_screenColor) {
        m_screenColor->Draw();
    }
}

void EffectManagerRW3::SetScreenColorParam(const ScreenColorParam &parameters) {
    if (m_screenColor) {
        m_screenColor->SetParam(parameters);
    }
}

ScreenColorParam EffectManagerRW3::GetScreenColorParam() {
    if (m_screenColor) {
        return m_screenColor->GetParam();
    }
    ScreenColorParam result;
    return result;
}

ScreenColor::ScreenColor(EffectManagerRW3 *manager, const ScreenColorParam *parameters)
    : m_manager(manager) {
    //! @bug The original early returns at USA (GUPE8P) 0x80438740 / 0x80438760 (Japan (GUPJ8P)
    //! 0x80438D80 / 0x80438DA0, PAL (GUPP8P) 0x80439790 / 0x804397B0) leave m_raster and
    //! m_ownedRaster uninitialized; ~ScreenColor reads m_ownedRaster and Draw checks m_raster.
    //! Portable builds clear both pointers before checking system and camera.
#ifndef SHADOW_MATCHING
    m_raster = 0;
    m_ownedRaster = 0;
#endif
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (!camera) {
        return;
    }
    RwRect rect = {0, 0, camera->frameBuffer->width, camera->frameBuffer->height};
    RwRaster *raster = manager->GetRaster();
    if (raster) {
        m_raster = raster;
        m_ownedRaster = 0;
    } else {
        m_raster = m_ownedRaster = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERATEXTURE);
        RwRasterSubRaster(
            m_ownedRaster,
            RwRasterCreate(rect.w, rect.h, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888),
            &rect);
    }
    RwReal recipZ = 1.0f / camera->nearPlane;
    m_vertices[0].z = RwIm2DGetNearScreenZ();
    RwIm2DVertexSetCameraZ(&m_vertices[0], camera->nearPlane);
    RwIm2DVertexSetRecipCameraZ(&m_vertices[0], recipZ);
    m_vertices[1].z = RwIm2DGetNearScreenZ();
    RwIm2DVertexSetCameraZ(&m_vertices[1], camera->nearPlane);
    RwIm2DVertexSetRecipCameraZ(&m_vertices[1], recipZ);
    m_vertices[2].z = RwIm2DGetNearScreenZ();
    RwIm2DVertexSetCameraZ(&m_vertices[2], camera->nearPlane);
    RwIm2DVertexSetRecipCameraZ(&m_vertices[2], recipZ);
    m_vertices[3].z = RwIm2DGetNearScreenZ();
    RwIm2DVertexSetCameraZ(&m_vertices[3], camera->nearPlane);
    RwIm2DVertexSetRecipCameraZ(&m_vertices[3], recipZ);
    RwIm2DVertexSetIntRGBA(&m_vertices[0], 0xFF, 0xFF, 0xFF, 0xFF);
    RwIm2DVertexSetIntRGBA(&m_vertices[1], 0xFF, 0xFF, 0xFF, 0xFF);
    RwIm2DVertexSetIntRGBA(&m_vertices[2], 0xFF, 0xFF, 0xFF, 0xFF);
    RwIm2DVertexSetIntRGBA(&m_vertices[3], 0xFF, 0xFF, 0xFF, 0xFF);
    if (parameters) {
        SetParam(parameters);
    }
}

void ScreenColor::SetParam(const ScreenColorParam *parameters) {
    if (parameters) {
        m_parameters = *parameters;
    }
}

void ScreenColor::SetParam(const ScreenColorParam &parameters) {
    m_parameters = parameters;
}

ScreenColorParam ScreenColor::GetParam() {
    return m_parameters;
}

void ScreenColor::Draw() {
    if (!m_parameters.m_enable && !m_parameters.m_inverse) {
        return;
    }
    if (!m_raster) {
        return;
    }
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (!camera) {
        return;
    }
    RwRaster *cameraRaster = camera->frameBuffer;
    RwInt32 srcBlend;
    RwInt32 dstBlend;
    RwBool vertexAlpha;
    RwBool zTest;
    RwBool zWrite;
    RwBool fog;
    RwInt32 filter;
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &dstBlend);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlpha);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTest);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fog);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &filter);
    RwInt16 xOffset;
    RwInt16 yOffset;
    RwRasterGetOffset(cameraRaster, &xOffset, &yOffset);
    RwRect rect;
    rect.x = xOffset;
    rect.y = yOffset;
    rect.w = cameraRaster->width;
    rect.h = cameraRaster->height;
    RwRasterSubRaster(m_raster, m_raster->parent, &rect);
#ifdef PLATFORM_PS2
    RwRaster *parent = GetSkyDrawRaster();
#else
    RwRaster *parent = cameraRaster->parent;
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
    RpSkyTexCacheRasterLock(m_raster->parent, TRUE);
#endif
    if (m_parameters.m_enable &&
        (m_parameters.m_vertexColor.red != 0xFF || m_parameters.m_vertexColor.green != 0xFF ||
         m_parameters.m_vertexColor.blue != 0xFF || m_parameters.m_bgColor.alpha != 0)) {
#ifdef PLATFORM_PS2
        camera->frameBuffer = m_raster;
        RwRGBA clear = {0, 0, 0, 0};
        clear.red = m_parameters.m_bgColor.red;
        clear.green = m_parameters.m_bgColor.green;
        clear.blue = m_parameters.m_bgColor.blue;
        clear.alpha = m_parameters.m_bgColor.alpha;
        RwCameraClear(camera, &clear, rwCAMERACLEARIMAGE);
        RwIm2DVertexSetIntRGBA(&m_vertices[0], m_parameters.m_vertexColor.red,
                               m_parameters.m_vertexColor.green, m_parameters.m_vertexColor.blue,
                               m_parameters.m_vertexColor.alpha);
        RwIm2DVertexSetIntRGBA(&m_vertices[1], m_parameters.m_vertexColor.red,
                               m_parameters.m_vertexColor.green, m_parameters.m_vertexColor.blue,
                               m_parameters.m_vertexColor.alpha);
        RwIm2DVertexSetIntRGBA(&m_vertices[2], m_parameters.m_vertexColor.red,
                               m_parameters.m_vertexColor.green, m_parameters.m_vertexColor.blue,
                               m_parameters.m_vertexColor.alpha);
        RwIm2DVertexSetIntRGBA(&m_vertices[3], m_parameters.m_vertexColor.red,
                               m_parameters.m_vertexColor.green, m_parameters.m_vertexColor.blue,
                               m_parameters.m_vertexColor.alpha);
        if (RwCameraBeginUpdate(camera)) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, parent);
            RwRenderStateSet(rwRENDERSTATESRCBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVDESTALPHA)));
            RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDDESTALPHA)));
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(TRUE)));
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                             reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
            RwCameraEndUpdate(camera);
        }
        camera->frameBuffer = cameraRaster;
        if (RwCameraBeginUpdate(camera)) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_raster->parent);
            RwRenderStateSet(rwRENDERSTATESRCBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
            RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
            RwCameraEndUpdate(camera);
        }
#else
        if (RwCameraBeginUpdate(camera)) {
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(TRUE)));
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                             reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));
            RwCameraEndUpdate(camera);
        }
        if (m_parameters.m_vertexColor.red != 0xFF || m_parameters.m_vertexColor.green != 0xFF ||
            m_parameters.m_vertexColor.blue != 0xFF) {
            RwGameCubeCameraTextureFlush(m_raster, FALSE);
            RwIm2DVertexSetIntRGBA(
                &m_vertices[0], m_parameters.m_vertexColor.red, m_parameters.m_vertexColor.green,
                m_parameters.m_vertexColor.blue, m_parameters.m_vertexColor.alpha);
            RwIm2DVertexSetIntRGBA(
                &m_vertices[1], m_parameters.m_vertexColor.red, m_parameters.m_vertexColor.green,
                m_parameters.m_vertexColor.blue, m_parameters.m_vertexColor.alpha);
            RwIm2DVertexSetIntRGBA(
                &m_vertices[2], m_parameters.m_vertexColor.red, m_parameters.m_vertexColor.green,
                m_parameters.m_vertexColor.blue, m_parameters.m_vertexColor.alpha);
            RwIm2DVertexSetIntRGBA(
                &m_vertices[3], m_parameters.m_vertexColor.red, m_parameters.m_vertexColor.green,
                m_parameters.m_vertexColor.blue, m_parameters.m_vertexColor.alpha);
            if (RwCameraBeginUpdate(camera)) {
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_raster->parent);
                RwRenderStateSet(rwRENDERSTATESRCBLEND,
                                 reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
                RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                                 reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
                RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                                 reinterpret_cast<void *>(std::uintptr_t(TRUE)));
                RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                                 reinterpret_cast<void *>(std::uintptr_t(FALSE)));
                RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                                 reinterpret_cast<void *>(std::uintptr_t(FALSE)));
                RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                                 reinterpret_cast<void *>(std::uintptr_t(FALSE)));
                RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                                 reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
                RwCameraEndUpdate(camera);
            }
        }
        if (m_parameters.m_bgColor.alpha != 0) {
            RwIm2DVertexSetIntRGBA(&m_vertices[0], m_parameters.m_bgColor.red,
                                   m_parameters.m_bgColor.green, m_parameters.m_bgColor.blue,
                                   m_parameters.m_bgColor.alpha);
            RwIm2DVertexSetIntRGBA(&m_vertices[1], m_parameters.m_bgColor.red,
                                   m_parameters.m_bgColor.green, m_parameters.m_bgColor.blue,
                                   m_parameters.m_bgColor.alpha);
            RwIm2DVertexSetIntRGBA(&m_vertices[2], m_parameters.m_bgColor.red,
                                   m_parameters.m_bgColor.green, m_parameters.m_bgColor.blue,
                                   m_parameters.m_bgColor.alpha);
            RwIm2DVertexSetIntRGBA(&m_vertices[3], m_parameters.m_bgColor.red,
                                   m_parameters.m_bgColor.green, m_parameters.m_bgColor.blue,
                                   m_parameters.m_bgColor.alpha);
            if (RwCameraBeginUpdate(camera)) {
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
                RwRenderStateSet(rwRENDERSTATESRCBLEND,
                                 reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
                RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                                 reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVSRCALPHA)));
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
                RwCameraEndUpdate(camera);
            }
        }
#endif
    }
    if (m_parameters.m_inverse) {
#ifdef PLATFORM_PS2
        camera->frameBuffer = m_raster;
        RwRGBA clear = {0xFF, 0xFF, 0xFF, 0xFF};
        RwCameraClear(camera, &clear, rwCAMERACLEARIMAGE);
        if (RwCameraBeginUpdate(camera)) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, parent);
            /* PS2 GS ALPHA_1 value 0x800000A1 subtracts the source image from the cleared white
             * raster: (Cd - Cs) * 1.0 + 0 (SLUS_212.61 0x5CF558..0x5CF564). */
            RpSkyRenderStateSet(2, reinterpret_cast<void *>(std::uintptr_t(0x800000A1)));
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(TRUE)));
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                             reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
            RwCameraEndUpdate(camera);
        }
        camera->frameBuffer = cameraRaster;
        if (RwCameraBeginUpdate(camera)) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_raster->parent);
            RwRenderStateSet(rwRENDERSTATESRCBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
            RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
            RwCameraEndUpdate(camera);
        }
#else
        RwIm2DVertexSetIntRGBA(&m_vertices[0], 0xFF, 0xFF, 0xFF, 0xFF);
        RwIm2DVertexSetIntRGBA(&m_vertices[1], 0xFF, 0xFF, 0xFF, 0xFF);
        RwIm2DVertexSetIntRGBA(&m_vertices[2], 0xFF, 0xFF, 0xFF, 0xFF);
        RwIm2DVertexSetIntRGBA(&m_vertices[3], 0xFF, 0xFF, 0xFF, 0xFF);
        if (RwCameraBeginUpdate(camera)) {
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
            RwRenderStateSet(rwRENDERSTATESRCBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVDESTCOLOR)));
            RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
            RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(TRUE)));
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                             reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
            RwCameraEndUpdate(camera);
        }
#endif
    }
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, reinterpret_cast<void *>(std::uintptr_t(srcBlend)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(dstBlend)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(vertexAlpha)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(zTest)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(zWrite)));
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(fog)));
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(filter)));
        RwCameraEndUpdate(camera);
    }
#ifdef PLATFORM_PS2
    RpSkyTexCacheRasterLock(m_raster->parent, FALSE);
#endif
}

} // namespace RW3
} // namespace Effect
