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

EffectLocusRW3::EffectLocusRW3(System::EffectElementDefinition *definition,
                               System::EffectLaunchInfo *info, System::EffectManager *manager)
    : System::EffectLocus(definition, info, manager), m_vertices(0) {
    m_size -= sizeof(System::EffectLocus);
    m_size += sizeof(EffectLocusRW3);
    if (!IsActive()) {
        return;
    }
    m_vertices = static_cast<RwIm3DVertex *>(System::EffectSystem::GetInstance()->Allocate(
        m_capacity * m_pointCount * 2 * sizeof(RwIm3DVertex)));
    if (m_vertices == 0) {
        Deactivate();
        return;
    }
    m_size += sizeof(RwIm3DVertex) * m_capacity * m_pointCount * 2;
    //! @bug BuildVertices sets only the position and the color of a vertex but copies whole
    //! vertices, so the original also copies the unset normal and texture coordinates (for example
    //! at USA (GUPE8P) 0x8043A2A4). Render does not use them. Portable builds clear the vertices.
#ifndef SHADOW_MATCHING
    System::EffectSystem::GetInstance()->Fill(m_vertices, 0,
                                              m_capacity * m_pointCount * 2 * sizeof(RwIm3DVertex));
#endif
}

EffectLocusRW3::~EffectLocusRW3() {
    if (m_vertices != 0) {
        System::EffectSystem::GetInstance()->Free(m_vertices);
        m_vertices = 0;
    }
}

void EffectLocusRW3::Update(float deltaTime) {
    System::EffectLocus::Update(deltaTime);
    if (!IsActive()) {
        return;
    }
    if (IsPaused()) {
        return;
    }
    if (m_unitCount == 0) {
        return;
    }
    if (m_previousUnit == 0) {
        return;
    }
    if ((m_definitionFlags & System::EFFECT_DEF_BILLBOARD) == 0) {
        BuildVertices();
    }
}

