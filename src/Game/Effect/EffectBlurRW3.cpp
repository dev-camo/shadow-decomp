/* RW3 Blur screen-effect methods (file name inferred from Effect::RW3::Blur). */
/* Matching workaround: <cmath> is included as in EffectRayRW3.cpp, and before the headers, because
 * ScreenColorParam's inline constructor also uses constants. The functions below address each of
 * their .rodata constants separately. */
#include <cmath>
#include "Game/Effect/EffectManagerRW3.h"
#include "Game/Effect/EffectSystemRW3.h"
#include "Game/Effect/EffectScreenParamsRW3.h"
#include <cstdint>

namespace Effect {
namespace RW3 {

/* Blur screen effect (E3 2005 prototype (G9SJ8P) variable-editor group "Blur"; C++ class, method
 * and member names inferred from use and EffectDrawBlurTask / EffectSaveScreenTask). */
struct Blur {
    Blur(EffectManagerRW3 *manager, const BlurParam *parameters);
    ~Blur() {
        if (m_raster) {
            if (m_raster->parent != m_raster) {
                RwRasterDestroy(m_raster->parent);
            }
            RwRasterDestroy(m_raster);
            m_raster = 0;
        }
    }

    void Draw();
    void SaveScreen();
    BlurParam GetParam();
    void SetParam(const BlurParam &parameters);
    void SetParam(const BlurParam *parameters);

    /* 0x000 */ BlurParam m_parameters;
    /* 0x010 */ EffectManagerRW3 *m_manager;
    /* 0x014 */ RwIm2DVertex m_quad[4];
    /* 0x074 */ RwRaster *m_raster;
    /* 0x078 */ bool m_hasSavedScreen;
    /* 0x07C */ RwIm2DVertex m_halfQuad[4];
    /* 0x0DC */ RwIm2DVertex m_fullQuad[4];

