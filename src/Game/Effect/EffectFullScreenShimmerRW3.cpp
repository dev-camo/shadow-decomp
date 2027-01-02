/* RW3 FullScreenShimmer and EffectShimmerRW3 methods (file name inferred from
 * FullScreenShimmer). */
/* Matching workaround: <cmath> stands before the headers as in EffectBlurRW3.cpp. */
#include <cmath>
#include "Game/Effect/EffectFullScreenShimmerRW3.h"
#include "Game/Effect/EffectShimmerRW3.h"
#include "Game/Effect/EffectSystemRW3.h"
#include "Game/Effect/EffectFileData.h"
#include "Game/Math/SharedConstants.h"
#include <cstdint>

namespace Effect {
namespace RW3 {

void EffectManagerRW3::CreateFullScreenShimmer(const FullScreenShimmerParam *parameters) {
    m_fullScreenShimmer = new FullScreenShimmer(this, parameters);
}

void EffectManagerRW3::DestroyFullScreenShimmer() {
    if (m_fullScreenShimmer) {
        delete m_fullScreenShimmer;
        m_fullScreenShimmer = 0;
    }
}

void EffectManagerRW3::UpdateFullScreenShimmer(float deltaTime) {
    if (m_fullScreenShimmer) {
        m_fullScreenShimmer->Update(deltaTime);
    }
}

void EffectManagerRW3::DrawFullScreenShimmer() {
    if (m_fullScreenShimmer) {
        m_fullScreenShimmer->Draw();
    }
}

void EffectManagerRW3::SetFullScreenShimmerParam(const FullScreenShimmerParam &parameters) {
    if (m_fullScreenShimmer) {
        m_fullScreenShimmer->SetParam(parameters);
    }
}

FullScreenShimmerParam EffectManagerRW3::GetFullScreenShimmerParam() {
    if (m_fullScreenShimmer) {
        return m_fullScreenShimmer->GetParam();
    }
    FullScreenShimmerParam result;
    return result;
}

FullScreenShimmer::FullScreenShimmer(EffectManagerRW3 *manager,
                                     const FullScreenShimmerParam *parameters)
    : m_manager(manager) {
    //! @bug The original early returns at USA (GUPE8P) 0x80436DDC / 0x80436DFC (Japan (GUPJ8P)
    //! 0x8043741C / 0x8043743C, PAL (GUPP8P) 0x80437E2C / 0x80437E4C) leave m_raster,
    //! m_ownedRaster, m_dynamicVertices, m_grid, m_rowOffsets, and m_columnOffsets uninitialized;
    //! ~FullScreenShimmer calls ReleaseGrid and checks m_ownedRaster, and Update/Draw check the
    //! grid pointers and m_raster. Portable builds clear those pointers before checking system and
    //! camera.
#ifndef SHADOW_MATCHING
    m_raster = 0;
    m_ownedRaster = 0;
    m_grid = 0;
    m_dynamicVertices = 0;
    m_rowOffsets = 0;
    m_columnOffsets = 0;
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
        m_raster = m_ownedRaster =
            RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888);
        RwRasterSubRaster(
            m_raster,
            RwRasterCreate(rect.w, rect.h, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888),
            &rect);
    }
    float nearZ = RwIm2DGetNearScreenZ();
    float nearPlane = camera->nearPlane;
    float recipZ = 1.0f / nearPlane;
    for (int i = 0; i < 4; i++) {
        m_quad[i].z = nearZ;
        RwIm2DVertexSetCameraZ(&m_quad[i], nearPlane);
        RwIm2DVertexSetRecipCameraZ(&m_quad[i], recipZ);
        RwIm2DVertexSetIntRGBA(&m_quad[i], 0xFF, 0xFF, 0xFF, 0xFF);
    }
    m_baseWidth = rect.w;
    m_baseHeight = rect.h;
#ifdef SHADOW_MATCHING
    m_grid = 0;
    m_dynamicVertices = 0;
    m_rowOffsets = 0;
    m_columnOffsets = 0;
#endif
    if (parameters) {
        SetParam(parameters);
    } else {
        m_parameters.m_enable = false;
    }
}

FullScreenShimmer::~FullScreenShimmer() {
    ReleaseGrid();
    if (m_ownedRaster) {
        if (m_ownedRaster->parent != m_ownedRaster) {
            RwRasterDestroy(m_ownedRaster->parent);
        }
        RwRasterDestroy(m_ownedRaster);
        m_ownedRaster = 0;
    }
    m_raster = 0;
}