void EffectLocusRW3::Render() {
    if (!IsActive()) {
        return;
    }
    if (IsHidden()) {
        return;
    }
    if (m_unitCount == 0) {
        return;
    }
    if (m_previousUnit == 0) {
        return;
    }
    if ((m_definitionFlags & System::EFFECT_DEF_BILLBOARD) != 0) {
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
    if ((m_definitionFlags & System::EFFECT_DEF_DISABLE_FOG) != 0) {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(FALSE)));
    } else {
        RwRenderStateSet(rwRENDERSTATEFOGENABLE, reinterpret_cast<void *>(std::uintptr_t(TRUE)));
    }

    if (m_capacity <= m_pointCount) {
        int index = 0;
        System::EffectLocusExecUnit *unit = m_head;
        while (unit != 0) {
            if (RwIm3DTransform(&m_vertices[index * m_pointCount * 2], m_pointCount * 2, NULL,
                                rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA) != 0) {
                RwIm3DRenderPrimitive(rwPRIMTYPETRISTRIP);
            }
            unit = unit->m_next;
            index++;
        }
        RwIm3DEnd();
    } else {
        for (int index = 0; index < m_pointCount - 1; index++) {
            if (RwIm3DTransform(&m_vertices[index * m_capacity * 2], (m_unitCount + 1) * 2, NULL,
                                rwIM3D_VERTEXXYZ | rwIM3D_VERTEXRGBA) != 0) {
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

void EffectLocusRW3::BuildVertices() {
    const System::EffectLocusDefinition *definition =
        static_cast<const System::EffectLocusDefinition *>(m_definition);
    Vector3 cameraPosition;
    if ((m_definitionFlags & System::EFFECT_DEF_BILLBOARD) != 0) {
        EffectSystemRW3 *system =
            dynamic_cast<EffectSystemRW3 *>(System::EffectSystem::GetInstance());
        RwCamera *camera = system->GetCamera();
        RwFrame *frame = RwCameraGetFrame(camera);
        RwMatrix *cameraMatrix = &frame->modelling;
        RwV3d *origin = &cameraMatrix->pos;
        cameraPosition.x = origin->x;
        cameraPosition.y = origin->y;
        cameraPosition.z = origin->z;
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
    Matrix34 matrix;
    System::EffectLocusExecUnit *unit = m_head;
    const System::EffectCommandData *command;
    int row = 0;
    int pointIndex;
    int vertexIndex;
    int previousIndex;
    bool updatePositions = false;
    while (unit != 0) {
        if ((m_definitionFlags & System::EFFECT_DEF_GRADIENT_COLOR) != 0) {
            float ratio = static_cast<float>(row) / m_unitCount;
            color.red = (1.0f - ratio) * lastColor.red + ratio * topColor.red;
            color.green = (1.0f - ratio) * lastColor.green + ratio * topColor.green;
            color.blue = (1.0f - ratio) * lastColor.blue + ratio * topColor.blue;
            color.alpha = (1.0f - ratio) * lastColor.alpha + ratio * topColor.alpha;
        }
        color.red *= baseColor.red;
        color.green *= baseColor.green;
        color.blue *= baseColor.blue;
        color.alpha *= baseColor.alpha;
        if ((m_definitionFlags & System::EFFECT_DEF_LINK_TRANSFORM) == 0 &&
            (m_definitionFlags & System::EFFECT_DEF_BILLBOARD) == 0 &&
            row + m_removedCount <= m_unitCount - 1 - m_addedCount) {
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
                float length = axis.Length();
                if (length > 0.0001f) {
                    axis.Normalize();
                    Quat rotation = Quat::FromAxisAngle(axis, std::acos(Dot(reference, direction)));
                    matrix.Rotate(rotation);
                }
            }
        }
        command = definition->points;
        int stride = 0;
        pointIndex = 0;
        while (command != 0) {
            if (command->type == System::COMMAND_LOCUS_POINT) {
                if (m_capacity <= m_pointCount) {
                    vertexIndex = (row * m_pointCount + pointIndex) * 2;
                    if (row > 0) {
                        previousIndex = ((row - 1) * m_pointCount + pointIndex) * 2 + 1;
                    } else {
                        previousIndex = -1;
                    }
                } else {
                    vertexIndex = (pointIndex * m_capacity + row) * 2;
                    if (pointIndex > 0) {
                        previousIndex = ((pointIndex - 1) * m_capacity + row) * 2 + 1;
                    } else {
                        previousIndex = -1;
                    }
                }
                const System::EffectLocusPointData *point =
                    static_cast<const System::EffectLocusPointData *>(command);
                if (updatePositions) {
                    position.x = point->position.x;
                    position.y = point->position.y;
                    position.z = point->position.z;
                    position = matrix * position;
                    RwIm3DVertexSetPos(&m_vertices[vertexIndex], position.x, position.y,
                                       position.z);
                } else {
                    int cachedIndex;
                    if (m_capacity <= m_pointCount) {
                        cachedIndex = ((row + m_removedCount) * m_pointCount + pointIndex) * 2;
                    } else {
                        cachedIndex = (pointIndex * m_capacity + (row + m_removedCount)) * 2;
                    }
                    m_vertices[vertexIndex] = m_vertices[cachedIndex];
                }
                RwRGBA vertexColor;
                vertexColor.red = static_cast<RwUInt8>(color.red * point->color.red);
                vertexColor.green = static_cast<RwUInt8>(color.green * point->color.green);
                vertexColor.blue = static_cast<RwUInt8>(color.blue * point->color.blue);
                vertexColor.alpha = static_cast<RwUInt8>(color.alpha * point->color.alpha);
                RwIm3DVertexSetRGBA(&m_vertices[vertexIndex], vertexColor.red, vertexColor.green,
                                    vertexColor.blue, vertexColor.alpha);
                if (previousIndex >= 0) {
                    m_vertices[previousIndex] = m_vertices[vertexIndex];
                }
                stride = sizeof(System::EffectLocusPointData);
            } else {
                break;
            }
            if (command->hasNext != 0) {
                command = reinterpret_cast<const System::EffectCommandData *>(
                    reinterpret_cast<const unsigned char *>(command) + stride);
            } else {
                if ((m_definitionFlags & System::EFFECT_DEF_CLOSE_LOOP) != 0) {
                    if (m_capacity <= m_pointCount) {
                        m_vertices[(row * m_pointCount + (pointIndex + 1)) * 2] =
                            m_vertices[row * m_pointCount * 2];
                        if (row > 0) {
                            m_vertices[((row - 1) * m_pointCount + (pointIndex + 1)) * 2 + 1] =
                                m_vertices[(row - 1) * m_pointCount * 2 + 1];
                        }
                    } else {
                        m_vertices[(pointIndex * m_capacity + row) * 2 + 1] = m_vertices[row * 2];
                    }
                }
                break;
            }
            pointIndex++;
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
        row++;
    }
}

} // namespace RW3
} // namespace Effect
