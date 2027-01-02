/* RW3 Glare screen-effect methods (file name inferred from Effect::RW3::Glare). */
/* Matching workaround: <cmath> is included as in EffectBlurRW3.cpp. */
#include <cmath>
#include "Game/Effect/EffectManagerRW3.h"
#include "Game/Effect/EffectSystemRW3.h"
#include "Game/Effect/EffectScreenParamsRW3.h"
#include "rw/rpworld.h"
#include <cstdint>

#ifndef PLATFORM_PS2
/* Factor applied to m_alpha2/m_alpha4 when sampling from the base framebuffer (name inferred). */
float g_glareBaseAlphaScale = 0.95f;
#endif

namespace Effect {
namespace RW3 {

/* Glare screen effect (E3 2005 prototype (G9SJ8P) variable-editor group "Glare"; C++ class, method
 * and member names inferred from use and EffectPreGlareTask / EffectPostGlareTask). */
struct Glare {
    Glare(EffectManagerRW3 *manager, const GlareParam *parameters);
    ~Glare();
    void Render();
    void BlurRaster(RwRaster **rasters, int *index, int xCount, int yCount, float distance);
    /* These two are expanded in Render. The RC1 prototype (disc ID GUPP8P) has the same code as
     * functions at 0x8042BB7C and 0x8042B4D8 (names inferred). */
    void Downsample(RwRaster *destination, RwRaster *source, unsigned char color);
    void AddRaster(RwRaster *area, RwRaster *source);
    void SetQuad(float x, float y, float width, float height, float u0, float v0, float u1,
                 float v1);
    void PostGlare();
    void PreGlare();
    GlareParam GetParam();
    void SetParam(const GlareParam &parameters);
    void SetParam(const GlareParam *parameters);

    /* 0x00 */ RwRaster *m_frameBuffer;
    /* 0x04 */ RwRaster *m_zBuffer;
    /* 0x08 */ RwRaster *m_rasters[3][2];
    /* 0x20 */ RwRaster *m_ownedRasters[3][2];
    /* 0x38 */ int m_indices[3];
    /* 0x44 */ RwRaster *field_0x44;
    /* 0x48 */ RwIm2DVertex m_quad[4];
    /* 0xA8 */ float m_u[3][2];
    /* 0xC0 */ float m_v[3][2];
    /* 0xD8 */ float m_recipNearPlane;
    /* 0xDC */ RwCamera *m_camera;
    /* 0xE0 */ GlareParam m_parameters;
    /* 0x100 */ EffectManagerRW3 *m_manager;