void FullScreenShimmer::SetParam(const FullScreenShimmerParam *parameters) {
    if (parameters) {
        SetParam(*parameters);
    }
}

void FullScreenShimmer::SetParam(const FullScreenShimmerParam &parameters) {
    FullScreenShimmerParam previous(m_parameters);
    m_parameters = parameters;
    if (m_parameters.m_height.m_divisions < 1) {
        m_parameters.m_height.m_divisions = 1;
    }
    if (m_parameters.m_width.m_divisions < 1) {
        m_parameters.m_width.m_divisions = 1;
    }
    if (!m_parameters.m_enable) {
        return;
    }

    if (previous.m_width.m_divisions != m_parameters.m_width.m_divisions ||
        previous.m_height.m_divisions != m_parameters.m_height.m_divisions) {
        AllocateGrid();
    } else if (previous.m_width.m_rangeMax != m_parameters.m_width.m_rangeMax ||
               previous.m_width.m_rangeMin != m_parameters.m_width.m_rangeMin ||
               previous.m_height.m_rangeMax != m_parameters.m_height.m_rangeMax ||
               previous.m_height.m_rangeMin != m_parameters.m_height.m_rangeMin) {
        m_gridHeight = 0;
        m_gridWidth = 0;
    }
}

FullScreenShimmerParam FullScreenShimmer::GetParam() {
    return m_parameters;
}

void FullScreenShimmer::ReleaseGrid() {
    if (m_grid) {
        delete[] m_grid;
        m_grid = NULL;
    }
    if (m_dynamicVertices) {
        delete[] m_dynamicVertices;
        m_dynamicVertices = NULL;
    }
    if (m_columnOffsets) {
        delete[] m_columnOffsets;
        m_columnOffsets = NULL;
    }
    if (m_rowOffsets) {
        delete[] m_rowOffsets;
        m_rowOffsets = NULL;
    }
}

void FullScreenShimmer::AllocateGrid() {
    ReleaseGrid();
    m_gridCount = (m_parameters.m_width.m_divisions + 1) * (m_parameters.m_height.m_divisions + 1);
    m_grid = new ShimmerGridPoint[m_gridCount];
    m_vertexCount = (m_parameters.m_width.m_divisions + 1) * 2 * m_parameters.m_height.m_divisions;
    m_dynamicVertices = new RwIm2DVertex[m_vertexCount];
    m_columnOffsets = new float[m_parameters.m_width.m_divisions + 1];
    m_rowOffsets = new float[m_parameters.m_height.m_divisions + 1];
    if (!m_grid || !m_dynamicVertices || !m_columnOffsets || !m_rowOffsets) {
        ReleaseGrid();
    }
    // The original continues after allocation failure and checks neither the cast nor the camera.
    // On GameCube the camera-Z macros drop their arguments unevaluated; keep the reads PS2-only.
    RwIm2DVertex *vertex = m_dynamicVertices;
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    RwCamera *camera = system->GetCamera();
    float nearZ = RwIm2DGetNearScreenZ();
#ifdef PLATFORM_PS2
    float nearPlane = camera->nearPlane;
    float recipZ = 1.0f / nearPlane;
#endif
    for (int row = 0; row < m_parameters.m_height.m_divisions; row++) {
        for (int column = 0; column < m_parameters.m_width.m_divisions + 1; column++) {
            for (int side = 0; side < 2; side++) {
                vertex->z = nearZ;
#ifdef PLATFORM_PS2
                RwIm2DVertexSetCameraZ(vertex, nearPlane);
                RwIm2DVertexSetRecipCameraZ(vertex, recipZ);
#else
                RwIm2DVertexSetRecipCameraZ(vertex, 1.0f / camera->nearPlane);
#endif
                RwIm2DVertexSetIntRGBA(vertex, 0xFF, 0xFF, 0xFF, 0xFF);
                vertex++;
            }
        }
    }
    m_gridHeight = 0;
    m_gridWidth = 0;
    m_phaseW = 0.0f;
    m_phaseH = 0.0f;
}

