/* RW3 Shimmer and parameter-state methods; original filename unknown. */
/* Matching workaround: <cmath> stands before the headers as in fn_8042D204.cpp. */
#include <cmath>
#include "Game/fn_804342CC.h"
#include "Game/EffectShimmerRW3.h"
#include "Game/EffectSystemRW3.h"
#include "Game/UnkEffectFileData.h"
#include "Game/SharedConstants.h"

namespace Effect {
namespace RW3 {

void EffectManagerRW3::fn_80437088(const UnkEffectRW3Param3 *parameters) {
    field_0x48 = new UnkEffectManagerRW3Data48(this, parameters);
}

void EffectManagerRW3::fn_80437044() {
    if (field_0x48 != 0) {
        delete field_0x48;
        field_0x48 = 0;
    }
}

void EffectManagerRW3::fn_80437018(float deltaTime) {
    if (field_0x48 != 0) {
        field_0x48->fn_80436128(deltaTime);
    }
}

void EffectManagerRW3::fn_80436FEC() {
    if (field_0x48 != 0) {
        field_0x48->fn_8043597C();
    }
}

void EffectManagerRW3::fn_80436FC0(const UnkEffectRW3Param3 &parameters) {
    if (field_0x48 != 0) {
        field_0x48->fn_80436AFC(parameters);
    }
}

UnkEffectRW3Param3 EffectManagerRW3::fn_80436F2C() {
    if (field_0x48 != 0) {
        return field_0x48->fn_80436A28();
    }
    UnkEffectRW3Param3 result;
    return result;
}

UnkEffectManagerRW3Data48::UnkEffectManagerRW3Data48(EffectManagerRW3 *manager,
                                                     const UnkEffectRW3Param3 *parameters)
    : m_manager(manager) {
    // The original leaves the remaining storage untouched when no camera is available.
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(fn_8042A5D0());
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
        m_raster = m_ownedRaster =
            RwRasterCreate(0, 0, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888);
        RwRasterSubRaster(
            m_raster,
            RwRasterCreate(rect.w, rect.h, 0, rwRASTERTYPECAMERATEXTURE | rwRASTERFORMAT8888),
            &rect);
    }
    float nearZ = RwIm2DGetNearScreenZ();
    for (int i = 0; i < 4; ++i) {
        m_quad[i].z = nearZ;
        m_quad[i].emissiveColor.red = 255;
        m_quad[i].emissiveColor.green = 255;
        m_quad[i].emissiveColor.blue = 255;
        m_quad[i].emissiveColor.alpha = 255;
    }
    field_0xC4 = rect.w;
    field_0xC8 = rect.h;
    m_grid = 0;
    m_dynamicVertices = 0;
    m_rowOffsets = 0;
    m_columnOffsets = 0;
    if (parameters != 0) {
        fn_80436C48(parameters);
    } else {
        m_parameters.field_0x0 = 0;
    }
}

UnkEffectManagerRW3Data48::~UnkEffectManagerRW3Data48() {
    ReleaseGrid();
    if (m_ownedRaster != 0) {
        if (m_ownedRaster->parent != m_ownedRaster) {
            RwRasterDestroy(m_ownedRaster->parent);
        }
        RwRasterDestroy(m_ownedRaster);
        m_ownedRaster = 0;
    }
    m_raster = 0;
}

void UnkEffectManagerRW3Data48::fn_80436C48(const UnkEffectRW3Param3 *parameters) {
    if (parameters != 0) {
        fn_80436AFC(*parameters);
    }
}

void UnkEffectManagerRW3Data48::fn_80436AFC(const UnkEffectRW3Param3 &parameters) {
    UnkEffectRW3Param3 previous(m_parameters);
    m_parameters = parameters;
    if (m_parameters.field_0x20.field_0x0 < 1) {
        m_parameters.field_0x20.field_0x0 = 1;
    }
    if (m_parameters.field_0x8.field_0x0 < 1) {
        m_parameters.field_0x8.field_0x0 = 1;
    }
    if (m_parameters.field_0x0 != 0) {
        if (previous.field_0x8.field_0x0 != m_parameters.field_0x8.field_0x0 ||
            previous.field_0x20.field_0x0 != m_parameters.field_0x20.field_0x0) {
            fn_804367E0();
        } else if (previous.field_0x8.field_0x14 != m_parameters.field_0x8.field_0x14 ||
                   previous.field_0x8.field_0x10 != m_parameters.field_0x8.field_0x10 ||
                   previous.field_0x20.field_0x14 != m_parameters.field_0x20.field_0x14 ||
                   previous.field_0x20.field_0x10 != m_parameters.field_0x20.field_0x10) {
            field_0xD0 = 0;
            field_0xCC = 0;
        }
    }
}

UnkEffectRW3Param3 UnkEffectManagerRW3Data48::fn_80436A28() {
    return m_parameters;
}

void UnkEffectManagerRW3Data48::ReleaseGrid() {
    if (m_grid != NULL) {
        delete[] m_grid;
        m_grid = NULL;
    }
    if (m_dynamicVertices != NULL) {
        delete[] m_dynamicVertices;
        m_dynamicVertices = NULL;
    }
    if (m_columnOffsets != NULL) {
        delete[] m_columnOffsets;
        m_columnOffsets = NULL;
    }
    if (m_rowOffsets != NULL) {
        delete[] m_rowOffsets;
        m_rowOffsets = NULL;
    }
}

void UnkEffectManagerRW3Data48::fn_804367E0() {
    ReleaseGrid();
    m_gridCount = (m_parameters.field_0x8.field_0x0 + 1) * (m_parameters.field_0x20.field_0x0 + 1);
    m_grid = new UnkEffectManagerRW3GridPoint[m_gridCount];
    m_vertexCount =
        m_parameters.field_0x20.field_0x0 * ((m_parameters.field_0x8.field_0x0 + 1) * 2);
    m_dynamicVertices = new RwIm2DVertex[m_vertexCount];
    m_columnOffsets = new float[m_parameters.field_0x8.field_0x0 + 1];
    m_rowOffsets = new float[m_parameters.field_0x20.field_0x0 + 1];
    if (m_grid == NULL || m_dynamicVertices == NULL || m_columnOffsets == NULL ||
        m_rowOffsets == NULL) {
        ReleaseGrid();
    }
    // The original continues after allocation failure and does not check the cast.
    RwIm2DVertex *vertex = m_dynamicVertices;
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(fn_8042A5D0());
    system->GetCamera();
    float nearZ = RwIm2DGetNearScreenZ();
    for (int y = 0; y < m_parameters.field_0x20.field_0x0; ++y) {
        for (int x = 0; x < m_parameters.field_0x8.field_0x0 + 1; ++x) {
            for (int i = 0; i < 2; ++i) {
                vertex->z = nearZ;
                vertex->emissiveColor.red = 0xFF;
                vertex->emissiveColor.green = 0xFF;
                vertex->emissiveColor.blue = 0xFF;
                vertex->emissiveColor.alpha = 0xFF;
                ++vertex;
            }
        }
    }
    field_0xD0 = 0;
    field_0xCC = 0;
    field_0xBC = 0.0f;
    field_0xC0 = 0.0f;
}

void UnkEffectManagerRW3Data48::fn_804364A0() {
    float xScale = static_cast<float>(field_0xC4) / field_0xCC;
    float xRange[2] = {};
    xRange[0] = (m_parameters.field_0x8.field_0x10 - 0.5f) * xScale + 0.5f;
    xRange[1] = (m_parameters.field_0x8.field_0x14 - 0.5f) * xScale + 0.5f;
    for (int i = 0; i < 2; ++i) {
        if (xRange[i] > 1.0f)
            xRange[i] = 1.0f;
        if (xRange[i] < 0.0f)
            xRange[i] = 0.0f;
    }
    float xStep = field_0xCC * (xRange[1] - xRange[0]) / m_parameters.field_0x8.field_0x0;
    float xOrigin = xRange[0] * field_0xCC;
    float yScale = static_cast<float>(field_0xC8) / field_0xD0;
    float yRange[2] = {};
    yRange[0] = (m_parameters.field_0x20.field_0x10 - 0.5f) * yScale + 0.5f;
    yRange[1] = (m_parameters.field_0x20.field_0x14 - 0.5f) * yScale + 0.5f;
    for (int i = 0; i < 2; ++i) {
        if (yRange[i] > 1.0f)
            yRange[i] = 1.0f;
        if (yRange[i] < 0.0f)
            yRange[i] = 0.0f;
    }
    float yStep = field_0xD0 * (yRange[1] - yRange[0]) / m_parameters.field_0x20.field_0x0;
    float yOrigin = yRange[0] * field_0xD0;
    for (int y = 0; y < m_parameters.field_0x20.field_0x0 + 1; ++y) {
        for (int x = 0; x < m_parameters.field_0x8.field_0x0 + 1; ++x) {
            UnkEffectManagerRW3GridPoint *point =
                &m_grid[x + y * (m_parameters.field_0x8.field_0x0 + 1)];
            point->x = xStep * x + xOrigin;
            point->y = yStep * y + yOrigin;
            if (y == 0 || x == 0 || y == m_parameters.field_0x20.field_0x0 ||
                x == m_parameters.field_0x8.field_0x0) {
                point->weight = 0.0f;
            } else {
                point->weight = 1.0f;
            }
        }
    }
}

void UnkEffectManagerRW3Data48::fn_80436128(float deltaTime) {
    if (m_parameters.field_0x0 == 0) {
        return;
    }
    if (m_grid == 0 || m_dynamicVertices == 0 || m_columnOffsets == 0 || m_rowOffsets == 0) {
        fn_804367E0();
        if (m_grid == 0 || m_dynamicVertices == 0 || m_columnOffsets == 0 || m_rowOffsets == 0) {
            return;
        }
    }
    if (field_0xCC == 0 || field_0xD0 == 0) {
        return;
    }
    field_0xC0 += deltaTime;
    field_0xBC += deltaTime;
    // The original does not reject zero or negative periods.
    while (field_0xC0 > m_parameters.field_0x20.field_0x8) {
        field_0xC0 -= m_parameters.field_0x20.field_0x8;
    }
    while (field_0xBC > m_parameters.field_0x8.field_0x8) {
        field_0xBC -= m_parameters.field_0x8.field_0x8;
    }
    float angleScale = 2.0f * lbl_805FAD38;
    float phase = (angleScale * field_0xBC) / m_parameters.field_0x8.field_0x8;
    float step = (angleScale * field_0xD0) /
                 (m_parameters.field_0x20.field_0x0 * m_parameters.field_0x20.field_0xC);
    for (int row = 0; row < m_parameters.field_0x20.field_0x0 + 1; ++row) {
        m_rowOffsets[row] = m_parameters.field_0x20.field_0x4 * std::sin(row * step + phase);
    }
    float phaseX = (angleScale * field_0xC0) / m_parameters.field_0x20.field_0x8;
    float stepX = (angleScale * field_0xCC) /
                  (m_parameters.field_0x8.field_0x0 * m_parameters.field_0x8.field_0xC);
    for (int column = 0; column < m_parameters.field_0x8.field_0x0 + 1; ++column) {
        m_columnOffsets[column] =
            m_parameters.field_0x8.field_0x4 * std::sin(column * stepX + phaseX);
    }
    int columns = m_parameters.field_0x8.field_0x0 + 1;
    int row;
    RwIm2DVertex *vertex = m_dynamicVertices;
    for (row = 0; row < m_parameters.field_0x20.field_0x0; ++row) {
        for (int column = 0; column < columns; ++column) {
            int x;
            if (row % 2 != 0) {
                x = m_parameters.field_0x8.field_0x0 - column;
            } else {
                x = column;
            }
            float weight;
            float offsetY = m_columnOffsets[x];
            for (int i = 0; i < 2; ++i) {
                int y = row + i;
                UnkEffectManagerRW3GridPoint *point = &m_grid[x + columns * y];
                weight = point->weight;
                vertex->x = weight * m_rowOffsets[y] + point->x;
                vertex->y = offsetY * weight + point->y;
                ++vertex;
            }
        }
    }
}

void UnkEffectManagerRW3Data48::fn_8043597C() {
    if (m_parameters.field_0x0 == 0) {
        return;
    }
    if (m_grid == 0 || m_dynamicVertices == 0 || m_columnOffsets == 0 || m_rowOffsets == 0) {
        return;
    }
    if (m_raster == 0) {
        return;
    }
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(fn_8042A5D0());
    if (system == 0) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (camera == 0) {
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
    RwRaster *parent = cameraRaster->parent;
    RwUInt32 parentWidth = parent->width;
    RwUInt32 parentHeight = parent->height;
    float u[2] = {0.0f, 0.0f};
    u[0] = (xOffset + 0.5f) / parentWidth;
    u[1] = (xOffset + rect.w + 0.5f) / parentWidth;
    float v[2] = {0.0f, 0.0f};
    v[0] = (yOffset + 0.5f) / parentHeight;
    v[1] = (yOffset + rect.h + 0.5f) / parentHeight;
    int i;
    for (i = 0; i < 4; ++i) {
        m_quad[i].x = (i / 2) * rect.w;
        m_quad[i].y = (i % 2) * rect.h;
        m_quad[i].u = u[i / 2];
        m_quad[i].v = v[i % 2];
    }
    if (rect.w != field_0xCC || rect.h != field_0xD0) {
        field_0xCC = rect.w;
        field_0xD0 = rect.h;
        fn_804364A0();
        fn_80436128(0.0f);
    }
    RwIm2DVertex *vertex = m_dynamicVertices;
    unsigned char alpha = m_parameters.field_0x1;
    int j;
    int x;
    int k;
    UnkEffectManagerRW3GridPoint *point;
    int columns = m_parameters.field_0x8.field_0x0 + 1;
    for (i = 0; i < m_parameters.field_0x20.field_0x0; ++i) {
        for (j = 0; j < columns; ++j) {
            if (i % 2 != 0) {
                x = m_parameters.field_0x8.field_0x0 - j;
            } else {
                x = j;
            }
            for (k = 0; k < 2; ++k) {
                point = &m_grid[(i + k) * columns + x];
                vertex->u = (u[1] - u[0]) * (point->x / field_0xCC) + u[0];
                vertex->v = (v[1] - v[0]) * (point->y / field_0xD0) + v[0];
                vertex->emissiveColor.red = 0xFF;
                vertex->emissiveColor.green = 0xFF;
                vertex->emissiveColor.blue = 0xFF;
                vertex->emissiveColor.alpha = alpha;
                ++vertex;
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
    RwGameCubeCameraTextureFlush(m_raster->parent, FALSE);
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_raster->parent);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERNEAREST);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)rwCULLMODECULLNONE);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_dynamicVertices, m_vertexCount);
        RwCameraEndUpdate(camera);
    }
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)srcBlend);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)dstBlend);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)vertexAlpha);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)zTest);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)zWrite);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)fog);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)filter);
        RwRenderStateSet(rwRENDERSTATECULLMODE, (void *)cullMode);
        RwCameraEndUpdate(camera);
    }
}

