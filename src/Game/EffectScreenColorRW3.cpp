/* RW3 ScreenColor screen-effect methods (file name inferred from Effect::RW3::ScreenColor). */
/* Matching workaround: <cmath> is included as in EffectBlurRW3.cpp. */
#include <cmath>
#include "Game/EffectScreenColorRW3.h"
#include "Game/EffectSystemRW3.h"
#include <cstdint>

namespace Effect {
namespace RW3 {

void EffectManagerRW3::CreateScreenColor(const ScreenColorParam *parameters) {
    m_screenColor = new ScreenColor(this, parameters);
}

void EffectManagerRW3::DestroyScreenColor() {
    if (m_screenColor != 0) {
        delete m_screenColor;
        m_screenColor = 0;
    }
}

void EffectManagerRW3::DrawScreenColor() {
    if (m_screenColor != 0) {
        m_screenColor->Draw();
    }
}

void EffectManagerRW3::SetScreenColorParam(const ScreenColorParam &parameters) {
    if (m_screenColor != 0) {
        m_screenColor->SetParam(parameters);
    }
}

ScreenColorParam EffectManagerRW3::GetScreenColorParam() {
    if (m_screenColor != 0) {
        return m_screenColor->GetParam();
    }
    ScreenColorParam result;
    return result;
}

ScreenColor::ScreenColor(EffectManagerRW3 *manager, const ScreenColorParam *parameters)
    : m_manager(manager) {
    // The original leaves raster and vertex storage untouched when no camera is available.
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (system == 0) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (camera == 0) {
        return;
    }
    RwRect rect = {0, 0, camera->frameBuffer->width, camera->frameBuffer->height};
    RwRaster *raster = manager->GetRaster();
    if (raster != 0) {
        m_raster = raster;
        m_ownedRaster = 0;
    } else {
        m_raster = m_ownedRaster = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERATEXTURE);
        RwRasterSubRaster(
            m_ownedRaster,
            RwRasterCreate(rect.w, rect.h, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888),
            &rect);
    }
    m_vertices[0].z = RwIm2DGetNearScreenZ();
    m_vertices[1].z = RwIm2DGetNearScreenZ();
    m_vertices[2].z = RwIm2DGetNearScreenZ();
    m_vertices[3].z = RwIm2DGetNearScreenZ();
    m_vertices[0].r = 0xFF;
    m_vertices[0].g = 0xFF;
    m_vertices[0].b = 0xFF;
    m_vertices[0].a = 0xFF;
    m_vertices[1].r = 0xFF;
    m_vertices[1].g = 0xFF;
    m_vertices[1].b = 0xFF;
    m_vertices[1].a = 0xFF;
    m_vertices[2].r = 0xFF;
    m_vertices[2].g = 0xFF;
    m_vertices[2].b = 0xFF;
    m_vertices[2].a = 0xFF;
    m_vertices[3].r = 0xFF;
    m_vertices[3].g = 0xFF;
    m_vertices[3].b = 0xFF;
    m_vertices[3].a = 0xFF;
    if (parameters != 0) {
        SetParam(parameters);
    }
}

void ScreenColor::SetParam(const ScreenColorParam *parameters) {
    if (parameters != 0) {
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
    if ((m_parameters.m_enable || m_parameters.m_inverse) && m_raster != 0) {
        EffectSystemRW3 *system =
            dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
        if (system != 0) {
            RwCamera *camera = system->GetCamera();
            if (camera != 0) {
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
                RwRaster *parent = cameraRaster->parent;
                float u[2] = {0.0f, 0.0f};
                u[0] = (0.5f + xOffset) / static_cast<unsigned int>(parent->width);
                u[1] = (0.5f + (xOffset + rect.w)) / static_cast<unsigned int>(parent->width);
                float v[2] = {0.0f, 0.0f};
                v[0] = (0.5f + yOffset) / static_cast<unsigned int>(parent->height);
                v[1] = (0.5f + (yOffset + rect.h)) / static_cast<unsigned int>(parent->height);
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
                if (m_parameters.m_enable && (m_parameters.m_vertexColor.red != 0xFF ||
                                              m_parameters.m_vertexColor.green != 0xFF ||
                                              m_parameters.m_vertexColor.blue != 0xFF ||
                                              m_parameters.m_bgColor.alpha != 0)) {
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
                    if (m_parameters.m_vertexColor.red != 0xFF ||
                        m_parameters.m_vertexColor.green != 0xFF ||
                        m_parameters.m_vertexColor.blue != 0xFF) {
                        RwGameCubeCameraTextureFlush(m_raster, FALSE);
                        m_vertices[0].r = m_parameters.m_vertexColor.red;
                        m_vertices[0].g = m_parameters.m_vertexColor.green;
                        m_vertices[0].b = m_parameters.m_vertexColor.blue;
                        m_vertices[0].a = m_parameters.m_vertexColor.alpha;
                        m_vertices[1].r = m_parameters.m_vertexColor.red;
                        m_vertices[1].g = m_parameters.m_vertexColor.green;
                        m_vertices[1].b = m_parameters.m_vertexColor.blue;
                        m_vertices[1].a = m_parameters.m_vertexColor.alpha;
                        m_vertices[2].r = m_parameters.m_vertexColor.red;
                        m_vertices[2].g = m_parameters.m_vertexColor.green;
                        m_vertices[2].b = m_parameters.m_vertexColor.blue;
                        m_vertices[2].a = m_parameters.m_vertexColor.alpha;
                        m_vertices[3].r = m_parameters.m_vertexColor.red;
                        m_vertices[3].g = m_parameters.m_vertexColor.green;
                        m_vertices[3].b = m_parameters.m_vertexColor.blue;
                        m_vertices[3].a = m_parameters.m_vertexColor.alpha;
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
                            RwRenderStateSet(
                                rwRENDERSTATETEXTUREFILTER,
                                reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));
                            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
                            RwCameraEndUpdate(camera);
                        }
                    }
                    if (m_parameters.m_bgColor.alpha != 0) {
                        m_vertices[0].r = m_parameters.m_bgColor.red;
                        m_vertices[0].g = m_parameters.m_bgColor.green;
                        m_vertices[0].b = m_parameters.m_bgColor.blue;
                        m_vertices[0].a = m_parameters.m_bgColor.alpha;
                        m_vertices[1].r = m_parameters.m_bgColor.red;
                        m_vertices[1].g = m_parameters.m_bgColor.green;
                        m_vertices[1].b = m_parameters.m_bgColor.blue;
                        m_vertices[1].a = m_parameters.m_bgColor.alpha;
                        m_vertices[2].r = m_parameters.m_bgColor.red;
                        m_vertices[2].g = m_parameters.m_bgColor.green;
                        m_vertices[2].b = m_parameters.m_bgColor.blue;
                        m_vertices[2].a = m_parameters.m_bgColor.alpha;
                        m_vertices[3].r = m_parameters.m_bgColor.red;
                        m_vertices[3].g = m_parameters.m_bgColor.green;
                        m_vertices[3].b = m_parameters.m_bgColor.blue;
                        m_vertices[3].a = m_parameters.m_bgColor.alpha;
                        if (RwCameraBeginUpdate(camera)) {
                            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
                            RwRenderStateSet(
                                rwRENDERSTATESRCBLEND,
                                reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
                            RwRenderStateSet(
                                rwRENDERSTATEDESTBLEND,
                                reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVSRCALPHA)));
                            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
                            RwCameraEndUpdate(camera);
                        }
                    }
                }
                if (m_parameters.m_inverse) {
                    m_vertices[0].r = 0xFF;
                    m_vertices[0].g = 0xFF;
                    m_vertices[0].b = 0xFF;
                    m_vertices[0].a = 0xFF;
                    m_vertices[1].r = 0xFF;
                    m_vertices[1].g = 0xFF;
                    m_vertices[1].b = 0xFF;
                    m_vertices[1].a = 0xFF;
                    m_vertices[2].r = 0xFF;
                    m_vertices[2].g = 0xFF;
                    m_vertices[2].b = 0xFF;
                    m_vertices[2].a = 0xFF;
                    m_vertices[3].r = 0xFF;
                    m_vertices[3].g = 0xFF;
                    m_vertices[3].b = 0xFF;
                    m_vertices[3].a = 0xFF;
                    if (RwCameraBeginUpdate(camera)) {
                        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
                        RwRenderStateSet(
                            rwRENDERSTATESRCBLEND,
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
                }
                if (RwCameraBeginUpdate(camera)) {
                    RwRenderStateSet(rwRENDERSTATESRCBLEND,
                                     reinterpret_cast<void *>(std::uintptr_t(srcBlend)));
                    RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                                     reinterpret_cast<void *>(std::uintptr_t(dstBlend)));
                    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                                     reinterpret_cast<void *>(std::uintptr_t(vertexAlpha)));
                    RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                                     reinterpret_cast<void *>(std::uintptr_t(zTest)));
                    RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                                     reinterpret_cast<void *>(std::uintptr_t(zWrite)));
                    RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                                     reinterpret_cast<void *>(std::uintptr_t(fog)));
                    RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                                     reinterpret_cast<void *>(std::uintptr_t(filter)));
                    RwCameraEndUpdate(camera);
                }
            }
        }
    }
}

} // namespace RW3
} // namespace Effect
