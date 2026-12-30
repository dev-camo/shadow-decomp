/* EffectRayRW3 methods; class identity comes from RTTI, original filename unknown. */
#include "Game/EffectRayRW3.h"
#include "Game/EffectRayExecUnit.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectSystemRW3.h"
#include "Game/EffectFileData.h"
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

EffectRayRW3::EffectRayRW3(System::EffectRayDefinition *definition, System::EffectLaunchInfo *info,
                           System::EffectManager *manager)
    : System::EffectRay(definition, info, manager), m_vertices(0) {
    m_size -= sizeof(System::EffectRay);
    m_size += sizeof(EffectRayRW3);
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    m_vertices = new RwIm3DVertex[m_capacity][4];
    if (m_vertices == 0) {
        m_flags &= ~System::ELEMENT_ACTIVE;
        return;
    }
    m_size += sizeof(*m_vertices) * m_capacity;
}

EffectRayRW3::~EffectRayRW3() {
    if (m_vertices != 0) {
        delete[] m_vertices;
        m_vertices = 0;
    }
}

void EffectRayRW3::Update(float deltaTime) {
    System::EffectRay::Update(deltaTime);
    /* The original retains these three early-return checks with no work after them. */
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    if ((m_flags & System::ELEMENT_PAUSED) != 0) {
        return;
    }
    if (m_count == 0) {
        return;
    }
}

void EffectRayRW3::Render() {
    if ((m_flags & System::ELEMENT_ACTIVE) != 0 && (m_flags & System::ELEMENT_HIDDEN) == 0 &&
        m_count != 0) {
        EffectSystemRW3 *system =
            dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
        RwCamera *camera = system->GetCamera();
        RwFrame *frame = RwCameraGetFrame(camera);
        Vector3 cameraPosition(frame->modelling.pos.x, frame->modelling.pos.y,
                               frame->modelling.pos.z);
        System::EffectRayExecUnit *ray = m_head;
        /* Both degenerate paths leave the slice unwritten; the later draw loop still submits it. */
        for (int i = 0; i < m_capacity; ++i, ray = ray->m_next) {
            if (ray == 0) {
                break;
            }
            Vector3 position;
            Vector3 endpoint;
            Vector3 direction;
            Vector3 cameraDirection;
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

            float redScale = ((ray->m_color[0] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
            float greenScale =
                ((ray->m_color[1] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
            float blueScale = ((ray->m_color[2] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
            float alphaScale = ((ray->m_alpha >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
            RwUInt8 topRed = static_cast<RwUInt8>(
                ((ray->m_topColor[0] >> System::MATERIAL_FRACTION_BITS) & 0xFF) * redScale);
            RwUInt8 topGreen = static_cast<RwUInt8>(
                ((ray->m_topColor[1] >> System::MATERIAL_FRACTION_BITS) & 0xFF) * greenScale);
            RwUInt8 topBlue = static_cast<RwUInt8>(
                ((ray->m_topColor[2] >> System::MATERIAL_FRACTION_BITS) & 0xFF) * blueScale);
            RwUInt8 topAlpha = static_cast<RwUInt8>(
                ((ray->m_topAlpha >> System::MATERIAL_FRACTION_BITS) & 0xFF) * alphaScale);
            RwIm3DVertexSetPos(&m_vertices[i][0], position.x + side.x, position.y + side.y,
                               position.z + side.z);
            RwIm3DVertexSetPos(&m_vertices[i][1], position.x - side.x, position.y - side.y,
                               position.z - side.z);
            RwIm3DVertexSetRGBA(&m_vertices[i][0], topRed, topGreen, topBlue, topAlpha);
            RwIm3DVertexSetRGBA(&m_vertices[i][1], topRed, topGreen, topBlue, topAlpha);

            RwUInt8 lastRed = static_cast<RwUInt8>(
                ((ray->m_lastColor[0] >> System::MATERIAL_FRACTION_BITS) & 0xFF) * redScale);
            RwUInt8 lastGreen = static_cast<RwUInt8>(
                ((ray->m_lastColor[1] >> System::MATERIAL_FRACTION_BITS) & 0xFF) * greenScale);
            RwUInt8 lastBlue = static_cast<RwUInt8>(
                ((ray->m_lastColor[2] >> System::MATERIAL_FRACTION_BITS) & 0xFF) * blueScale);
            RwUInt8 lastAlpha = static_cast<RwUInt8>(
                ((ray->m_lastAlpha >> System::MATERIAL_FRACTION_BITS) & 0xFF) * alphaScale);
            RwIm3DVertexSetPos(&m_vertices[i][2], endpoint.x + side.x, endpoint.y + side.y,
                               endpoint.z + side.z);
            RwIm3DVertexSetPos(&m_vertices[i][3], endpoint.x - side.x, endpoint.y - side.y,
                               endpoint.z - side.z);
            RwIm3DVertexSetRGBA(&m_vertices[i][2], lastRed, lastGreen, lastBlue, lastAlpha);
            RwIm3DVertexSetRGBA(&m_vertices[i][3], lastRed, lastGreen, lastBlue, lastAlpha);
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
            RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        } else {
            RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        }
        ray = m_head;
        for (int i = 0; i < m_capacity; ++i, ray = ray->m_next) {
            if (ray == 0) {
                break;
            }
            if (RwIm3DTransform(m_vertices[i], 4, 0, rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA) != 0) {
                RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
            }
        }
        RwIm3DEnd();
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(fog)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(vertexAlpha)));
        RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(std::uintptr_t(cullMode)));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    }
}

} // namespace RW3
} // namespace Effect