EffectShimmerRW3::EffectShimmerRW3(System::UnkEffectElementData10 *definition,
                                   System::EffectLaunchInfo *info, System::EffectManager *manager)
    : System::EffectShimmer(definition, info, manager), m_vertices(0), m_grid(0), m_offsetsX(0),
      m_offsetsY(0) {
    m_size -= sizeof(System::EffectShimmer);
    m_size += sizeof(EffectShimmerRW3);
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(fn_8042A5D0());
    if (system == 0) {
        return;
    }
    if (system->GetCamera() == 0) {
        return;
    }
    float nearZ = RwIm2DGetNearScreenZ();
    m_quad[0].z = nearZ;
    m_quad[1].z = nearZ;
    m_quad[2].z = nearZ;
    m_quad[3].z = nearZ;
    m_quad[0].emissiveColor.red = 0xFF;
    m_quad[0].emissiveColor.green = 0xFF;
    m_quad[0].emissiveColor.blue = 0xFF;
    m_quad[0].emissiveColor.alpha = 0xFF;
    m_quad[1].emissiveColor.red = 0xFF;
    m_quad[1].emissiveColor.green = 0xFF;
    m_quad[1].emissiveColor.blue = 0xFF;
    m_quad[1].emissiveColor.alpha = 0xFF;
    m_quad[2].emissiveColor.red = 0xFF;
    m_quad[2].emissiveColor.green = 0xFF;
    m_quad[2].emissiveColor.blue = 0xFF;
    m_quad[2].emissiveColor.alpha = 0xFF;
    m_quad[3].emissiveColor.red = 0xFF;
    m_quad[3].emissiveColor.green = 0xFF;
    m_quad[3].emissiveColor.blue = 0xFF;
    m_quad[3].emissiveColor.alpha = 0xFF;
    m_phaseX = m_phaseY = 0.0f;
    m_gridCount = (field_0x108[0] + 1) * (field_0x108[1] + 1);
    m_grid = static_cast<RwV3d *>(system->Allocate(sizeof(RwV3d) * m_gridCount));
    if (m_grid == 0) {
        m_flags &= ~System::ELEMENT_ACTIVE;
        return;
    }
    m_size += sizeof(RwV3d) * m_gridCount;
    float y;
    float stepX = field_0x110[0] / field_0x108[0];
    float stepY = field_0x110[1] / field_0x108[1];
    int i;
    for (i = 0; i < field_0x108[1] + 1; ++i) {
        y = stepY * i;
        for (int column = 0; column < field_0x108[0] + 1; ++column) {
            RwV3d *point = &m_grid[column + i * (field_0x108[0] + 1)];
            point->x = stepX * column - 0.5f * field_0x110[0];
            point->y = y - 0.5f * field_0x110[1];
            point->z = 0.0f;
        }
    }
    m_vertexCount = field_0x108[1] * ((field_0x108[0] + 1) * 2);
    if (field_0x108[1] > 1) {
        m_vertexCount -= field_0x108[1] - 1;
    }
    m_vertices =
        static_cast<RwIm2DVertex *>(system->Allocate(sizeof(RwIm2DVertex) * m_vertexCount));
    if (m_vertices == 0) {
        m_flags &= ~System::ELEMENT_ACTIVE;
        return;
    }
    m_size += sizeof(RwIm2DVertex) * m_vertexCount;
    for (i = 0; i < m_vertexCount; ++i) {
        m_vertices[i].z = nearZ;
        m_vertices[i].emissiveColor.red = 0xFF;
        m_vertices[i].emissiveColor.green = 0xFF;
        m_vertices[i].emissiveColor.blue = 0xFF;
        m_vertices[i].emissiveColor.alpha = 0xFF;
    }
    switch (m_parameters->type) {
    case 0:
        // The original adds one byte, although Update writes one additional float.
        m_offsetsX = static_cast<float *>(system->Allocate(sizeof(float) * field_0x108[0] + 1));
        if (m_offsetsX == 0) {
            m_flags &= ~System::ELEMENT_ACTIVE;
            return;
        }
        m_size += sizeof(float) * field_0x108[0] + 1;
        m_offsetsY = static_cast<float *>(system->Allocate(sizeof(float) * field_0x108[1] + 1));
        if (m_offsetsY == 0) {
            m_flags &= ~System::ELEMENT_ACTIVE;
            return;
        }
        m_size += sizeof(float) * field_0x108[1] + 1;
        break;
    }
}