void FullScreenShimmer::LayoutGrid() {
    float xScale = static_cast<float>(m_baseWidth) / m_gridWidth;
    float xRange[2] = {(m_parameters.m_width.m_rangeMin - 0.5f) * xScale + 0.5f,
                       (m_parameters.m_width.m_rangeMax - 0.5f) * xScale + 0.5f};
    int i;
    for (i = 0; i < 2; i++) {
        if (xRange[i] > 1.0f) {
            xRange[i] = 1.0f;
        }
        if (xRange[i] < 0.0f) {
            xRange[i] = 0.0f;
        }
    }
    float xStep = m_gridWidth * (xRange[1] - xRange[0]) / m_parameters.m_width.m_divisions;
    float xOrigin = xRange[0] * m_gridWidth;
    float yScale = static_cast<float>(m_baseHeight) / m_gridHeight;
    float yRange[2] = {(m_parameters.m_height.m_rangeMin - 0.5f) * yScale + 0.5f,
                       (m_parameters.m_height.m_rangeMax - 0.5f) * yScale + 0.5f};
    for (i = 0; i < 2; i++) {
        if (yRange[i] > 1.0f) {
            yRange[i] = 1.0f;
        }
        if (yRange[i] < 0.0f) {
            yRange[i] = 0.0f;
        }
    }
    float yStep = m_gridHeight * (yRange[1] - yRange[0]) / m_parameters.m_height.m_divisions;
    float yOrigin = yRange[0] * m_gridHeight;
    for (i = 0; i < m_parameters.m_height.m_divisions + 1; i++) {
        for (int j = 0; j < m_parameters.m_width.m_divisions + 1; j++) {
            ShimmerGridPoint *point = &m_grid[i * (m_parameters.m_width.m_divisions + 1) + j];
            point->x = xStep * j + xOrigin;
            point->y = yStep * i + yOrigin;
            if (i == 0 || j == 0 || i == m_parameters.m_height.m_divisions ||
                j == m_parameters.m_width.m_divisions) {
                point->weight = 0.0f;
            } else {
                point->weight = 1.0f;
            }
        }
    }
}

void FullScreenShimmer::Update(float deltaTime) {
    if (!m_parameters.m_enable) {
        return;
    }
    if (!m_grid || !m_dynamicVertices || !m_columnOffsets || !m_rowOffsets) {
        AllocateGrid();
        if (!m_grid || !m_dynamicVertices || !m_columnOffsets || !m_rowOffsets) {
            return;
        }
    }
    if (m_gridWidth == 0 || m_gridHeight == 0) {
        return;
    }
    m_phaseH += deltaTime;
    m_phaseW += deltaTime;
    // The original does not reject zero or negative periods.
    while (m_phaseH > m_parameters.m_height.m_cycle) {
        m_phaseH -= m_parameters.m_height.m_cycle;
    }
    while (m_phaseW > m_parameters.m_width.m_cycle) {
        m_phaseW -= m_parameters.m_width.m_cycle;
    }
    float twoPi = 2.0f * g_pi;
    float rowPhase = twoPi * m_phaseW / m_parameters.m_width.m_cycle;
    float rowStep = twoPi * m_gridHeight /
                    (m_parameters.m_height.m_divisions * m_parameters.m_height.m_waveLength);
    int i;
    for (i = 0; i < m_parameters.m_height.m_divisions + 1; i++) {
        m_rowOffsets[i] = m_parameters.m_height.m_amplitude * std::sin(i * rowStep + rowPhase);
    }
    float columnPhase = twoPi * m_phaseH / m_parameters.m_height.m_cycle;
    float columnStep = twoPi * m_gridWidth /
                       (m_parameters.m_width.m_divisions * m_parameters.m_width.m_waveLength);
    for (i = 0; i < m_parameters.m_width.m_divisions + 1; i++) {
        m_columnOffsets[i] =
            m_parameters.m_width.m_amplitude * std::sin(i * columnStep + columnPhase);
    }
    RwIm2DVertex *vertex = m_dynamicVertices;
    int columns = m_parameters.m_width.m_divisions + 1;
    for (i = 0; i < m_parameters.m_height.m_divisions; i++) {
        for (int j = 0; j < columns; j++) {
            int column = i % 2 != 0 ? m_parameters.m_width.m_divisions - j : j;
            float weight;
            float offsetY = m_columnOffsets[column];
            for (int k = 0; k < 2; k++) {
                ShimmerGridPoint *point = &m_grid[(i + k) * columns + column];
                weight = point->weight;
                vertex->x = m_rowOffsets[i + k] * weight + point->x;
                vertex->y = offsetY * weight + point->y;
                vertex++;
            }
        }
    }
}

