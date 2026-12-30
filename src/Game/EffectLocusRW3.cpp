/* EffectLocusRW3 methods; original filename unknown. */
#include <cmath>

#include "Game/EffectLocusRW3.h"
#include "Game/EffectLocusExecUnit.h"
#include "Game/EffectSystemRW3.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectFileData.h"
#include <cstdint>

namespace Effect {
namespace RW3 {

EffectLocusRW3::EffectLocusRW3(System::EffectLocusDefinition *definition,
                               System::EffectLaunchInfo *info, System::EffectManager *manager)
    : System::EffectLocus(definition, info, manager), m_vertices(0) {
    m_size -= sizeof(System::EffectLocus);
    m_size += sizeof(EffectLocusRW3);
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    m_vertices = static_cast<RwIm3DVertex *>(System::EffectSystem::GetInstance()->Allocate(
        sizeof(RwIm3DVertex) * (m_capacity * m_pointCount * 2)));
    if (m_vertices == 0) {
        m_flags &= ~System::ELEMENT_ACTIVE;
        return;
    }
    m_size += sizeof(RwIm3DVertex) * m_capacity * m_pointCount * 2;
}

EffectLocusRW3::~EffectLocusRW3() {
    RwIm3DVertex *vertices = m_vertices;
    if (vertices != 0) {
        System::EffectSystem::GetInstance()->Free(vertices);
        m_vertices = 0;
    }
}

void EffectLocusRW3::Update(float deltaTime) {
    System::EffectLocus::Update(deltaTime);
    if ((m_flags & System::ELEMENT_ACTIVE) == 0) {
        return;
    }
    if ((m_flags & System::ELEMENT_PAUSED) != 0) {
        return;
    }
    if (m_unitCount != 0 && m_previousUnit != 0 &&
        (m_definitionFlags & System::EFFECT_DEF_BILLBOARD) == 0) {
        BuildVertices();
    }
}

void EffectLocusRW3::Render() {
    if ((m_flags & System::ELEMENT_ACTIVE) && !(m_flags & System::ELEMENT_HIDDEN) &&
        m_unitCount != 0 && m_previousUnit) {
        if (m_definitionFlags & System::EFFECT_DEF_BILLBOARD) {
            BuildVertices();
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
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, NULL);
        if (m_definitionFlags & System::EFFECT_DEF_DISABLE_FOG) {
            RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(FALSE)));
        } else {
            RwRenderStateSet(rwRENDERSTATEFOGENABLE,
                             reinterpret_cast<void *>(std::uintptr_t(TRUE)));
        }

        if (m_capacity <= m_pointCount) {
            int index = 0;
            for (System::EffectLocusExecUnit *unit = m_head; unit; unit = unit->m_next, ++index) {
                if (RwIm3DTransform(m_vertices + index * m_pointCount * 2, m_pointCount * 2, NULL,
                                    rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA)) {
                    RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
                }
            }
            RwIm3DEnd();
        } else {
            for (int index = 0; index < m_pointCount - 1; ++index) {
                if (RwIm3DTransform(m_vertices + index * m_capacity * 2, (m_unitCount + 1) * 2,
                                    NULL, rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA)) {
                    RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
                }
            }
            // The original does not end the Im3D transform in this branch.
        }

        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(fog)));
        RwRenderStateSet(rwRENDERSTATEVERTEXALPHAENABLE,
                         reinterpret_cast<void *>(std::uintptr_t(vertexAlpha)));
        RwRenderStateSet(rwRENDERSTATECULLMODE, reinterpret_cast<void *>(std::uintptr_t(cullMode)));
        RwRenderStateSet(rwRENDERSTATETEXTURERASTER, raster);
    }
}