  private:
    /* Copying the owned raster has not been recovered; this interface prevents shallow copies. */
    Blur(const Blur &);
    Blur &operator=(const Blur &);
};
CHECK_SIZEOF_GC(Blur, 0x13C);
CHECK_SIZEOF_PS2(Blur, 0x330);

void EffectManagerRW3::CreateBlur(const BlurParam *parameters) {
    m_blur = new Blur(this, parameters);
}

void EffectManagerRW3::DestroyBlur() {
    if (m_blur) {
        delete m_blur;
        m_blur = 0;
    }
}

void EffectManagerRW3::DrawBlur() {
    if (m_blur) {
        m_blur->Draw();
    }
}

void EffectManagerRW3::SaveScreen() {
    if (m_blur) {
        m_blur->SaveScreen();
    }
}

void EffectManagerRW3::SetBlurParam(const BlurParam *parameters) {
    if (m_blur) {
        m_blur->SetParam(parameters);
    }
}

void EffectManagerRW3::SetBlurParam(const BlurParam &parameters) {
    if (m_blur) {
        m_blur->SetParam(parameters);
    }
}

BlurParam EffectManagerRW3::GetBlurParam() {
    if (m_blur) {
        return m_blur->GetParam();
    }
    BlurParam result;
    return result;
}

Blur::Blur(EffectManagerRW3 *manager, const BlurParam *parameters) : m_manager(manager) {
    //! @bug The original early returns at USA (GUPE8P) 0x8042DA60 / 0x8042DA80 (Japan (GUPJ8P)
    //! 0x8042E0A0 / 0x8042E0C0, PAL (GUPP8P) 0x8042EAB0 / 0x8042EAD0) leave m_raster and
    //! m_hasSavedScreen uninitialized; ~Blur reads m_raster and Draw checks m_hasSavedScreen.
    //! Portable builds clear both fields before checking system and camera.
#ifndef SHADOW_MATCHING
    m_raster = 0;
    m_hasSavedScreen = false;
#endif
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (!camera) {
        return;
    }
    float recipZ = 1.0f / camera->nearPlane;
    m_quad[0].z = RwIm2DGetNearScreenZ();
    RwIm2DVertexSetCameraZ(&m_quad[0], camera->nearPlane);
    RwIm2DVertexSetRecipCameraZ(&m_quad[0], recipZ);
    RwIm2DVertexSetIntRGBA(&m_quad[0], 0xFF, 0xFF, 0xFF, 0xFF);
    m_quad[1].z = RwIm2DGetNearScreenZ();
    RwIm2DVertexSetCameraZ(&m_quad[1], camera->nearPlane);
    RwIm2DVertexSetRecipCameraZ(&m_quad[1], recipZ);
    RwIm2DVertexSetIntRGBA(&m_quad[1], 0xFF, 0xFF, 0xFF, 0xFF);
    m_quad[2].z = RwIm2DGetNearScreenZ();
    RwIm2DVertexSetCameraZ(&m_quad[2], camera->nearPlane);
    RwIm2DVertexSetRecipCameraZ(&m_quad[2], recipZ);
    RwIm2DVertexSetIntRGBA(&m_quad[2], 0xFF, 0xFF, 0xFF, 0xFF);
    m_quad[3].z = RwIm2DGetNearScreenZ();
    RwIm2DVertexSetCameraZ(&m_quad[3], camera->nearPlane);
    RwIm2DVertexSetRecipCameraZ(&m_quad[3], recipZ);
    RwIm2DVertexSetIntRGBA(&m_quad[3], 0xFF, 0xFF, 0xFF, 0xFF);
#ifdef SHADOW_MATCHING
    m_raster = 0;
    m_hasSavedScreen = false;
#endif

#ifndef PLATFORM_PS2
    RwRaster *cameraRaster = camera->frameBuffer;
    RwRaster *parent = cameraRaster->parent;
    unsigned int width = parent->width;
    unsigned int height = parent->height;
    RwRect rect = {0, 0, width, height};
    float u[2] = {0.5f / width, (0.5f + rect.w) / width};
    float v[2] = {0.5f / height, (0.5f + rect.h) / height};

    //! @bug The original copies the four vertices of m_quad before their x, y, u and v are set (the
    //! first of these reads is at USA (GUPE8P) 0x8042DBD4). The copies get their own values below.
    //! Portable builds clear the four values first.
#ifndef SHADOW_MATCHING
    for (int i = 0; i < 4; i++) {
        m_quad[i].x = 0.0f;
        m_quad[i].y = 0.0f;
        m_quad[i].u = 0.0f;
        m_quad[i].v = 0.0f;
    }
#endif
    m_fullQuad[0] = m_quad[0];
    m_fullQuad[1] = m_quad[1];
    m_fullQuad[2] = m_quad[2];
    m_fullQuad[3] = m_quad[3];
    m_fullQuad[0].x = 0.0f;
    m_fullQuad[0].y = 0.0f;
    m_fullQuad[0].u = u[0];
    m_fullQuad[0].v = v[0];
    m_fullQuad[1].x = 0.0f;
    m_fullQuad[1].y = rect.h;
    m_fullQuad[1].u = u[0];
    m_fullQuad[1].v = v[1];
    m_fullQuad[2].x = rect.w;
    m_fullQuad[2].y = 0.0f;
    m_fullQuad[2].u = u[1];
    m_fullQuad[2].v = v[0];
    m_fullQuad[3].x = rect.w;
    m_fullQuad[3].y = rect.h;
    m_fullQuad[3].u = u[1];
    m_fullQuad[3].v = v[1];

    rect.w /= 2;
    rect.h /= 2;
    m_halfQuad[0] = m_fullQuad[0];
    m_halfQuad[1] = m_fullQuad[1];
    m_halfQuad[2] = m_fullQuad[2];
    m_halfQuad[3] = m_fullQuad[3];
    m_halfQuad[0].x = 0.0f;
    m_halfQuad[0].y = 0.0f;
    m_halfQuad[1].x = 0.0f;
    m_halfQuad[1].y = rect.h;
    m_halfQuad[2].x = rect.w;
    m_halfQuad[2].y = 0.0f;
    m_halfQuad[3].x = rect.w;
    m_halfQuad[3].y = rect.h;

    m_raster = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888);
    RwRasterSubRaster(
        m_raster, RwRasterCreate(rect.w, rect.h, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888),
        &rect);
#endif
    if (parameters) {
        SetParam(parameters);
    } else {
        m_parameters.m_enable = false;
        m_parameters.m_alpha = 0x80;
        m_parameters.m_scale = 1.0f;
    }
}

void Blur::SetParam(const BlurParam *parameters) {
    if (parameters) {
        m_parameters = *parameters;
    }
}

void Blur::SetParam(const BlurParam &parameters) {
    m_parameters = parameters;
}

BlurParam Blur::GetParam() {
    return m_parameters;
}

void Blur::SaveScreen() {
    m_hasSavedScreen = false;
    if (!m_parameters.m_enable) {
        return;
    }
    if (m_parameters.m_alpha == 0) {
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
#ifndef PLATFORM_PS2
    RwRaster *raster = m_manager->GetRaster()->parent;
    RwGameCubeCameraTextureFlush(raster, FALSE);
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_halfQuad, 4);
        RwCameraEndUpdate(camera);
    }
    RwGameCubeCameraTextureFlush(m_raster, FALSE);
    if (RwCameraBeginUpdate(camera)) {
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_fullQuad, 4);
        RwCameraEndUpdate(camera);
    }