  private:
    Glare(const Glare &);
    Glare &operator=(const Glare &);
};
CHECK_SIZEOF_GC(Glare, 0x104);
CHECK_SIZEOF_PS2(Glare, 0x1B0);

void EffectManagerRW3::CreateGlare(const GlareParam *parameters) {
    m_glare = new Glare(this, parameters);
}

void EffectManagerRW3::DestroyGlare() {
    if (m_glare) {
        delete m_glare;
        m_glare = 0;
    }
}

void EffectManagerRW3::PreGlare() {
    if (m_glare) {
        m_glare->PreGlare();
    }
}

void EffectManagerRW3::PostGlare() {
    if (m_glare) {
        m_glare->PostGlare();
    }
}

void EffectManagerRW3::SetGlareParam(const GlareParam &parameters) {
    if (m_glare) {
        m_glare->SetParam(parameters);
    }
}

GlareParam EffectManagerRW3::GetGlareParam() {
    if (m_glare) {
        return m_glare->GetParam();
    }
    GlareParam result;
    return result;
}

Glare::Glare(EffectManagerRW3 *manager, const GlareParam *parameters) : m_manager(manager) {
    //! @bug The original early returns at USA (GUPE8P) 0x804305B0 / 0x804305D4 (Japan (GUPJ8P)
    //! 0x80430BF0 / 0x80430C14, PAL (GUPP8P) 0x80431600 / 0x80431624) leave m_ownedRasters,
    //! m_rasters, m_indices, and field_0x44 uninitialized; ~Glare reads m_ownedRasters and
    //! field_0x44, and PreGlare/PostGlare check m_rasters[0][0]. Portable builds clear those
    //! fields before checking system and camera.
#ifndef SHADOW_MATCHING
    for (int k = 0; k < 3; k++) {
        for (int j = 0; j < 2; j++) {
            m_ownedRasters[k][j] = 0;
            m_rasters[k][j] = 0;
        }
        m_indices[k] = 0;
    }
    field_0x44 = 0;
#endif
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    if ((m_camera = system->GetCamera()) == 0) {
        return;
    }
    int i;
#ifdef SHADOW_MATCHING
    for (i = 0; i < 3; i++) {
        for (int j = 0; j < 2; j++) {
            m_ownedRasters[i][j] = 0;
            m_rasters[i][j] = 0;
        }
        m_indices[i] = 0;
    }
    field_0x44 = 0;
#endif
    RwRect rectangle = {0, 0, m_camera->frameBuffer->width, m_camera->frameBuffer->height};
    RwRaster *raster = manager->GetRaster();
    if (raster) {
        m_rasters[0][0] = raster;
    } else {
        m_rasters[0][0] = m_ownedRasters[0][0] = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERATEXTURE);
        RwRasterSubRaster(m_ownedRasters[0][0],
                          RwRasterCreate(rectangle.w, rectangle.h, 0, rwRASTERTYPECAMERATEXTURE),
                          &rectangle);
    }
    m_rasters[1][0] = m_ownedRasters[1][0] =
        RwRasterCreate(128, 128, 0, rwRASTERFORMAT8888 | rwRASTERTYPECAMERATEXTURE);
    m_rasters[2][0] = m_ownedRasters[2][0] =
        RwRasterCreate(64, 64, 0, rwRASTERFORMAT8888 | rwRASTERTYPECAMERATEXTURE);
#ifdef PLATFORM_PS2
    m_rasters[1][1] = m_ownedRasters[1][1] =
        RwRasterCreate(128, 128, 0, rwRASTERFORMAT8888 | rwRASTERTYPECAMERATEXTURE);
    m_rasters[2][1] = m_ownedRasters[2][1] =
        RwRasterCreate(64, 64, 0, rwRASTERFORMAT8888 | rwRASTERTYPECAMERATEXTURE);
#else
    RwRaster *secondRaster = manager->GetAuxRaster();
    if (secondRaster) {
        m_rasters[0][1] = secondRaster;
    } else {
        m_rasters[0][1] = m_ownedRasters[0][1] = RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERATEXTURE);
        RwRasterSubRaster(m_ownedRasters[0][1],
                          RwRasterCreate(rectangle.w, rectangle.h, 0, rwRASTERTYPECAMERATEXTURE),
                          &rectangle);
    }
#endif
    if (!m_rasters[0][0]) {
        return;
    }
    m_recipNearPlane = 1.0f / m_camera->nearPlane;
    for (i = 0; i < 4; i++) {
        m_quad[i].z = RwIm2DGetNearScreenZ();
        RwIm2DVertexSetCameraZ(&m_quad[i], m_camera->nearPlane);
        RwIm2DVertexSetRecipCameraZ(&m_quad[i], m_recipNearPlane);
        RwIm2DVertexSetIntRGBA(&m_quad[i], 0xFF, 0xFF, 0xFF, 0xFF);
    }
    if (parameters) {
        SetParam(parameters);
    } else {
        m_parameters.m_enable = true;
        m_parameters.m_writeBackToBase = false;
        m_parameters.m_getRasterFromBase = false;
        m_parameters.m_enable2 = true;
        m_parameters.m_alpha2 = 0x20;
        m_parameters.m_shift2 = 1.0f;
        m_parameters.m_xRepeat2 = 2;
        m_parameters.m_yRepeat2 = 2;
        m_parameters.m_enable4 = true;
        m_parameters.m_alpha4 = 0x30;
        m_parameters.m_shift4 = 1.0f;
        m_parameters.m_xRepeat4 = 4;
        m_parameters.m_yRepeat4 = 4;
    }
}