EffectShimmerRW3::~EffectShimmerRW3() {
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(fn_8042A5D0());
    if (system != 0) {
        if (m_grid != 0) {
            system->Free(m_grid);
        }
        if (m_vertices != 0) {
            system->Free(m_vertices);
        }
        if (m_offsetsX != 0) {
            system->Free(m_offsetsX);
        }
        if (m_offsetsY != 0) {
            system->Free(m_offsetsY);
        }
    }
}

void EffectShimmerRW3::Update(float deltaTime) {
    System::EffectShimmer::Update(deltaTime);
    if ((m_flags & System::ELEMENT_ACTIVE) == 0 || (m_flags & System::ELEMENT_FLAG_4) != 0 ||
        m_grid == 0 || m_vertices == 0) {
        return;
    }
    float twoPi = 2.0f * lbl_805FAD38;
    switch (m_parameters->type) {
    case 0: {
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
        float stepX = twoPi * field_0x110[0] / (field_0x108[0] * m_waveLength.x);
        float phaseX = twoPi * m_phaseX / m_cycle.x;
        float stepY = twoPi * field_0x110[1] / (field_0x108[1] * m_waveLength.y);
        float phaseY = twoPi * m_phaseY / m_cycle.y;
        for (int i = 0; i < field_0x108[0] + 1; ++i) {
            m_offsetsX[i] = m_amplitude.x * std::sin(i * stepX + phaseX);
        }
        for (int i = 0; i < field_0x108[1] + 1; ++i) {
            m_offsetsY[i] = m_amplitude.y * std::sin(i * stepY + phaseY);
        }
        break;
    }
    case 1:
        m_phaseX += deltaTime / 60.0f;
        if (field_0x13C == 0 && m_cycle.x > 0.0001f) {
            while (m_phaseX > m_cycle.x) {
                m_phaseX -= m_cycle.x;
            }
        }
        break;
    }
}