void FullScreenShimmer::Draw() {
    if (!m_parameters.m_enable) {
        return;
    }
    if (!m_grid || !m_dynamicVertices || !m_columnOffsets || !m_rowOffsets) {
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
    RwUInt32 parentWidth = parent->width;
    RwUInt32 parentHeight = parent->height;
    float u[2] = {(xOffset + 0.5f) / parentWidth, (xOffset + rect.w + 0.5f) / parentWidth};
    float v[2] = {(yOffset + 0.5f) / parentHeight, (yOffset + rect.h + 0.5f) / parentHeight};
    int i;
    for (i = 0; i < 4; i++) {
        m_quad[i].x = (i / 2) * rect.w;
        m_quad[i].y = (i % 2) * rect.h;
        m_quad[i].u = u[i / 2];
        m_quad[i].v = v[i % 2];
    }
    if (rect.w != m_gridWidth || rect.h != m_gridHeight) {
        m_gridWidth = rect.w;
        m_gridHeight = rect.h;
        LayoutGrid();
        Update(0.0f);
    }
    RwIm2DVertex *vertex = m_dynamicVertices;
    unsigned char alpha = m_parameters.m_alpha;
    int j;
    int column;
    int k;
    ShimmerGridPoint *point;
    int columns = m_parameters.m_width.m_divisions + 1;
    for (i = 0; i < m_parameters.m_height.m_divisions; i++) {
        for (j = 0; j < columns; j++) {
            column = i % 2 != 0 ? m_parameters.m_width.m_divisions - j : j;
            for (k = 0; k < 2; k++) {
                point = &m_grid[(i + k) * columns + column];
                vertex->u = (u[1] - u[0]) * (point->x / m_gridWidth) + u[0];
                vertex->v = (v[1] - v[0]) * (point->y / m_gridHeight) + v[0];
                RwIm2DVertexSetIntRGBA(vertex, 0xFF, 0xFF, 0xFF, alpha);
                vertex++;
            }
        }
    }
    RwInt32 srcBlend;
    RwInt32 dstBlend;
    RwInt32 filter;
    RwBool vertexAlpha;
    RwBool zTest;
    RwBool zWrite;
    RwBool fog;
    RwInt32 cullMode;
    RwRenderStateGet(rwRENDERSTATESRCBLEND, &srcBlend);
    RwRenderStateGet(rwRENDERSTATEDESTBLEND, &dstBlend);
    RwRenderStateGet(rwRENDERSTATETEXTUREFILTER, &filter);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlpha);
    RwRenderStateGet(rwRENDERSTATEZTESTENABLE, &zTest);
    RwRenderStateGet(rwRENDERSTATEZWRITEENABLE, &zWrite);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fog);
    RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
#ifdef PLATFORM_PS2
    RpSkyTexCacheRasterLock(m_raster->parent, TRUE);
    camera->frameBuffer = m_raster;
    RwRGBA clear = {0, 0, 0, 0};
    RwCameraClear(camera, &clear, rwCAMERACLEARIMAGE);
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, parent);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_quad, 4);
        RwCameraEndUpdate(camera);
    }
    camera->frameBuffer = cameraRaster;
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_raster->parent);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVSRCALPHA)));
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_dynamicVertices, m_vertexCount);
        RwCameraEndUpdate(camera);
    }
    RpSkyTexCacheRasterLock(m_raster->parent, FALSE);
#else
    RwGameCubeCameraTextureFlush(m_raster->parent, FALSE);
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_raster->parent);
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
        RwRenderStateSet(rwRENDERSTATECULLMODE,
                         reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_dynamicVertices, m_vertexCount);
        RwCameraEndUpdate(camera);
    }
#endif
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
        RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(std::uintptr_t(cullMode)));
        RwCameraEndUpdate(camera);
    }
}