/* Out-of-line in the PS2 release (SLUS_212.61, 0x5C6130, called by DestroyGlare at 0x5C672C);
 * expanded into DestroyGlare on GameCube. */
Glare::~Glare() {
    for (int i = 0; i < 3; i++) {
        for (int j = 0; j < 2; j++) {
            if (m_ownedRasters[i][j]) {
                if (m_ownedRasters[i][j]->parent != m_ownedRasters[i][j]) {
                    RwRasterDestroy(m_ownedRasters[i][j]->parent);
                }
                RwRasterDestroy(m_ownedRasters[i][j]);
                m_ownedRasters[i][j] = 0;
            }
        }
    }
    if (field_0x44) {
        RwRasterDestroy(field_0x44);
        field_0x44 = 0;
    }
}

void Glare::SetParam(const GlareParam *parameters) {
    if (parameters) {
        m_parameters = *parameters;
    }
}

void Glare::SetParam(const GlareParam &parameters) {
    m_parameters = parameters;
}

GlareParam Glare::GetParam() {
    return m_parameters;
}

void Glare::PreGlare() {
    if (!m_rasters[0][0]) {
        return;
    }
    if (!m_parameters.m_enable) {
        return;
    }
    if (!m_parameters.m_enable2 && !m_parameters.m_enable4) {
        return;
    }
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    if (!(m_camera = system->GetCamera())) {
        return;
    }
    m_frameBuffer = m_camera->frameBuffer;
    m_zBuffer = m_camera->zBuffer;
    RwInt16 xOffset, yOffset;
    RwRasterGetOffset(m_frameBuffer, &xOffset, &yOffset);
    RwRect rectangle;
    rectangle.x = xOffset;
    rectangle.y = yOffset;
    rectangle.w = m_frameBuffer->width;
    rectangle.h = m_frameBuffer->height;
    RwRasterSubRaster(m_rasters[0][0], m_rasters[0][0]->parent, &rectangle);
#ifdef PLATFORM_PS2
    RwRaster *parent = GetSkyDisplayRaster();
#else
    RwRasterSubRaster(m_rasters[0][1], m_rasters[0][1]->parent, &rectangle);
    RwRaster *parent = m_frameBuffer->parent;
#endif
    unsigned int width = parent->width;
    unsigned int height = parent->height;
    m_u[0][0] = (xOffset + 0.5f) / width;
    m_v[0][0] = (yOffset + 0.5f) / height;
    m_u[0][1] = (xOffset + rectangle.w + 0.5f) / width;
    m_v[0][1] = (yOffset + rectangle.h + 0.5f) / height;
    m_u[1][0] = m_v[1][0] = 0.0f;
    m_u[1][1] = m_v[1][1] = 1.0f;
    m_u[2][0] = m_v[2][0] = 0.0f;
    m_u[2][1] = m_v[2][1] = 1.0f;
#ifdef PLATFORM_PS2
    m_camera->frameBuffer = m_rasters[0][0];
    RpSkyTexCacheRasterLock(m_rasters[0][0]->parent, TRUE);
#else
    RwGameCubeCameraTextureFlush(m_rasters[0][1], FALSE);
    if (xOffset != 0 || yOffset != 0) {
        rectangle.x = xOffset;
        rectangle.y = yOffset;
        rectangle.w = 128;
        rectangle.h = 128;
        if (m_rasters[1][1]) {
            RwRaster *parent = m_ownedRasters[1][1]->parent;
            if (parent->width != xOffset + 128 || parent->height != yOffset + 128) {
                if (parent != m_ownedRasters[1][1]) {
                    RwRasterDestroy(parent);
                }
                RwRasterDestroy(m_ownedRasters[1][1]);
                m_ownedRasters[1][1] =
                    RwRasterCreate(0, 0, 0, rwRASTERFORMAT8888 | rwRASTERTYPECAMERATEXTURE);
                RwRasterSubRaster(m_ownedRasters[1][1],
                                  RwRasterCreate(xOffset + 128, yOffset + 128, 0,
                                                 rwRASTERFORMAT8888 | rwRASTERTYPECAMERATEXTURE),
                                  &rectangle);
            }
        } else {
            m_ownedRasters[1][1] =
                RwRasterCreate(0, 0, 0, rwRASTERFORMAT8888 | rwRASTERTYPECAMERATEXTURE);
            RwRasterSubRaster(m_ownedRasters[1][1],
                              RwRasterCreate(xOffset + 128, yOffset + 128, 0,
                                             rwRASTERFORMAT8888 | rwRASTERTYPECAMERATEXTURE),
                              &rectangle);
        }
        m_rasters[1][1] = m_ownedRasters[1][1];
        m_u[1][0] = (xOffset != 0 ? xOffset + 0.5f : xOffset) / (xOffset + 128);
        m_v[1][0] = (yOffset != 0 ? yOffset + 0.5f : yOffset) / (yOffset + 128);
        m_u[1][1] = m_v[1][1] = 1.0f;
        rectangle.w = 64;
        rectangle.h = 64;
        if (m_rasters[2][1]) {
            RwRaster *parent = m_ownedRasters[2][1]->parent;
            if (parent->width != xOffset + 64 || parent->height != yOffset + 64) {
                if (parent != m_ownedRasters[2][1]) {
                    RwRasterDestroy(parent);
                }
                RwRasterDestroy(m_ownedRasters[2][1]);
                m_ownedRasters[2][1] =
                    RwRasterCreate(0, 0, 0, rwRASTERFORMAT8888 | rwRASTERTYPECAMERATEXTURE);
                RwRasterSubRaster(m_ownedRasters[2][1],
                                  RwRasterCreate(xOffset + 64, yOffset + 64, 0,
                                                 rwRASTERFORMAT8888 | rwRASTERTYPECAMERATEXTURE),
                                  &rectangle);
            }
        } else {
            m_ownedRasters[2][1] =
                RwRasterCreate(0, 0, 0, rwRASTERFORMAT8888 | rwRASTERTYPECAMERATEXTURE);
            RwRasterSubRaster(m_ownedRasters[2][1],
                              RwRasterCreate(xOffset + 64, yOffset + 64, 0,
                                             rwRASTERFORMAT8888 | rwRASTERTYPECAMERATEXTURE),
                              &rectangle);
        }
        m_rasters[2][1] = m_ownedRasters[2][1];
        m_u[2][0] = (xOffset != 0 ? xOffset + 0.5f : xOffset) / (xOffset + 64);
        m_v[2][0] = (yOffset != 0 ? yOffset + 0.5f : yOffset) / (yOffset + 64);
        m_u[2][1] = m_v[2][1] = 1.0f;
        m_indices[1] = 1;
        m_indices[2] = 1;
    } else {
        m_indices[1] = 0;
        m_indices[2] = 0;
    }
#endif
    RwRGBA clear = {0, 0, 0, 0};
    RwCameraClear(m_camera, &clear, rwCAMERACLEARIMAGE);
    RpWorld *world = RwCameraGetWorld(m_camera);
    if (world) {
        RpWorldRemoveCamera(world, m_camera);
    }
}