void EffectShimmerRW3::Render() {
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    if ((m_flags & System::ELEMENT_FLAG_8) != 0) {
        return;
    }
    if (m_grid == 0 || m_vertices == 0) {
        return;
    }
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(fn_8042A5D0());
    if (system == 0) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (camera == 0) {
        return;
    }
    RwRaster *cameraRaster = camera->frameBuffer;
    EffectManagerRW3 *manager = dynamic_cast<EffectManagerRW3 *>(m_manager);
    RwRaster *raster = manager->GetRaster();
    if (raster == 0) {
        return;
    }
    RwRaster *parent = cameraRaster->parent;
    if (parent == 0) {
        return;
    }
    RwV3d position = {0.0f, 0.0f, 0.0f};
    position.x = m_previousTranslation.x;
    position.y = m_previousTranslation.y;
    position.z = m_previousTranslation.z;
    RwV3dTransformPoint(&position, &position, &camera->viewMatrix);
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
    float u[2] = {0.0f, 0.0f};
    u[0] = (xOffset + 0.5f) / parentWidth;
    u[1] = (xOffset + rect.w + 0.5f) / parentWidth;
    float v[2] = {0.0f, 0.0f};
    v[0] = (yOffset + 0.5f) / parentHeight;
    v[1] = (yOffset + rect.h + 0.5f) / parentHeight;
    float scale = 1.0f / position.z;
    float farZ = RwEngineInstance->dOpenDevice.zBufferFar;
    float nearZ = RwIm2DGetNearScreenZ();
    float depth = (farZ - nearZ) / (farPlane - nearPlane) * (position.z - nearPlane) *
                      (farPlane / position.z) +
                  nearZ;
    RwV2d center = {0.0f, 0.0f};
    center.x = position.x * rect.w * scale;
    center.y = position.y * rect.h * scale;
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
    for (i = 0; i < 4; ++i) {
        switch (i) {
        case 0:
            index = 0;
            break;
        case 1:
            index = field_0x108[1] * (field_0x108[0] + 1);
            break;
        case 2:
            index = field_0x108[0];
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
    System::UnkEffectElementData10 *definition =
        static_cast<System::UnkEffectElementData10 *>(m_definition);
    unsigned char alpha = definition->field_0x30;
    float twoPi = 2.0f * lbl_805FAD38;
    switch (m_parameters->type) {
    case 0:
        for (i = 0; i < field_0x108[1]; ++i) {
            for (j = 0; j < field_0x108[0] + 1; ++j) {
                column = i % 2 != 0 ? field_0x108[0] - j : j;
                wave.y = m_offsetsX[column];
                for (k = 0; k < 2; ++k) {
                    if (i != 0 && j == 0 && k == 0) {
                        continue;
                    }
                    index = (i + k) * (field_0x108[0] + 1) + column;
                    vertexIndex = (field_0x108[0] + 1) * 2 * i + j * 2 + k - i;
                    falloff.x = m_grid[index].x / (field_0x110[0] * 0.5f);
                    falloff.x = 1.0f - falloff.x * falloff.x;
                    falloff.y = m_grid[index].y / (field_0x110[1] * 0.5f);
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
                    m_vertices[vertexIndex].emissiveColor.red = 0xFF;
                    m_vertices[vertexIndex].emissiveColor.green = 0xFF;
                    m_vertices[vertexIndex].emissiveColor.blue = 0xFF;
                    m_vertices[vertexIndex].emissiveColor.alpha = alpha;
                }
            }
        }
        break;
    case 1: {
        bool finished = true;
        float repetitions = static_cast<float>(field_0x13C);
        frequency.x = twoPi / m_waveLength.x;
        phase.x = twoPi * m_phaseX / m_cycle.x;
        for (i = 0; i < field_0x108[1]; ++i) {
            for (j = 0; j < field_0x108[0] + 1; ++j) {
                column = i % 2 != 0 ? field_0x108[0] - j : j;
                for (k = 0; k < 2; ++k) {
                    if (i != 0 && j == 0 && k == 0) {
                        continue;
                    }
                    index = (i + k) * (field_0x108[0] + 1) + column;
                    vertexIndex = (field_0x108[0] + 1) * 2 * i + j * 2 + k - i;
                    float radius = std::sqrt(m_grid[index].x * m_grid[index].x +
                                             m_grid[index].y * m_grid[index].y);
                    if (field_0x13C == 0) {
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
                    falloff.x = m_grid[index].x / (field_0x110[0] * 0.5f);
                    falloff.x = 1.0f - falloff.x * falloff.x;
                    falloff.y = m_grid[index].y / (field_0x110[1] * 0.5f);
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
                    m_vertices[vertexIndex].emissiveColor.red = 0xFF;
                    m_vertices[vertexIndex].emissiveColor.green = 0xFF;
                    m_vertices[vertexIndex].emissiveColor.blue = 0xFF;
                    m_vertices[vertexIndex].emissiveColor.alpha = alpha;
                }
            }
        }
        if (finished) {
            m_flags &= ~System::ELEMENT_ACTIVE;
            return;
        }
        break;
    }
    }
    RwGameCubeCameraTextureFlush(raster->parent, FALSE);
    if (RwCameraBeginUpdate(camera) != 0) {
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster->parent);
        RwRenderStateSet(rwRENDERSTATESRCBLEND, (void *)rwBLENDSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEDESTBLEND, (void *)rwBLENDINVSRCALPHA);
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEZTESTENABLE, (void *)TRUE);
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, (void *)FALSE);
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER, (void *)rwFILTERNEAREST);
        RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, m_vertexCount);
        RwCameraEndUpdate(camera);
    }
}

} // namespace RW3
} // namespace Effect
