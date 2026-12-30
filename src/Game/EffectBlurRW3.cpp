/* RW3 Blur screen-effect methods (file name inferred from Effect::RW3::Blur). */
/* Matching workaround: <cmath> is included as in EffectRayRW3.cpp, and before the headers, because
 * ScreenColorParam's inline constructor also uses constants. The functions below address each of
 * their .rodata constants separately. */
#include <cmath>
#include "Game/EffectManagerRW3.h"
#include "Game/EffectSystemRW3.h"
#include "Game/EffectScreenParamsRW3.h"
#include <cstdint>

namespace Effect {
namespace RW3 {

/* Blur screen effect (E3 2005 prototype (G9SJ8P) variable-editor group "Blur"; C++ class, method
 * and member names inferred from use and EffectDrawBlurTask / EffectSaveScreenTask). */
struct Blur {
    Blur(EffectManagerRW3 *manager, const BlurParam *parameters);
    ~Blur() {
        if (m_raster != 0) {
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
CHECK_SIZEOF(Blur, 0x13C);

void EffectManagerRW3::CreateBlur(const BlurParam *parameters) {
    m_blur = new Blur(this, parameters);
}

void EffectManagerRW3::DestroyBlur() {
    if (m_blur != 0) {
        delete m_blur;
        m_blur = 0;
    }
}

void EffectManagerRW3::DrawBlur() {
    if (m_blur != 0) {
        m_blur->Draw();
    }
}

void EffectManagerRW3::SaveScreen() {
    if (m_blur != 0) {
        m_blur->SaveScreen();
    }
}

void EffectManagerRW3::SetBlurParam(const BlurParam *parameters) {
    if (m_blur != 0) {
        m_blur->SetParam(parameters);
    }
}

void EffectManagerRW3::SetBlurParam(const BlurParam &parameters) {
    if (m_blur != 0) {
        m_blur->SetParam(parameters);
    }
}

BlurParam EffectManagerRW3::GetBlurParam() {
    if (m_blur != 0) {
        return m_blur->GetParam();
    }
    BlurParam result;
    return result;
}

Blur::Blur(EffectManagerRW3 *manager, const BlurParam *parameters) : m_manager(manager) {
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (system == 0) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (camera == 0) {
        return;
    }
    // The original early returns leave the remaining record storage untouched.
    m_quad[0].z = RwIm2DGetNearScreenZ();
    m_quad[0].r = 0xFF;
    m_quad[0].g = 0xFF;
    m_quad[0].b = 0xFF;
    m_quad[0].a = 0xFF;
    m_quad[1].z = RwIm2DGetNearScreenZ();
    m_quad[1].r = 0xFF;
    m_quad[1].g = 0xFF;
    m_quad[1].b = 0xFF;
    m_quad[1].a = 0xFF;
    m_quad[2].z = RwIm2DGetNearScreenZ();
    m_quad[2].r = 0xFF;
    m_quad[2].g = 0xFF;
    m_quad[2].b = 0xFF;
    m_quad[2].a = 0xFF;
    m_quad[3].z = RwIm2DGetNearScreenZ();
    m_quad[3].r = 0xFF;
    m_quad[3].g = 0xFF;
    m_quad[3].b = 0xFF;
    m_quad[3].a = 0xFF;
    m_raster = 0;
    m_hasSavedScreen = false;

    RwRaster *parent = camera->frameBuffer->parent;
    unsigned int width = parent->width;
    unsigned int height = parent->height;
    RwRect rect = {0, 0, width, height};
    float u[2] = {0.5f / width, (0.5f + rect.w) / width};
    float v[2] = {0.5f / height, (0.5f + rect.h) / height};

    /* Original construction copies the base vertices before replacing the destination
     * coordinates and UVs; only the base depth and colors have been initialized here. */
    m_fullQuad[0].x = m_quad[0].x;
    m_fullQuad[0].y = m_quad[0].y;
    m_fullQuad[0].z = m_quad[0].z;
    m_fullQuad[0].r = m_quad[0].r;
    m_fullQuad[0].g = m_quad[0].g;
    m_fullQuad[0].b = m_quad[0].b;
    m_fullQuad[0].a = m_quad[0].a;
    m_fullQuad[0].u = m_quad[0].u;
    m_fullQuad[0].v = m_quad[0].v;
    m_fullQuad[1].x = m_quad[1].x;
    m_fullQuad[1].y = m_quad[1].y;
    m_fullQuad[1].z = m_quad[1].z;
    m_fullQuad[1].r = m_quad[1].r;
    m_fullQuad[1].g = m_quad[1].g;
    m_fullQuad[1].b = m_quad[1].b;
    m_fullQuad[1].a = m_quad[1].a;
    m_fullQuad[1].u = m_quad[1].u;
    m_fullQuad[1].v = m_quad[1].v;
    m_fullQuad[2].x = m_quad[2].x;
    m_fullQuad[2].y = m_quad[2].y;
    m_fullQuad[2].z = m_quad[2].z;
    m_fullQuad[2].r = m_quad[2].r;
    m_fullQuad[2].g = m_quad[2].g;
    m_fullQuad[2].b = m_quad[2].b;
    m_fullQuad[2].a = m_quad[2].a;
    m_fullQuad[2].u = m_quad[2].u;
    m_fullQuad[2].v = m_quad[2].v;
    m_fullQuad[3].x = m_quad[3].x;
    m_fullQuad[3].y = m_quad[3].y;
    m_fullQuad[3].z = m_quad[3].z;
    m_fullQuad[3].r = m_quad[3].r;
    m_fullQuad[3].g = m_quad[3].g;
    m_fullQuad[3].b = m_quad[3].b;
    m_fullQuad[3].a = m_quad[3].a;
    m_fullQuad[3].u = m_quad[3].u;
    m_fullQuad[3].v = m_quad[3].v;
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
    m_halfQuad[0].x = m_fullQuad[0].x;
    m_halfQuad[0].y = m_fullQuad[0].y;
    m_halfQuad[0].z = m_fullQuad[0].z;
    m_halfQuad[0].r = m_fullQuad[0].r;
    m_halfQuad[0].g = m_fullQuad[0].g;
    m_halfQuad[0].b = m_fullQuad[0].b;
    m_halfQuad[0].a = m_fullQuad[0].a;
    m_halfQuad[0].u = m_fullQuad[0].u;
    m_halfQuad[0].v = m_fullQuad[0].v;
    m_halfQuad[1].x = m_fullQuad[1].x;
    m_halfQuad[1].y = m_fullQuad[1].y;
    m_halfQuad[1].z = m_fullQuad[1].z;
    m_halfQuad[1].r = m_fullQuad[1].r;
    m_halfQuad[1].g = m_fullQuad[1].g;
    m_halfQuad[1].b = m_fullQuad[1].b;
    m_halfQuad[1].a = m_fullQuad[1].a;
    m_halfQuad[1].u = m_fullQuad[1].u;
    m_halfQuad[1].v = m_fullQuad[1].v;
    m_halfQuad[2].x = m_fullQuad[2].x;
    m_halfQuad[2].y = m_fullQuad[2].y;
    m_halfQuad[2].z = m_fullQuad[2].z;
    m_halfQuad[2].r = m_fullQuad[2].r;
    m_halfQuad[2].g = m_fullQuad[2].g;
    m_halfQuad[2].b = m_fullQuad[2].b;
    m_halfQuad[2].a = m_fullQuad[2].a;
    m_halfQuad[2].u = m_fullQuad[2].u;
    m_halfQuad[2].v = m_fullQuad[2].v;
    m_halfQuad[3].x = m_fullQuad[3].x;
    m_halfQuad[3].y = m_fullQuad[3].y;
    m_halfQuad[3].z = m_fullQuad[3].z;
    m_halfQuad[3].r = m_fullQuad[3].r;
    m_halfQuad[3].g = m_fullQuad[3].g;
    m_halfQuad[3].b = m_fullQuad[3].b;
    m_halfQuad[3].a = m_fullQuad[3].a;
    m_halfQuad[3].u = m_fullQuad[3].u;
    m_halfQuad[3].v = m_fullQuad[3].v;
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
    if (parameters != 0) {
        SetParam(parameters);
    } else {
        m_parameters.m_enable = false;
        m_parameters.m_alpha = 0x80;
        m_parameters.m_scale = 1.0f;
    }
}

void Blur::SetParam(const BlurParam *parameters) {
    if (parameters != 0) {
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
    if (system == 0) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (camera == 0) {
        return;
    }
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
    // The original flag is set even when either camera update fails.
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
    if (system == 0) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (camera == 0) {
        return;
    }
    if (!m_hasSavedScreen) {
        return;
    }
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

    RwRaster *raster = camera->frameBuffer;
    RwInt16 xOffset;
    RwInt16 yOffset;
    RwRasterGetOffset(raster, &xOffset, &yOffset);
    int width = raster->width;
    int height = raster->height;
    RwRaster *parentRaster = raster->parent;
    unsigned int parentWidth = parentRaster->width;
    unsigned int parentHeight = parentRaster->height;
    float u[2] = {(0.5f + xOffset) / parentWidth, (0.5f + (xOffset + width)) / parentWidth};
    float v[2] = {(0.5f + yOffset) / parentHeight, (0.5f + (yOffset + height)) / parentHeight};
    m_quad[0].u = u[0];
    m_quad[0].v = v[0];
    m_quad[1].u = u[0];
    m_quad[1].v = v[1];
    m_quad[2].u = u[1];
    m_quad[2].v = v[0];
    m_quad[3].u = u[1];
    m_quad[3].v = v[1];
    m_quad[0].r = 0xFF;
    m_quad[0].g = 0xFF;
    m_quad[0].b = 0xFF;
    m_quad[0].a = m_parameters.m_alpha;
    m_quad[1].r = 0xFF;
    m_quad[1].g = 0xFF;
    m_quad[1].b = 0xFF;
    m_quad[1].a = m_parameters.m_alpha;
    m_quad[2].r = 0xFF;
    m_quad[2].g = 0xFF;
    m_quad[2].b = 0xFF;
    m_quad[2].a = m_parameters.m_alpha;
    m_quad[3].r = 0xFF;
    m_quad[3].g = 0xFF;
    m_quad[3].b = 0xFF;
    m_quad[3].a = m_parameters.m_alpha;
    float xExpansion = 0.5f * ((m_parameters.m_scale - 1.0f) * width);
    float yExpansion = 0.5f * ((m_parameters.m_scale - 1.0f) * height);
    m_quad[0].x = -xExpansion;
    m_quad[0].y = -yExpansion;
    m_quad[1].x = -xExpansion;
    m_quad[1].y = height + yExpansion;
    m_quad[2].x = width + xExpansion;
    m_quad[2].y = -yExpansion;
    m_quad[3].x = width + xExpansion;
    m_quad[3].y = height + yExpansion;

    RwRaster *parent = m_raster->parent;
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, parent);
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