void Glare::PostGlare() {
    if (!m_rasters[0][0]) {
        return;
    }
    if (!m_parameters.m_enable) {
        return;
    }
    if (!m_parameters.m_enable2 && !m_parameters.m_enable4) {
        return;
    }
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    if (!(m_camera = system->GetCamera())) {
        return;
    }
    RwInt32 srcBlend, destBlend;
    RwBool zTest, zWrite;
    RwInt32 address;
    RwBool alpha;
    RwInt32 shade, filter;
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &destBlend);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTest);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
    RwRenderStateGet(rwRENDERSTATETEXTUREADDRESS, &address);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &alpha);
    RwRenderStateGet(rwRENDERSTATESHADEMODE, &shade);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &filter);
    // The GameCube original detaches the depth raster (stores null), restoring neither it nor
    // ZWRITEENABLE; the PS2 version restores frameBuffer and zBuffer after Render().
    m_camera->zBuffer = 0;
    if (RwCameraBeginUpdate(m_camera)) {
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS,
                         reinterpret_cast<void *>(std::uintptr_t(rwTEXTUREADDRESSCLAMP)));
        RwRenderStateSet(rwRENDERSTATESHADEMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwSHADEMODEGOURAUD)));
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(rwFILTERLINEAR)));
        RwCameraEndUpdate(m_camera);
    }