void EffectLocusRW3::BuildVertices() {
    int prevRow;
    const System::EffectLocusDefinition *definition =
        static_cast<const System::EffectLocusDefinition *>(m_definition);
    Vector3 cameraPosition;
    if ((m_definitionFlags & System::EFFECT_DEF_BILLBOARD) != 0) {
        EffectSystemRW3 *system =
            dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
        RwCamera *camera = system->GetCamera();
        RwFrame *frame = RwCameraGetFrame(camera);
        cameraPosition.x = frame->modelling.pos.x;
        cameraPosition.y = frame->modelling.pos.y;
        cameraPosition.z = frame->modelling.pos.z;
    }
    RwRGBAReal baseColor;
    baseColor.red = ((m_color[0] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
    baseColor.green = ((m_color[1] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
    baseColor.blue = ((m_color[2] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
    baseColor.alpha = ((m_alpha >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
    RwRGBAReal topColor;
    topColor.red = ((m_topColor[0] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
    topColor.green = ((m_topColor[1] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
    topColor.blue = ((m_topColor[2] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
    topColor.alpha = ((m_topAlpha >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
    RwRGBAReal lastColor;
    lastColor.red = ((m_lastColor[0] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
    lastColor.green = ((m_lastColor[1] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
    lastColor.blue = ((m_lastColor[2] >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
    lastColor.alpha = ((m_lastAlpha >> System::MATERIAL_FRACTION_BITS) & 0xFF) / 255.0f;
    Vector3 position;
    RwRGBAReal color = {lastColor.red, lastColor.green, lastColor.blue, lastColor.alpha};
    System::EffectLocusExecUnit *unit = m_head;
    const System::EffectCommandData *command;
    int row = 0;
    int pointIndex;
    int vertexIndex;
    int previousIndex;
    bool updatePositions;
    while (unit != 0) {
        if ((m_definitionFlags & System::EFFECT_DEF_GRADIENT_COLOR) != 0) {
            float inverse;
            float ratio = static_cast<float>(row) / m_unitCount;
            inverse = 1.0f - ratio;
            color.red = inverse * lastColor.red + ratio * topColor.red;
            color.green = inverse * lastColor.green + ratio * topColor.green;
            color.blue = inverse * lastColor.blue + ratio * topColor.blue;
            color.alpha = inverse * lastColor.alpha + ratio * topColor.alpha;
        }
        color.red *= baseColor.red;
        color.green *= baseColor.green;
        color.blue *= baseColor.blue;
        color.alpha *= baseColor.alpha;
        Matrix34 matrix;
        if ((m_definitionFlags & System::EFFECT_DEF_LINK_TRANSFORM) == 0 &&
            (m_definitionFlags & System::EFFECT_DEF_BILLBOARD) == 0 &&
            row + m_removedCount <= (m_unitCount - 1) - m_addedCount) {
            updatePositions = false;
        } else {
            updatePositions = true;
            if ((m_definitionFlags & System::EFFECT_DEF_LINK_TRANSFORM) != 0) {
                matrix = m_transform * unit->m_transform;
            } else {
                matrix = unit->m_transform;
            }
            if ((m_definitionFlags & System::EFFECT_DEF_BILLBOARD) != 0) {
                Vector3 direction;
                Vector3 reference(1.0f, 0.0f, 0.0f);
                direction = matrix.Inverse() * cameraPosition;
                direction.z = 0.0f;
                direction.Normalize();
                Vector3 axis = Cross(reference, direction);
                if (axis.Length() > 0.0001f) {
                    axis.Normalize();
                    float angle = std::acos(Dot(reference, direction));
                    Quat rotation(Quat::FromAxisAngle(axis, angle));
                    matrix.Rotate(rotation);
                }
            }
        }
        command = definition->points;
        prevRow = row - 1;
        pointIndex = 0;
        while (command != 0) {
            if (command->type != System::COMMAND_LOCUS_POINT) {
                break;
            }
            const System::EffectLocusPointData *point =
                static_cast<const System::EffectLocusPointData *>(command);
            if (m_capacity <= m_pointCount) {
                vertexIndex = (pointIndex + row * m_pointCount) * 2;
                if (row > 0) {
                    previousIndex = (pointIndex + prevRow * m_pointCount) * 2 + 1;
                } else {
                    previousIndex = -1;
                }
            } else {
                vertexIndex = (row + pointIndex * m_capacity) * 2;
                if (pointIndex > 0) {
                    previousIndex = (row + (pointIndex - 1) * m_capacity) * 2 + 1;
                } else {
                    previousIndex = -1;
                }
            }
            if (updatePositions) {
                position.x = point->position.x;
                position.y = point->position.y;
                position.z = point->position.z;
                position = matrix * position;
                RwIm3DVertexSetPos(&m_vertices[vertexIndex], position.x, position.y, position.z);
            } else {
                int cachedIndex;
                if (m_capacity <= m_pointCount) {
                    cachedIndex = (pointIndex + (row + m_removedCount) * m_pointCount) * 2;
                } else {
                    cachedIndex = (row + m_removedCount + pointIndex * m_capacity) * 2;
                }
                m_vertices[vertexIndex] = m_vertices[cachedIndex];
            }
            RwIm3DVertexSetRGBA(&m_vertices[vertexIndex],
                                static_cast<RwUInt8>(color.red * point->color.red),
                                static_cast<RwUInt8>(color.green * point->color.green),
                                static_cast<RwUInt8>(color.blue * point->color.blue),
                                static_cast<RwUInt8>(color.alpha * point->color.alpha));
            if (previousIndex >= 0) {
                m_vertices[previousIndex] = m_vertices[vertexIndex];
            }
            if (command->hasNext != 0) {
                command = reinterpret_cast<const System::EffectCommandData *>(
                    reinterpret_cast<const unsigned char *>(command) +
                    sizeof(System::EffectLocusPointData));
            } else {
                if ((m_definitionFlags & System::EFFECT_DEF_CLOSE_LOOP) != 0) {
                    if (m_capacity <= m_pointCount) {
                        int nextPoint = pointIndex + 1;
                        m_vertices[(nextPoint + row * m_pointCount) * 2] =
                            m_vertices[row * m_pointCount * 2];
                        if (row > 0) {
                            m_vertices[(nextPoint + prevRow * m_pointCount) * 2 + 1] =
                                m_vertices[prevRow * m_pointCount * 2 + 1];
                        }
                    } else {
                        m_vertices[(row + pointIndex * m_capacity) * 2 + 1] = m_vertices[row * 2];
                    }
                }
                break;
            }
            ++pointIndex;
        }
        if (unit->m_next == 0) {
            if (unit != m_previousUnit) {
                unit = m_previousUnit;
                color = topColor;
            } else {
                unit = 0;
            }
        } else {
            unit = unit->m_next;
            color.red = color.green = color.blue = color.alpha = 1.0f;
        }
        ++row;
    }
}

} // namespace RW3
} // namespace Effect
