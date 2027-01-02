/* RW3 GlobalLensFlare and EffectLensFlareRW3 methods (file name inferred from GlobalLensFlare). */
/* Matching workaround: <cmath> is included as in EffectBlurRW3.cpp. */
#include <cmath>
#include "Game/Effect/EffectGlobalLensFlareRW3.h"
#include "Game/Effect/EffectLensFlareRW3.h"
#include "Game/Effect/EffectSystemRW3.h"
#include "Game/Effect/EffectFileData.h"
#include <cstdint>

namespace Effect {
namespace RW3 {

void EffectManagerRW3::CreateGlobalLensFlare(const GlobalLensFlareParam *parameters) {
    m_globalLensFlare = new GlobalLensFlare(this, parameters);
}

void EffectManagerRW3::DestroyGlobalLensFlare() {
    if (m_globalLensFlare) {
        delete m_globalLensFlare;
        m_globalLensFlare = 0;
    }
}

void EffectManagerRW3::UpdateGlobalLensFlare() {
    if (m_globalLensFlare) {
        m_globalLensFlare->Update();
    }
}

void EffectManagerRW3::DrawGlobalLensFlare(bool glare) {
    if (m_globalLensFlare) {
        m_globalLensFlare->Draw(glare);
    }
}

void EffectManagerRW3::SetGlobalLensFlareParam(const GlobalLensFlareParam &parameters) {
    if (m_globalLensFlare) {
        m_globalLensFlare->SetParam(parameters);
    }
}

GlobalLensFlareParam EffectManagerRW3::GetGlobalLensFlareParam() {
    if (m_globalLensFlare) {
        return m_globalLensFlare->GetParam();
    }
    GlobalLensFlareParam result;
    return result;
}

void EffectManagerRW3::SetGlobalLensFlareItems(RwTexDictionary *dictionary,
                                               GlobalLensFlareItem *items, int count) {
    if (m_globalLensFlare) {
        m_globalLensFlare->SetItems(dictionary, items, count);
    }
}

GlobalLensFlare::GlobalLensFlare(EffectManagerRW3 *manager, const GlobalLensFlareParam *parameters)
    : m_manager(manager), m_textures(0), m_vertices(0) {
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
    if (parameters) {
        SetParam(parameters);
    } else {
        m_parameters.m_enable = false;
        m_parameters.m_position.x = 0.0f;
        m_parameters.m_position.y = 1000.0f;
        m_parameters.m_position.z = 0.0f;
        m_parameters.m_alpha = 0xFF;
        m_parameters.m_halation = 0x20;
    }
}

void GlobalLensFlare::SetParam(const GlobalLensFlareParam *parameters) {
    if (parameters) {
        m_parameters = *parameters;
    }
}

void GlobalLensFlare::SetParam(const GlobalLensFlareParam &parameters) {
    m_parameters = parameters;
}

GlobalLensFlareParam GlobalLensFlare::GetParam() {
    return m_parameters;
}

void GlobalLensFlare::SetItems(RwTexDictionary *dictionary, GlobalLensFlareItem *items, int count) {
    m_items = items;
    m_dictionary = dictionary;
    if (!m_dictionary || !m_items) {
        //! @bug When resetting an instance that already allocated its arrays, the original clears
        //! m_count without zeroing m_vertices or m_textures, so ~GlobalLensFlare() deletes both
        //! again and an enabled Update() passes the null check of m_vertices with m_count == 0.
        //! Normal loading (EffectDrawGlobalLensFlareTask::Update) starts with both pointers null
        //! and stops calling SetGlobalLensFlareItems once m_txd is non-null. Builds without
        //! SHADOW_MATCHING clear both pointers.
        delete[] m_vertices;
        delete[] m_textures;
#ifndef SHADOW_MATCHING
        m_vertices = 0;
        m_textures = 0;
#endif
        m_count = 0;
        return;
    }
    m_count = count;
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (!camera) {
        return;
    }
    m_vertices = new RwIm2DVertex[count * 4];
    m_textures = new RwTexture *[count];
    float recipZ = 1.0f / camera->nearPlane;
    for (int i = 0; i < m_count; i++) {
        if (!m_items[i].m_name) {
            continue;
        }
        m_textures[i] = RwTexDictionaryFindNamedTexture(m_dictionary, m_items[i].m_name);
        m_vertices[i * 4 + 0].u = m_items[i].m_u[0];
        m_vertices[i * 4 + 0].v = m_items[i].m_v[0];
        m_vertices[i * 4 + 0].z = RwIm2DGetNearScreenZ();
        RwIm2DVertexSetCameraZ(&m_vertices[i * 4 + 0], camera->nearPlane);
        RwIm2DVertexSetRecipCameraZ(&m_vertices[i * 4 + 0], recipZ);
        m_vertices[i * 4 + 1].u = m_items[i].m_u[0];
        m_vertices[i * 4 + 1].v = m_items[i].m_v[1];
        m_vertices[i * 4 + 1].z = RwIm2DGetNearScreenZ();
        RwIm2DVertexSetCameraZ(&m_vertices[i * 4 + 1], camera->nearPlane);
        RwIm2DVertexSetRecipCameraZ(&m_vertices[i * 4 + 1], recipZ);
        m_vertices[i * 4 + 2].u = m_items[i].m_u[1];
        m_vertices[i * 4 + 2].v = m_items[i].m_v[0];
        m_vertices[i * 4 + 2].z = RwIm2DGetNearScreenZ();
        RwIm2DVertexSetCameraZ(&m_vertices[i * 4 + 2], camera->nearPlane);
        RwIm2DVertexSetRecipCameraZ(&m_vertices[i * 4 + 2], recipZ);
        m_vertices[i * 4 + 3].u = m_items[i].m_u[1];
        m_vertices[i * 4 + 3].v = m_items[i].m_v[1];
        m_vertices[i * 4 + 3].z = RwIm2DGetNearScreenZ();
        RwIm2DVertexSetCameraZ(&m_vertices[i * 4 + 3], camera->nearPlane);
        RwIm2DVertexSetRecipCameraZ(&m_vertices[i * 4 + 3], recipZ);
    }
}

void GlobalLensFlare::Update() {
    m_sunCulled = true;
    m_flareCulled = true;
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    if (!m_parameters.m_enable) {
        return;
    }
    if (!m_vertices) {
        return;
    }
    // Zero count passes this guard; the first-item path below can still run.
    if (m_count < 0) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (!camera) {
        return;
    }
    RwV3d position;
    RwMatrix *viewMatrix = &camera->viewMatrix;
    RwV3dTransformPoint(&position, &m_parameters.m_position, viewMatrix);
    float farPlane = camera->farPlane;
    float nearPlane = camera->nearPlane;
    if (position.z < nearPlane) {
        return;
    }
    float width = camera->frameBuffer->width;
    float height = camera->frameBuffer->height;
    RwV2d center = {width * 0.5f, height * 0.5f};
    RwV2d offset = {position.x / position.z * width - center.x,
                    position.y / position.z * height - center.y};
    RwV2d point;
    float extent = (width > height ? width : height) * 0.5f;
    if (!(offset.x > extent || offset.x < -extent || offset.y > extent || offset.y < -extent)) {
        m_flareCulled = false;
        float brightness = (extent - RwV2dLength(&offset)) / extent;
        if (brightness < 0.0f) {
            brightness = 0.0f;
        }
        brightness *= m_parameters.m_alpha / 255.0f;
        for (int i = 1; i < m_count; i++) {
            point.x = m_items[i].m_ratio * offset.x + center.x;
            point.y = m_items[i].m_ratio * offset.y + center.y;
            /* Original swaps the green and blue channels here and for item 0 below (matching the
             * E3 2005 prototype at 0x80372BD4-0x80372C68); all seven items are grey, so it has no
             * visible effect. */
            m_vertices[i * 4 + 0].x = point.x - m_items[i].m_width * 0.5f;
            m_vertices[i * 4 + 0].y = point.y - m_items[i].m_height * 0.5f;
            RwIm2DVertexSetIntRGBA(&m_vertices[i * 4 + 0], m_items[i].m_color.red,
                                   m_items[i].m_color.blue, m_items[i].m_color.green,
                                   m_items[i].m_color.alpha * brightness);
            m_vertices[i * 4 + 1].x = point.x - m_items[i].m_width * 0.5f;
            m_vertices[i * 4 + 1].y = point.y + m_items[i].m_height * 0.5f;
            RwIm2DVertexSetIntRGBA(&m_vertices[i * 4 + 1], m_items[i].m_color.red,
                                   m_items[i].m_color.blue, m_items[i].m_color.green,
                                   m_items[i].m_color.alpha * brightness);
            m_vertices[i * 4 + 2].x = point.x + m_items[i].m_width * 0.5f;
            m_vertices[i * 4 + 2].y = point.y - m_items[i].m_height * 0.5f;
            RwIm2DVertexSetIntRGBA(&m_vertices[i * 4 + 2], m_items[i].m_color.red,
                                   m_items[i].m_color.blue, m_items[i].m_color.green,
                                   m_items[i].m_color.alpha * brightness);
            m_vertices[i * 4 + 3].x = point.x + m_items[i].m_width * 0.5f;
            m_vertices[i * 4 + 3].y = point.y + m_items[i].m_height * 0.5f;
            RwIm2DVertexSetIntRGBA(&m_vertices[i * 4 + 3], m_items[i].m_color.red,
                                   m_items[i].m_color.blue, m_items[i].m_color.green,
                                   m_items[i].m_color.alpha * brightness);
        }
        float color = m_parameters.m_halation * brightness;
        RwIm2DVertexSetIntRGBA(&m_quad[0], color, color, color, 0xFF);
        RwIm2DVertexSetIntRGBA(&m_quad[1], color, color, color, 0xFF);
        RwIm2DVertexSetIntRGBA(&m_quad[2], color, color, color, 0xFF);
        RwIm2DVertexSetIntRGBA(&m_quad[3], color, color, color, 0xFF);
    }
    if (!(offset.x > width * 1.5f || offset.x < -width * 0.5f || offset.y > height * 1.5f ||
          offset.y < -height * 0.5f)) {
        m_sunCulled = false;
        float farZ = RwIm2DGetFarScreenZ();
        float nearZ = RwIm2DGetNearScreenZ();
        float screenRange = farZ - nearZ;
        float viewRange = farPlane - nearPlane;
        float depth =
            screenRange / viewRange * (position.z - nearPlane) * (farPlane / position.z) + nearZ;
        point.x = m_items[0].m_ratio * offset.x + center.x;
        point.y = m_items[0].m_ratio * offset.y + center.y;
        m_vertices[0].x = point.x - m_items[0].m_width * 0.5f;
        m_vertices[0].y = point.y - m_items[0].m_height * 0.5f;
        m_vertices[0].z = depth;
        RwIm2DVertexSetIntRGBA(&m_vertices[0], m_items[0].m_color.red, m_items[0].m_color.blue,
                               m_items[0].m_color.green, m_items[0].m_color.alpha);
        m_vertices[1].x = point.x - m_items[0].m_width * 0.5f;
        m_vertices[1].y = point.y + m_items[0].m_height * 0.5f;
        m_vertices[1].z = depth;
        RwIm2DVertexSetIntRGBA(&m_vertices[1], m_items[0].m_color.red, m_items[0].m_color.blue,
                               m_items[0].m_color.green, m_items[0].m_color.alpha);
        m_vertices[2].x = point.x + m_items[0].m_width * 0.5f;
        m_vertices[2].y = point.y - m_items[0].m_height * 0.5f;
        m_vertices[2].z = depth;
        RwIm2DVertexSetIntRGBA(&m_vertices[2], m_items[0].m_color.red, m_items[0].m_color.blue,
                               m_items[0].m_color.green, m_items[0].m_color.alpha);
        m_vertices[3].x = point.x + m_items[0].m_width * 0.5f;
        m_vertices[3].y = point.y + m_items[0].m_height * 0.5f;
        m_vertices[3].z = depth;
        RwIm2DVertexSetIntRGBA(&m_vertices[3], m_items[0].m_color.red, m_items[0].m_color.blue,
                               m_items[0].m_color.green, m_items[0].m_color.alpha);
    }
    m_quad[0].x = 0.0f;
    m_quad[0].y = 0.0f;
    m_quad[1].x = 0.0f;
    m_quad[1].y = height;
    m_quad[2].x = width;
    m_quad[2].y = 0.0f;
    m_quad[3].x = width;
    m_quad[3].y = height;
}

void GlobalLensFlare::Draw(bool glare) {
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    if (!system) {
        return;
    }
    if (!m_parameters.m_enable) {
        return;
    }
    RwCamera *camera = system->GetCamera();
    if (!camera) {
        return;
    }
    if (m_sunCulled && m_flareCulled) {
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
    if (RwCameraBeginUpdate(camera)) {
        RwRenderStateSet(rwRENDERSTATESRCBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDSRCALPHA)));
        RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                         reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        RwRenderStateSet(rwRENDERSTATEZWRITEENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        RwRenderStateSet(rwRENDERSTATETEXTUREFILTER,
                         reinterpret_cast<void *>(std::uintptr_t(rwFILTERNEAREST)));
        if (!m_sunCulled && glare != m_items[0].m_glare) {
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(TRUE)));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_textures[0]->raster);
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_vertices, 4);
        }
        if (!m_flareCulled) {
            RwRenderStateSet(rwRENDERSTATEZTESTENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
            for (int i = 1; i < m_count; i++) {
                if (glare != m_items[i].m_glare) {
                    continue;
                }
                RwRenderStateSet(rwRENDERSTATETEXTURERASTER, m_textures[i]->raster);
                RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, &m_vertices[i * 4], 4);
            }
        }
        RwCameraEndUpdate(camera);
    }
    if (RwCameraBeginUpdate(camera)) {
        if (!m_flareCulled && !glare) {
            RwRenderStateSet(rwRENDERSTATESRCBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
            RwRenderStateSet(rwRENDERSTATEDESTBLEND,
                             reinterpret_cast<void *>(std::uintptr_t(rwBLENDONE)));
            RwRenderStateSet(rwRENDERSTATETEXTURERASTER, 0);
            RwIm2DRenderPrimitive(rwPRIMTYPETRISTRIP, m_quad, 4);
        }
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

EffectLensFlareRW3::EffectLensFlareRW3(System::EffectElementDefinition *definition,
                                       System::EffectLaunchInfo *info,
                                       System::EffectManager *manager)
    : System::EffectLensFlare(definition, info, manager) {
    m_size -= sizeof(System::EffectLensFlare);
    m_size += sizeof(EffectLensFlareRW3);
    if (!IsActive()) {
        return;
    }
    EffectManagerRW3 *rwManager = dynamic_cast<EffectManagerRW3 *>(m_manager);
    if (rwManager) {
        m_initial = rwManager->GetGlobalLensFlareParam();
        const System::EffectLensFlareDefinition *data =
            static_cast<const System::EffectLensFlareDefinition *>(definition);
        if ((m_definitionFlags & System::EFFECT_DEF_ENABLE_PARAM) != 0) {
            m_target.m_enable = true;
        } else {
            m_target.m_enable = false;
        }
        m_target.m_alpha = data->alpha;
        m_target.m_halation = data->halation;
        m_target.m_position.x = data->positionX;
        m_target.m_position.y = data->positionY;
        m_target.m_position.z = data->positionZ;
    }
}

EffectLensFlareRW3::~EffectLensFlareRW3() {}

void EffectLensFlareRW3::Update(float deltaTime) {
    System::EffectLensFlare::Update(deltaTime);
    if (!IsActive()) {
        return;
    }
    if (IsPaused()) {
        return;
    }
    EffectManagerRW3 *manager = dynamic_cast<EffectManagerRW3 *>(m_manager);
    if (!manager) {
        return;
    }
    GlobalLensFlareParam result = m_target;
    const GlobalLensFlareParam &initial = m_initial;
    if (m_progress < 0.9999f) {
        if (result.m_enable || initial.m_enable) {
            result.m_enable = true;
        } else {
            result.m_enable = false;
        }
        if (result.m_alpha != initial.m_alpha) {
            result.m_alpha = result.m_alpha * m_progress + initial.m_alpha * (1.0f - m_progress);
        }
        if (result.m_halation != initial.m_halation) {
            result.m_halation =
                result.m_halation * m_progress + initial.m_halation * (1.0f - m_progress);
        }
        result.m_position.x =
            result.m_position.x * m_progress + initial.m_position.x * (1.0f - m_progress);
        result.m_position.y =
            result.m_position.y * m_progress + initial.m_position.y * (1.0f - m_progress);
        result.m_position.z =
            result.m_position.z * m_progress + initial.m_position.z * (1.0f - m_progress);
    }
    manager->SetGlobalLensFlareParam(result);
}

} // namespace RW3
} // namespace Effect