#endif
    // On GameCube the original flag is set even when either camera update fails.
    m_hasSavedScreen = true;
}

void Blur::Draw() {
    if (!m_parameters.m_enable) {
        return;
    }
    if (m_parameters.m_alpha == 0) {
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
#ifndef PLATFORM_PS2
    if (!m_hasSavedScreen) {
        return;
    }
#endif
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

    RwRaster *cameraRaster = camera->frameBuffer;
    RwInt16 xOffset;
    RwInt16 yOffset;
    RwRasterGetOffset(cameraRaster, &xOffset, &yOffset);
    RwRect rect;
    rect.x = xOffset;
    rect.y = yOffset;
    rect.w = cameraRaster->width;
    rect.h = cameraRaster->height;
#ifdef PLATFORM_PS2
    RwRaster *parent = GetSkyDisplayRaster();
#else
    RwRaster *parent = cameraRaster->parent;
#endif
    unsigned int parentWidth = parent->width;
    unsigned int parentHeight = parent->height;
    float u[2] = {(0.5f + xOffset) / parentWidth, (0.5f + (xOffset + rect.w)) / parentWidth};
    float v[2] = {(0.5f + yOffset) / parentHeight, (0.5f + (yOffset + rect.h)) / parentHeight};
    m_quad[0].u = u[0];
    m_quad[0].v = v[0];
    m_quad[1].u = u[0];
    m_quad[1].v = v[1];
    m_quad[2].u = u[1];
    m_quad[2].v = v[0];
    m_quad[3].u = u[1];
    m_quad[3].v = v[1];
    RwIm2DVertexSetIntRGBA(&m_quad[0], 0xFF, 0xFF, 0xFF, m_parameters.m_alpha);
    RwIm2DVertexSetIntRGBA(&m_quad[1], 0xFF, 0xFF, 0xFF, m_parameters.m_alpha);
    RwIm2DVertexSetIntRGBA(&m_quad[2], 0xFF, 0xFF, 0xFF, m_parameters.m_alpha);
    RwIm2DVertexSetIntRGBA(&m_quad[3], 0xFF, 0xFF, 0xFF, m_parameters.m_alpha);
    float xExpansion = (m_parameters.m_scale - 1.0f) * rect.w * 0.5f;
    float yExpansion = (m_parameters.m_scale - 1.0f) * rect.h * 0.5f;
    m_quad[0].x = -xExpansion;
    m_quad[0].y = -yExpansion;
    m_quad[1].x = -xExpansion;
    m_quad[1].y = rect.h + yExpansion;
    m_quad[2].x = rect.w + xExpansion;
    m_quad[2].y = -yExpansion;
    m_quad[3].x = rect.w + xExpansion;
    m_quad[3].y = rect.h + yExpansion;

#ifdef PLATFORM_PS2
    RwRaster *savedScreen = parent;
#else
    RwRaster *savedScreen = m_raster->parent;
#endif
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, savedScreen);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_quad, 4);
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
}

} // namespace RW3
} // namespace Effect