#ifdef PLATFORM_PS2
    int i, j;
    for (i = 1; i < 3; i++) {
        for (j = 0; j < 2; j++) {
            RpSkyTexCacheRasterLock(m_rasters[i][j]->parent, TRUE);
        }
    }
#else
    RwGameCubeCameraTextureFlush(m_rasters[0][0], FALSE);
#endif
    Render();
#ifdef PLATFORM_PS2
    m_camera->frameBuffer = m_frameBuffer;
    m_camera->zBuffer = m_zBuffer;
#endif
    if (RwCameraBeginUpdate(m_camera)) {
        SetQuad(0.0f, 0.0f, m_frameBuffer->width, m_frameBuffer->height, m_u[0][0], m_v[0][0],
                m_u[0][1], m_v[0][1]);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
#ifdef PLATFORM_PS2
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_rasters[0][0]->parent);
#else
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_rasters[0][1]->parent);
#endif
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_quad, 4);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, reinterpret_cast<void *>(std::uintptr_t(srcBlend)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(destBlend)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(zTest)));
        RwRenderStateSet(rwRENDERSTATETEXTUREADDRESS,
                         reinterpret_cast<void *>(std::uintptr_t(address)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(alpha)));
        RwRenderStateSet(rwRENDERSTATESHADEMODE, reinterpret_cast<void *>(std::uintptr_t(shade)));
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(filter)));
        RwCameraEndUpdate(m_camera);
    }
#ifdef PLATFORM_PS2
    for (i = 1; i < 3; i++) {
        for (j = 0; j < 2; j++) {
            RpSkyTexCacheRasterLock(m_rasters[i][j]->parent, FALSE);
        }
    }
    RpSkyTexCacheRasterLock(m_rasters[0][0]->parent, FALSE);
#endif
}

void Glare::SetQuad(float x, float y, float width, float height, float u0, float v0, float u1,
                    float v1) {
    float left, top, right, bottom;
    float leftU, topV, rightU, bottomV;
    if (x >= 0.0f) {
        left = x;
        right = width;
        leftU = u0;
        rightU = u1 - (u1 - u0) * (x / width);
    } else {
        left = 0.0f;
        right = width + x;
        leftU = u0 - (u1 - u0) * (x / width);
        rightU = u1;
    }
    if (y >= 0.0f) {
        top = y;
        bottom = height;
        topV = v0;
        bottomV = v1 - (v1 - v0) * (y / height);
    } else {
        top = 0.0f;
        bottom = height + y;
        topV = v0 - (v1 - v0) * (y / height);
        bottomV = v1;
    }
    m_quad[0].x = left;
    m_quad[0].y = top;
    m_quad[0].u = leftU;
    m_quad[0].v = topV;
    m_quad[1].x = left;
    m_quad[1].y = bottom;
    m_quad[1].u = leftU;
    m_quad[1].v = bottomV;
    m_quad[2].x = right;
    m_quad[2].y = top;
    m_quad[2].u = rightU;
    m_quad[2].v = topV;
    m_quad[3].x = right;
    m_quad[3].y = bottom;
    m_quad[3].u = rightU;
    m_quad[3].v = bottomV;
}

/* Draws source in the size of destination, multiplied by the gray level color. On GameCube it
 * copies the result to destination; on PS2 it draws directly into destination. */
void Glare::Downsample(RwRaster *destination, RwRaster *source, unsigned char color) {
#ifdef PLATFORM_PS2
    RwRGBA clear = {0, 0, 0, 0};
    clear.alpha = color;
    m_camera->frameBuffer = destination;
    RwCameraClear(m_camera, &clear, rwCAMERACLEARIMAGE);
    if (source && RwCameraBeginUpdate(m_camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, source->parent);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDDESTALPHA)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
        SetQuad(-0.5f, -0.5f, destination->width, destination->height, m_u[m_indices[0]][0],
                m_v[m_indices[0]][0], m_u[m_indices[0]][1], m_v[m_indices[0]][1]);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_quad, 4);
        RwCameraEndUpdate(m_camera);
    }