EffectShimmerRW3::EffectShimmerRW3(System::EffectElementDefinition *definition,
                                   System::EffectLaunchInfo *info, System::EffectManager *manager)
    : System::EffectShimmer(definition, info, manager), m_vertices(0), m_grid(0), m_offsetsX(0),
      m_offsetsY(0) {
    m_size -= sizeof(System::EffectShimmer);
    m_size += sizeof(EffectShimmerRW3);
    if (!IsActive()) {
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
    float nearZ = RwIm2DGetNearScreenZ();
    float nearPlane = camera->nearPlane;
    float recipZ = 1.0f / nearPlane;
    m_quad[0].z = nearZ;
    RwIm2DVertexSetCameraZ(&m_quad[0], nearPlane);
    RwIm2DVertexSetRecipCameraZ(&m_quad[0], recipZ);
    m_quad[1].z = nearZ;
    RwIm2DVertexSetCameraZ(&m_quad[1], nearPlane);
    RwIm2DVertexSetRecipCameraZ(&m_quad[1], recipZ);
    m_quad[2].z = nearZ;
    RwIm2DVertexSetCameraZ(&m_quad[2], nearPlane);
    RwIm2DVertexSetRecipCameraZ(&m_quad[2], recipZ);
    m_quad[3].z = nearZ;
    RwIm2DVertexSetCameraZ(&m_quad[3], nearPlane);
    RwIm2DVertexSetRecipCameraZ(&m_quad[3], recipZ);
    RwIm2DVertexSetIntRGBA(&m_quad[0], 0xFF, 0xFF, 0xFF, 0xFF);
    RwIm2DVertexSetIntRGBA(&m_quad[1], 0xFF, 0xFF, 0xFF, 0xFF);
    RwIm2DVertexSetIntRGBA(&m_quad[2], 0xFF, 0xFF, 0xFF, 0xFF);
    RwIm2DVertexSetIntRGBA(&m_quad[3], 0xFF, 0xFF, 0xFF, 0xFF);
    m_phaseX = m_phaseY = 0.0f;
    m_gridCount = (m_divisions[0] + 1) * (m_divisions[1] + 1);
    m_grid = static_cast<RwV3d *>(system->Allocate(sizeof(RwV3d) * m_gridCount));
    if (!m_grid) {
        Deactivate();
        return;
    }
    m_size += sizeof(RwV3d) * m_gridCount;
    float stepX = m_dimensions[0] / m_divisions[0];
    float stepY = m_dimensions[1] / m_divisions[1];
    int i;
    for (i = 0; i < m_divisions[1] + 1; i++) {
        for (int j = 0; j < m_divisions[0] + 1; j++) {
            RwV3d *point = &m_grid[i * (m_divisions[0] + 1) + j];
            point->x = stepX * j - m_dimensions[0] * 0.5f;
            point->y = stepY * i - m_dimensions[1] * 0.5f;
            point->z = 0.0f;
        }
    }
    m_vertexCount = (m_divisions[0] + 1) * 2 * m_divisions[1];
    if (m_divisions[1] > 1) {
        m_vertexCount -= m_divisions[1] - 1;
    }
    m_vertices =
        static_cast<RwIm2DVertex *>(system->Allocate(sizeof(RwIm2DVertex) * m_vertexCount));
    if (!m_vertices) {
        Deactivate();
        return;
    }
    m_size += sizeof(RwIm2DVertex) * m_vertexCount;
    for (i = 0; i < m_vertexCount; i++) {
        m_vertices[i].z = nearZ;
        RwIm2DVertexSetCameraZ(&m_vertices[i], nearPlane);
        RwIm2DVertexSetRecipCameraZ(&m_vertices[i], recipZ);
        RwIm2DVertexSetIntRGBA(&m_vertices[i], 0xFF, 0xFF, 0xFF, 0xFF);
    }
    switch (m_parameters->type) {
    case System::EFFECT_SHIMMER_WAVE:
        //! @bug Each allocation request and m_size increment uses sizeof(float) * m_divisions[i]
        //! + 1, three bytes short of the (m_divisions[i] + 1) float arrays written by Update and
        //! read by Render (the 16-byte aligned game heap rounds both sizes to the same block, so
        //! this is a short request and m_size accounting error). Builds without SHADOW_MATCHING
        //! request and account for sizeof(float) * (m_divisions[i] + 1).
#ifdef SHADOW_MATCHING
        m_offsetsX = static_cast<float *>(system->Allocate(sizeof(float) * m_divisions[0] + 1));
#else
        m_offsetsX = static_cast<float *>(system->Allocate(sizeof(float) * (m_divisions[0] + 1)));
#endif
        if (!m_offsetsX) {
            Deactivate();
            return;
        }
#ifdef SHADOW_MATCHING
        m_size += sizeof(float) * m_divisions[0] + 1;
        m_offsetsY = static_cast<float *>(system->Allocate(sizeof(float) * m_divisions[1] + 1));
#else
        m_size += sizeof(float) * (m_divisions[0] + 1);
        m_offsetsY = static_cast<float *>(system->Allocate(sizeof(float) * (m_divisions[1] + 1)));
#endif
        if (!m_offsetsY) {
            Deactivate();
            return;
        }
#ifdef SHADOW_MATCHING
        m_size += sizeof(float) * m_divisions[1] + 1;
#else
        m_size += sizeof(float) * (m_divisions[1] + 1);
#endif
        break;
    }
}

EffectShimmerRW3::~EffectShimmerRW3() {
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (system) {
        if (m_grid) {
            system->Free(m_grid);
        }
        if (m_vertices) {
            system->Free(m_vertices);
        }
        if (m_offsetsX) {
            system->Free(m_offsetsX);
        }
        if (m_offsetsY) {
            system->Free(m_offsetsY);
        }
    }
}

void EffectShimmerRW3::Update(float deltaTime) {
    System::EffectShimmer::Update(deltaTime);
    if (!IsActive()) {
        return;
    }
    if (IsPaused()) {
        return;
    }
    if (!m_grid || !m_vertices) {
        return;
    }
    float twoPi = 2.0f * g_pi;
    switch (m_parameters->type) {
    case System::EFFECT_SHIMMER_WAVE: {
        m_phaseX += deltaTime / 60.0f;
        m_phaseY += deltaTime / 60.0f;
        if (m_cycle.x > 0.0001f) {
            while (m_phaseX > m_cycle.x) {
                m_phaseX -= m_cycle.x;
            }
        }
        if (m_cycle.y > 0.0001f) {
            while (m_phaseY > m_cycle.y) {
                m_phaseY -= m_cycle.y;
            }
        }
        RwV2d step;
        RwV2d phase;
        step.x = twoPi * m_dimensions[0] / (m_divisions[0] * m_waveLength.x);
        phase.x = twoPi * m_phaseX / m_cycle.x;
        step.y = twoPi * m_dimensions[1] / (m_divisions[1] * m_waveLength.y);
        phase.y = twoPi * m_phaseY / m_cycle.y;
        int i;
        for (i = 0; i < m_divisions[0] + 1; i++) {
            m_offsetsX[i] = m_amplitude.x * std::sin(i * step.x + phase.x);
        }
        for (i = 0; i < m_divisions[1] + 1; i++) {
            m_offsetsY[i] = m_amplitude.y * std::sin(i * step.y + phase.y);
        }
        break;
    }
    case System::EFFECT_SHIMMER_RADIAL:
        m_phaseX += deltaTime / 60.0f;
        if (m_repetitions == 0 && m_cycle.x > 0.0001f) {
            while (m_phaseX > m_cycle.x) {
                m_phaseX -= m_cycle.x;
            }
        }
        break;
    }
}

void EffectShimmerRW3::Render() {
    if (!IsActive()) {
        return;
    }
    if (IsHidden()) {
        return;
    }
    if (!m_grid || !m_vertices) {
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
    EffectManagerRW3 *manager = dynamic_cast<EffectManagerRW3 *>(m_manager);
    RwRaster *raster = manager->GetRaster();
    if (!raster) {
        return;
    }
#ifdef PLATFORM_PS2
    RwRaster *parent = GetSkyDrawRaster();
#else
    RwRaster *parent = cameraRaster->parent;
#endif
    if (!parent) {
        return;
    }
    RwMatrix *viewMatrix = &camera->viewMatrix;
    RwV3d position = {m_previousTranslation.x, m_previousTranslation.y, m_previousTranslation.z};
    RwV3dTransformPoint(&position, &position, viewMatrix);
    float farPlane = camera->farPlane;
    float nearPlane = camera->nearPlane;
    if (position.z < nearPlane) {
        return;
    }
    if (position.z > farPlane) {
        return;
    }
    RwInt16 xOffset;
    RwInt16 yOffset;
    RwRasterGetOffset(cameraRaster, &xOffset, &yOffset);
    RwRect rect;
    rect.x = xOffset;
    rect.y = yOffset;
    rect.w = cameraRaster->width;
    rect.h = cameraRaster->height;
    RwRasterSubRaster(raster, raster->parent, &rect);
    float width = static_cast<float>(rect.w);
    float height = static_cast<float>(rect.h);
    RwUInt32 parentWidth = parent->width;
    RwUInt32 parentHeight = parent->height;
    float u[2] = {(xOffset + 0.5f) / parentWidth, (xOffset + rect.w + 0.5f) / parentWidth};
    float v[2] = {(yOffset + 0.5f) / parentHeight, (yOffset + rect.h + 0.5f) / parentHeight};
    float scale = 1.0f / position.z;
    float farZ = RwIm2DGetFarScreenZ();
    float nearZ = RwIm2DGetNearScreenZ();
    float depth = (farZ - nearZ) / (farPlane - nearPlane) * (position.z - nearPlane) *
                      (farPlane / position.z) +
                  nearZ;
    RwV2d center = {position.x * rect.w * scale, position.y * rect.h * scale};
    scale = (rect.w > rect.h ? rect.w : rect.h) * scale;
    int i;
    int j;
    int k;
    int column;
    int index;
    int vertexIndex;
    RwV2d point;
    RwV2d falloff;
    RwV2d wave;
    RwV2d frequency;
    RwV2d phase;
    for (i = 0; i < 4; i++) {
        switch (i) {
        case 0:
            index = 0;
            break;
        case 1:
            index = m_divisions[1] * (m_divisions[0] + 1);
            break;
        case 2:
            index = m_divisions[0];
            break;
        case 3:
            index = m_gridCount - 1;
            break;
        }
        point.x = m_grid[index].x * scale + center.x;
        point.y = m_grid[index].y * scale + center.y;
        if (point.x < 0.0f) {
            point.x = 0.0f;
        }
        if (point.x > width) {
            point.x = width;
        }
        if (point.y < 0.0f) {
            point.y = 0.0f;
        }
        if (point.y > height) {
            point.y = height;
        }
        m_quad[i].x = point.x;
        m_quad[i].y = point.y;
        m_quad[i].u = (u[1] - u[0]) * (point.x / rect.w) + u[0];
        m_quad[i].v = (v[1] - v[0]) * (point.y / rect.h) + v[0];
    }
    System::EffectShimmerDefinition *definition =
        static_cast<System::EffectShimmerDefinition *>(m_definition);
    unsigned char alpha = definition->alpha;
    float twoPi = 2.0f * g_pi;
    switch (m_parameters->type) {
    case System::EFFECT_SHIMMER_WAVE:
        for (i = 0; i < m_divisions[1]; i++) {
            for (j = 0; j < m_divisions[0] + 1; j++) {
                column = i % 2 != 0 ? m_divisions[0] - j : j;
                wave.y = m_offsetsX[column];
                for (k = 0; k < 2; k++) {
                    if (i != 0 && j == 0 && k == 0) {
                        continue;
                    }
                    index = (i + k) * (m_divisions[0] + 1) + column;
                    vertexIndex = (m_divisions[0] + 1) * 2 * i + j * 2 + k - i;
                    falloff.x = m_grid[index].x / (m_dimensions[0] * 0.5f);
                    falloff.x = 1.0f - falloff.x * falloff.x;
                    falloff.y = m_grid[index].y / (m_dimensions[1] * 0.5f);
                    falloff.y = 1.0f - falloff.y * falloff.y;
                    falloff.x = falloff.x * falloff.y;
                    wave.x = m_offsetsY[i + k];
                    point.x = m_grid[index].x * scale + center.x;
                    if (point.x < 0.0f) {
                        m_vertices[vertexIndex].u = u[0];
                        m_vertices[vertexIndex].x = 0.0f;
                    } else if (point.x > rect.w) {
                        m_vertices[vertexIndex].u = u[0] + u[1];
                        m_vertices[vertexIndex].x = width;
                    } else {
                        m_vertices[vertexIndex].u = (u[1] - u[0]) * (point.x / rect.w) + u[0];
                        m_vertices[vertexIndex].x = wave.x * scale * falloff.x + point.x;
                    }
                    point.y = m_grid[index].y * scale + center.y;
                    if (point.y < 0.0f) {
                        m_vertices[vertexIndex].v = v[0];
                        m_vertices[vertexIndex].y = 0.0f;
                    } else if (point.y > rect.h) {
                        m_vertices[vertexIndex].v = v[0] + v[1];
                        m_vertices[vertexIndex].y = height;
                    } else {
                        m_vertices[vertexIndex].v = (v[1] - v[0]) * (point.y / rect.h) + v[0];
                        m_vertices[vertexIndex].y = wave.y * scale * falloff.x + point.y;
                    }
                    m_vertices[vertexIndex].z = depth;
                    RwIm2DVertexSetIntRGBA(&m_vertices[vertexIndex], 0xFF, 0xFF, 0xFF, alpha);
                }
            }
        }
        break;
    case System::EFFECT_SHIMMER_RADIAL: {
        bool finished = true;
        float repetitions = static_cast<float>(m_repetitions);
        frequency.x = twoPi / m_waveLength.x;
        phase.x = twoPi * m_phaseX / m_cycle.x;
        for (i = 0; i < m_divisions[1]; i++) {
            for (j = 0; j < m_divisions[0] + 1; j++) {
                column = i % 2 != 0 ? m_divisions[0] - j : j;
                for (k = 0; k < 2; k++) {
                    if (i != 0 && j == 0 && k == 0) {
                        continue;
                    }
                    index = (i + k) * (m_divisions[0] + 1) + column;
                    vertexIndex = (m_divisions[0] + 1) * 2 * i + j * 2 + k - i;
                    float radius = std::sqrt(m_grid[index].x * m_grid[index].x +
                                             m_grid[index].y * m_grid[index].y);
                    if (m_repetitions == 0) {
                        wave.x = std::sin(radius * frequency.x + phase.x) * m_amplitude.x;
                        finished = false;
                    } else {
                        wave.x = (m_phaseX - radius * m_cycle.x / m_waveLength.x) / m_cycle.x;
                        if (wave.x > repetitions) {
                            wave.x = 0.0f;
                        } else if (wave.x < 0.0f) {
                            wave.x = 0.0f;
                            finished = false;
                        } else {
                            wave.x = std::sin(twoPi * wave.x) * m_amplitude.x;
                            finished = false;
                        }
                    }
                    if (radius > 0.0001f) {
                        wave.x = wave.x / radius;
                    } else {
                        wave.x = 0.0f;
                    }
                    falloff.x = m_grid[index].x / (m_dimensions[0] * 0.5f);
                    falloff.x = 1.0f - falloff.x * falloff.x;
                    falloff.y = m_grid[index].y / (m_dimensions[1] * 0.5f);
                    falloff.y = 1.0f - falloff.y * falloff.y;
                    falloff.x = falloff.x * falloff.y;
                    point.x = m_grid[index].x * scale + center.x;
                    if (point.x < 0.0f) {
                        m_vertices[vertexIndex].u = u[0];
                        m_vertices[vertexIndex].x = 0.0f;
                    } else if (point.x > rect.w) {
                        m_vertices[vertexIndex].u = u[0] + u[1];
                        m_vertices[vertexIndex].x = width;
                    } else {
                        m_vertices[vertexIndex].u = (u[1] - u[0]) * (point.x / rect.w) + u[0];
                        // The radial path applies the vertical falloff twice.
                        m_vertices[vertexIndex].x =
                            m_grid[index].x * wave.x * scale * falloff.y * falloff.x + point.x;
                    }
                    point.y = m_grid[index].y * scale + center.y;
                    if (point.y < 0.0f) {
                        m_vertices[vertexIndex].v = v[0];
                        m_vertices[vertexIndex].y = 0.0f;
                    } else if (point.y > rect.h) {
                        m_vertices[vertexIndex].v = v[0] + v[1];
                        m_vertices[vertexIndex].y = height;
                    } else {
                        m_vertices[vertexIndex].v = (v[1] - v[0]) * (point.y / rect.h) + v[0];
                        m_vertices[vertexIndex].y =
                            m_grid[index].y * wave.x * scale * falloff.y * falloff.x + point.y;
                    }
                    m_vertices[vertexIndex].z = depth;
                    RwIm2DVertexSetIntRGBA(&m_vertices[vertexIndex], 0xFF, 0xFF, 0xFF, alpha);
                }
            }
        }
        if (finished) {
            Deactivate();
            return;
        }
        break;
    }
    }
#ifdef PLATFORM_PS2
    RpSkyTexCacheRasterLock(raster->parent, TRUE);
    camera->frameBuffer = raster;
    RwRGBA clear = {0, 0, 0, 0};
    RwCameraClear(camera, &clear, rwCAMERACLEARIMAGE);
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, parent);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDZERO)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_quad, 4);
        RwCameraEndUpdate(camera);
    }
    camera->frameBuffer = cameraRaster;
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster->parent);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, m_vertexCount);
        RwCameraEndUpdate(camera);
    }
    RpSkyTexCacheRasterLock(raster->parent, FALSE);
#else
    RwGameCubeCameraTextureFlush(raster->parent, FALSE);
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster->parent);
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDINVSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, m_vertexCount);
        RwCameraEndUpdate(camera);
    }
#endif
}

} // namespace RW3
} // namespace Effect
