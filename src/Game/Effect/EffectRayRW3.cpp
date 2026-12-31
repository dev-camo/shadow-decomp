/* EffectRayRW3 methods; class identity comes from RTTI, original filename unknown. */
#include "Game/Effect/EffectRayRW3.h"
#include "Game/Effect/EffectRayExecUnit.h"
#include "Game/Effect/EffectCommandExec.h"
#include "Game/Effect/EffectSystemRW3.h"
#include "Game/Effect/EffectFileData.h"
#include "rw/rwcore.h"
/* Matching workaround: nothing here uses <cmath>, which the original probably included through one
 * of the library's headers. GC/2.7 shares one base address for a section's data only when the
 * section's first object is not weak. The header's inline sqrtf has two weak constants, which come
 * first in .rodata, so Render sets up an address for each of its six loads of a constant. Revisit
 * if the original header is known. */
#include <cmath>
#include <cstdint>

namespace Effect {
namespace RW3 {

EffectRayRW3::EffectRayRW3(System::EffectElementDefinition *definition,
                           System::EffectLaunchInfo *info, System::EffectManager *manager)
    : System::EffectRay(definition, info, manager), m_vertices(0) {
    m_size -= sizeof(System::EffectRay);
    m_size += sizeof(EffectRayRW3);
    if (!IsActive()) {
        return;
    }
    m_vertices = new RwIm3DVertex[m_capacity][4];
    if (!m_vertices) {
        Deactivate();
        return;
    }
    m_size += sizeof(*m_vertices) * m_capacity;
    //! @bug Render's degenerate continue paths (length < 0.0001f and view-aligned
    //! side.Length() < 0.0001f) leave m_vertices[i] unwritten, while its draw loop still
    //! submits m_vertices[i] to RwIm3DTransform and RwIm3DRenderPrimitive (USA (GUPE8P)
    //! 0x8042CFB8 and 0x8042CFC8). Until a slot has been filled once, that reads uninitialized
    //! heap bytes (position and color). Portable builds clear m_vertices on allocation; a slot
    //! filled on an earlier frame still keeps its previous vertices on later skips in both builds.
#ifndef SHADOW_MATCHING
    System::EffectSystem::GetInstance()->Fill(m_vertices, 0, sizeof(*m_vertices) * m_capacity);
#endif
}

EffectRayRW3::~EffectRayRW3() {
    if (m_vertices) {
        delete[] m_vertices;
        m_vertices = 0;
    }
}

void EffectRayRW3::Update(float deltaTime) {
    System::EffectRay::Update(deltaTime);
    /* The original retains these three early-return checks with no work after them. */
    if (!IsActive()) {
        return;
    }
    if (IsPaused()) {
        return;
    }
    if (m_count == 0) {
        return;
    }
}

void EffectRayRW3::Render() {
    if (!IsActive()) {
        return;
    }
    if (IsHidden()) {
        return;
    }
    if (m_count == 0) {
        return;
    }
    EffectSystemRW3 *system = dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
    RwCamera *camera = system->GetCamera();
    RwFrame *frame = RwCameraGetFrame(camera);
    const RwMatrix *cameraMatrix = &frame->modelling;
    const RwV3d *origin = &cameraMatrix->pos;
    Vector3 cameraPosition(origin->x, origin->y, origin->z);
    Vector3 position;
    Vector3 endpoint;
    Vector3 direction;
    Vector3 cameraDirection;
    System::EffectRayExecUnit *ray = m_head;
    /* Both degenerate paths leave the slice unwritten; the later draw loop still submits it
     * (zeroed on allocation in portable builds; earlier vertices stay on later skips in both). */
    for (int i = 0; i < m_capacity; i++, ray = ray->m_next) {
        if (!ray) {
            break;
        }
        position = ray->m_position;
        direction = position - ray->m_origin;
        float length = direction.Length();
        if (length < 0.0001f) {
            continue;
        }
        if (length < ray->m_length) {
            endpoint = ray->m_origin;
        } else {
            endpoint = position - direction * (ray->m_length / length);
        }
        if ((m_definitionFlags & System::EFFECT_DEF_LINK_TRANSFORM) != 0) {
            position = m_transform * position;
            endpoint = m_transform * endpoint;
        }
        direction = position - endpoint;
        cameraDirection = endpoint - cameraPosition;
        Vector3 side = Cross(direction, cameraDirection);
        if (side.Length() < 0.0001f) {
            cameraDirection = position - cameraPosition;
            side = Cross(direction, cameraDirection);
            if (side.Length() < 0.0001f) {
                continue;
            }
        }
        side.Normalize();
        side *= 0.5f * ray->m_width;

        RwRGBAReal scale;
        scale.red = ((ray->m_color[0] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
        scale.green = ((ray->m_color[1] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
        scale.blue = ((ray->m_color[2] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
        scale.alpha = ((ray->m_alpha >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
        RwRGBA color;
        color.red = static_cast<RwUInt8>(
            ((ray->m_topColor[0] >> System::MATERIAL_FRACTION_BITS) & 0xFF) * scale.red);
        color.green = static_cast<RwUInt8>(
            ((ray->m_topColor[1] >> System::MATERIAL_FRACTION_BITS) & 0xFF) * scale.green);
        color.blue = static_cast<RwUInt8>(
            ((ray->m_topColor[2] >> System::MATERIAL_FRACTION_BITS) & 0xFF) * scale.blue);
        color.alpha = static_cast<RwUInt8>(
            ((ray->m_topAlpha >> System::MATERIAL_FRACTION_BITS) & 0xFF) * scale.alpha);
        RwIm3DVertexSetPos(&m_vertices[i][0], position.x + side.x, position.y + side.y,
                           position.z + side.z);
        RwIm3DVertexSetPos(&m_vertices[i][1], position.x - side.x, position.y - side.y,
                           position.z - side.z);
        RwIm3DVertexSetRGBA(&m_vertices[i][0], color.red, color.green, color.blue, color.alpha);
        RwIm3DVertexSetRGBA(&m_vertices[i][1], color.red, color.green, color.blue, color.alpha);

        color.red = static_cast<RwUInt8>(
            ((ray->m_lastColor[0] >> System::MATERIAL_FRACTION_BITS) & 0xFF) * scale.red);
        color.green = static_cast<RwUInt8>(
            ((ray->m_lastColor[1] >> System::MATERIAL_FRACTION_BITS) & 0xFF) * scale.green);
        color.blue = static_cast<RwUInt8>(
            ((ray->m_lastColor[2] >> System::MATERIAL_FRACTION_BITS) & 0xFF) * scale.blue);
        color.alpha = static_cast<RwUInt8>(
            ((ray->m_lastAlpha >> System::MATERIAL_FRACTION_BITS) & 0xFF) * scale.alpha);
        RwIm3DVertexSetPos(&m_vertices[i][2], endpoint.x + side.x, endpoint.y + side.y,
                           endpoint.z + side.z);
        RwIm3DVertexSetPos(&m_vertices[i][3], endpoint.x - side.x, endpoint.y - side.y,
                           endpoint.z - side.z);
        RwIm3DVertexSetRGBA(&m_vertices[i][2], color.red, color.green, color.blue, color.alpha);
        RwIm3DVertexSetRGBA(&m_vertices[i][3], color.red, color.green, color.blue, color.alpha);
    }

    RwInt32 cullMode;
    RwBool vertexAlpha;
    RwBool fog;
    RwRaster *raster;
    RwRenderStateGet(rwRENDERSTATECULLMODE, &cullMode);
    RwRenderStateGet(rwRENDERSTATEVERTEXALPHAENABLE, &vertexAlpha);
    RwRenderStateGet(rwRENDERSTATEFOGENABLE, &fog);
    RwRenderStateGet(rwRENDERSTATETEXTURERASTER, &raster);
    RwRenderStateSet(rwRENDERSTATECULLMODE,
                     reinterpret_cast<void *>(std::uintptr_t(rwCULLMODECULLNONE)));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(TRUE)));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, 0);
    if ((m_definitionFlags & System::EFFECT_DEF_DISABLE_FOG) != 0) {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    } else {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(TRUE)));
    }
    ray = m_head;
    for (int i = 0; i < m_capacity; i++) {
        if (!ray) {
            break;
        }
        if (RwIm3DTransform(m_vertices[i], 4, 0, rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA) != 0) {
            RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
        }
        ray = ray->m_next;
    }
    RwIm3DEnd();
    RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(fog)));
    RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                     reinterpret_cast<void *>(std::uintptr_t(vertexAlpha)));
    RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(std::uintptr_t(cullMode)));
    RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
}

} // namespace RW3
} // namespace Effect