#else
    for (int i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&m_quad[i], color, color, color, 0xFF);
    }
    if (source && RwCameraBeginUpdate(m_camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, source->parent);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
        SetQuad(-0.5f, -0.5f, destination->width, destination->height, m_u[m_indices[0]][0],
                m_v[m_indices[0]][0], m_u[m_indices[0]][1], m_v[m_indices[0]][1]);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_quad, 4);
        RwCameraEndUpdate(m_camera);
    }
    RwGameCubeCameraTextureFlush(destination, FALSE);
    for (int i = 0; i < 4; i++) {
        RwIm2DVertexSetIntRGBA(&m_quad[i], 0xFF, 0xFF, 0xFF, 0xFF);
    }
#endif
}

void Glare::BlurRaster(RwRaster **rasters, int *index, int xCount, int yCount, float distance) {
    RwRGBA clear = {0, 0, 0, 255};
    float xDistance = distance;
    float yDistance = distance;
    if (xCount != 0) {
#ifdef PLATFORM_PS2
        m_camera->frameBuffer = rasters[!(*index)];
#endif
        RwCameraClear(m_camera, &clear, rwCAMERACLEARIMAGE);
        if (RwCameraBeginUpdate(m_camera)) {
            RwRenderStateSet(rwRENDERSTATESRCBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
            RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, rasters[*index]->parent);
            SetQuad(-0.5f, -0.5f, rasters[*index]->width, rasters[*index]->height,
                    m_u[m_indices[0]][0], m_v[m_indices[0]][0], m_u[m_indices[0]][1],
                    m_v[m_indices[0]][1]);
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_quad, 4);
            float sign = 1.0f;
            for (int i = 0; i < xCount; i++) {
                SetQuad(sign * xDistance * (i / 2 + 1) - 0.5f, -0.5f, rasters[*index]->width,
                        rasters[*index]->height, m_u[m_indices[0]][0], m_v[m_indices[0]][0],
                        m_u[m_indices[0]][1], m_v[m_indices[0]][1]);
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_quad, 4);
                sign = sign > 0.0f ? -1.0f : 1.0f;
            }
            RwCameraEndUpdate(m_camera);
        }
#ifdef PLATFORM_PS2
        *index = !(*index);
#else
        RwGameCubeCameraTextureFlush(rasters[*index], FALSE);
#endif
    }
    if (yCount != 0) {
#ifdef PLATFORM_PS2
        m_camera->frameBuffer = rasters[!(*index)];
#endif
        RwCameraClear(m_camera, &clear, rwCAMERACLEARIMAGE);
        if (RwCameraBeginUpdate(m_camera)) {
            RwRenderStateSet(rwRENDERSTATESRCBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
            RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, rasters[*index]->parent);
            SetQuad(-0.5f, -0.5f, rasters[*index]->width, rasters[*index]->height,
                    m_u[m_indices[0]][0], m_v[m_indices[0]][0], m_u[m_indices[0]][1],
                    m_v[m_indices[0]][1]);
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_quad, 4);
            float sign = 1.0f;
            for (int i = 0; i < yCount; i++) {
                SetQuad(-0.5f, sign * yDistance * (i / 2 + 1) - 0.5f, rasters[*index]->width,
                        rasters[*index]->height, m_u[m_indices[0]][0], m_v[m_indices[0]][0],
                        m_u[m_indices[0]][1], m_v[m_indices[0]][1]);
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_quad, 4);
                sign = sign > 0.0f ? -1.0f : 1.0f;
            }
            RwCameraEndUpdate(m_camera);
        }
#ifdef PLATFORM_PS2
        *index = !(*index);
#else
        RwGameCubeCameraTextureFlush(rasters[*index], FALSE);
#endif
    }
}

/* Adds source to the camera's image in the size of area on GameCube, or directly into area on
 * PS2. */
void Glare::AddRaster(RwRaster *area, RwRaster *source) {
#ifdef PLATFORM_PS2
    m_camera->frameBuffer = area;
#endif
    if (RwCameraBeginUpdate(m_camera)) {
        SetQuad(0.0f, 0.0f, area->width, area->height, m_u[m_indices[0]][0], m_v[m_indices[0]][0],
                m_u[m_indices[0]][1], m_v[m_indices[0]][1]);
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, source->parent);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_quad, 4);
        RwCameraEndUpdate(m_camera);
    }
}

void Glare::Render() {
    if (m_parameters.m_enable2) {
        m_indices[0] = 0;
#ifdef PLATFORM_PS2
        Downsample(m_rasters[1][m_indices[1]], m_rasters[0][0], m_parameters.m_alpha2);
#else
        Downsample(m_rasters[1][m_indices[1]], m_rasters[0][0],
                   m_parameters.m_alpha2 * g_glareBaseAlphaScale);
#endif
        m_indices[0] = 1;
        BlurRaster(m_rasters[1], &m_indices[1], m_parameters.m_xRepeat2, m_parameters.m_yRepeat2,
                   m_parameters.m_shift2);
    }
    if (m_parameters.m_enable4) {
        if (m_parameters.m_getRasterFromBase) {
            m_indices[0] = 0;
#ifdef PLATFORM_PS2
            Downsample(m_rasters[2][m_indices[2]], m_rasters[0][0], m_parameters.m_alpha4);
#else
            Downsample(m_rasters[2][m_indices[2]], m_rasters[0][0],
                       m_parameters.m_alpha4 * g_glareBaseAlphaScale);
#endif
        } else if (m_parameters.m_enable2) {
            m_indices[0] = 1;
            Downsample(m_rasters[2][m_indices[2]], m_rasters[1][m_indices[1]],
                       m_parameters.m_alpha4);
        } else {
            m_indices[0] = 0;
#ifdef PLATFORM_PS2
            Downsample(m_rasters[2][m_indices[2]], m_rasters[0][0], m_parameters.m_alpha4);
#else
            Downsample(m_rasters[2][m_indices[2]], m_rasters[0][0],
                       m_parameters.m_alpha4 * g_glareBaseAlphaScale);
#endif
        }
        m_indices[0] = 2;
        BlurRaster(m_rasters[2], &m_indices[2], m_parameters.m_xRepeat4, m_parameters.m_yRepeat4,
                   m_parameters.m_shift4);
    }
#ifndef PLATFORM_PS2
    RwRGBA clear = {0, 0, 0, 0};
    RwCameraClear(m_camera, &clear, rwCAMERACLEARIMAGE);
#endif
    if (m_parameters.m_writeBackToBase) {
        if (m_parameters.m_enable2) {
            m_indices[0] = 1;
            AddRaster(m_rasters[0][0], m_rasters[1][m_indices[1]]);
        }
        if (m_parameters.m_enable4) {
            m_indices[0] = 2;
            AddRaster(m_rasters[0][0], m_rasters[2][m_indices[2]]);
        }
    } else {
        if (m_parameters.m_enable4) {
            if (m_parameters.m_enable2) {
#ifndef PLATFORM_PS2
                m_indices[0] = 1;
                AddRaster(m_rasters[1][m_indices[1]], m_rasters[1][m_indices[1]]);
#endif
                m_indices[0] = 2;
                AddRaster(m_rasters[1][m_indices[1]], m_rasters[2][m_indices[2]]);
#ifndef PLATFORM_PS2
                RwGameCubeCameraTextureFlush(m_rasters[1][m_indices[1]], FALSE);
                RwCameraClear(m_camera, &clear, rwCAMERACLEARIMAGE);
#endif
            } else {
                m_indices[0] = 2;
                AddRaster(m_rasters[0][0], m_rasters[2][m_indices[2]]);
            }
        }
        if (m_parameters.m_enable2) {
            m_indices[0] = 1;
            AddRaster(m_rasters[0][0], m_rasters[1][m_indices[1]]);
        }
    }
#ifndef PLATFORM_PS2
    m_indices[0] = 0;
    AddRaster(m_rasters[0][0], m_rasters[0][0]);
#endif
}

} // namespace RW3
} // namespace Effect
