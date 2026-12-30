/* EffectLocus methods; original filename unknown. */
#include "Game/EffectLocus.h"
#include "Game/EffectLocusExecUnit.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectFileData.h"
#include "Game/EffectPool.h"
#include <cmath>

namespace Effect {
namespace System {

EffectLocusExecUnit::EffectLocusExecUnit() {
    m_transform = g_identityMatrix;
    m_age = 0.0f;
    m_prev = 0;
    m_next = 0;
}

EffectLocusExecUnit::~EffectLocusExecUnit() {}

EffectLocus::EffectLocus(EffectElementDefinition *definition, EffectLaunchInfo *info,
                         EffectManager *manager)
    : EffectElement(definition, info, manager), m_head(0), m_tail(0), m_previousUnit(0),
      m_commandFlags(0), m_definitionFlags(0), m_unitCount(0), m_accumulatedTime(0.0f),
      m_command(0), m_commandHead(0), m_commandTail(0), m_commandPool(0), m_nodePool(0) {
    m_size -= sizeof(EffectElement);
    m_size += sizeof(EffectLocus);
    if (!IsActive()) {
        return;
    }
    const EffectLocusDefinition *data = static_cast<const EffectLocusDefinition *>(definition);
    if (data->subdivision < 0) {
        m_capacity = data->frameCount / (1 - data->subdivision) + 1;
        m_interval = static_cast<float>(1 - data->subdivision);
    } else {
        m_capacity = data->frameCount * (data->subdivision + 1) + 1;
        m_interval = 1.0f / (data->subdivision + 1);
    }
    m_definitionFlags |= data->emitterFlags;
    m_definitionFlags |= data->flags;
    m_definitionFlags |= data->renderFlags;
    m_nodePool = new EffectPool(sizeof(EffectLocusExecUnit), m_capacity);
    if (m_nodePool == 0 || (m_capacity != 0 && m_nodePool->GetBufferSize() == 0)) {
        Deactivate();
        return;
    }
    m_size += m_nodePool->GetTotalSize();
    int commandCount = data->commandCount;
    m_commandPool = new EffectPool(0x30, commandCount);
    if (m_commandPool == 0 || (commandCount != 0 && m_commandPool->GetBufferSize() == 0)) {
        Deactivate();
        return;
    }
    m_size += m_commandPool->GetTotalSize();
    m_command = data->command;
    const EffectCommandData *point = data->points;
    unsigned int stride = 0;
    m_pointCount = 0;
    while (point != 0) {
        if (point->type == COMMAND_LOCUS_POINT) {
            ++m_pointCount;
            stride = sizeof(EffectLocusPointData);
        } else {
            stride = 0;
        }
        if (point->hasNext != 0 && stride != 0) {
            point = reinterpret_cast<const EffectCommandData *>(
                reinterpret_cast<const unsigned char *>(point) + stride);
        } else {
            point = 0;
        }
    }
    if ((m_definitionFlags & EFFECT_DEF_CLOSE_LOOP) != 0) {
        ++m_pointCount;
    }
    if (m_pointCount < 2) {
        Deactivate();
        return;
    }
    m_color[0] = (data->color[1] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[1] = (data->color[2] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[2] = (data->color[3] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_alpha = (data->color[0] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_topColor[0] = m_topColor[1] = m_topColor[2] = m_topAlpha = MATERIAL_CHANNEL_MAX;
    m_lastColor[0] = m_lastColor[1] = m_lastColor[2] = m_lastAlpha = MATERIAL_CHANNEL_MAX;
}

EffectLocus::~EffectLocus() {
    EffectSystem::GetInstance()->SetPool(m_nodePool);
    EffectLocusExecUnit *unit = m_head;
    while (unit != 0) {
        EffectLocusExecUnit *next = unit->m_next;
        delete unit;
        unit = next;
    }
    m_head = 0;
    m_tail = 0;
    if (m_previousUnit != 0) {
        delete m_previousUnit;
        m_previousUnit = 0;
    }
    EffectCommandExec *command = m_commandHead;
    EffectSystem::GetInstance()->SetPool(m_commandPool);
    while (command != 0) {
        EffectCommandExec *next = command->m_next;
        delete command;
        command = next;
    }
    if (m_nodePool != 0) {
        delete m_nodePool;
    }
    if (m_commandPool != 0) {
        delete m_commandPool;
    }
}

void EffectLocus::UpdateCommands(float deltaTime) {
    EffectCommandExec *command = m_commandHead;
    while (command != 0) {
        if (!command->Update(deltaTime)) {
            if (command->m_prev != 0) {
                command->m_prev->m_next = command->m_next;
            }
            if (command->m_next != 0) {
                command->m_next->m_prev = command->m_prev;
            }
            if (command == m_commandHead) {
                m_commandHead = command->m_next;
            }
            if (command == m_commandTail) {
                m_commandTail = command->m_prev;
            }
            EffectCommandExec *next = command->m_next;
            delete command;
            command = next;
        } else {
            command = command->m_next;
        }
    }
}

void EffectLocus::ParseCommands() {
    while (m_command != 0) {
        if (m_commandTail != 0 && dynamic_cast<EffCmdWaitExec *>(m_commandTail) != 0) {
            return;
        }
        EffectCommandExec *command = 0;
        unsigned int stride = 0;
        switch (m_command->type) {
        case COMMAND_GLARE_SWITCH:
            command = new EffCmdGlareSWExec(m_command, &m_commandFlags);
            stride = COMMAND_GLARE_SWITCH_STRIDE;
            break;
        case COMMAND_3D_POSITION:
            command = new EffCmd3DPosExec(m_command, &m_commandFlags, &m_translation);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_3D_ROTATION:
            command = new EffCmd3DRotExec(m_command, &m_commandFlags, &m_rotation);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_3D_SCALE:
            command = new EffCmd3DSclExec(m_command, &m_commandFlags, &m_scale);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_3D_VELOCITY:
            command = new EffCmd3DVelExec(m_command, &m_commandFlags, &m_velocity);
            stride = sizeof(EffectVector3Data);
            break;
        case COMMAND_MAT_COLOR:
            command = new EffCmdMatColorExec(m_command, &m_commandFlags, m_color);
            stride = COMMAND_MAT_COLOR_STRIDE;
            break;
        case COMMAND_MAT_ALPHA:
            command = new EffCmdMatAlphaExec(m_command, &m_commandFlags, &m_alpha);
            stride = COMMAND_MAT_ALPHA_STRIDE;
            break;
        case COMMAND_TOP_COLOR:
            command = new EffCmdTopColorExec(m_command, &m_commandFlags, m_topColor);
            stride = COMMAND_MAT_COLOR_STRIDE;
            break;
        case COMMAND_TOP_ALPHA:
            command = new EffCmdTopAlphaExec(m_command, &m_commandFlags, &m_topAlpha);
            stride = COMMAND_MAT_ALPHA_STRIDE;
            break;
        case COMMAND_LAST_COLOR:
            command = new EffCmdLastColorExec(m_command, &m_commandFlags, m_lastColor);
            stride = COMMAND_MAT_COLOR_STRIDE;
            break;
        case COMMAND_LAST_ALPHA:
            command = new EffCmdLastAlphaExec(m_command, &m_commandFlags, &m_lastAlpha);
            stride = COMMAND_MAT_ALPHA_STRIDE;
            break;
        case COMMAND_WAIT:
            command = new EffCmdWaitExec(m_command, &m_commandFlags, m_commandTail);
            stride = sizeof(EffectWaitData);
            break;
        case COMMAND_LOOP_START:
            command = new EffCmdLoopStartExec(m_command, &m_commandFlags);
            stride = sizeof(EffectLoopStartData);
            ++m_loopDepth;
            if (m_stoppedLoopDepth != 0 || IsStopRequested()) {
                ++m_stoppedLoopDepth;
            }
            break;
        case COMMAND_LOOP_END: {
            const EffectCommandData *restart = 0;
            if (m_stoppedLoopDepth != 0 || IsStopRequested()) {
                command = new EffCmdLoopEndExec(m_command, &m_commandFlags, m_commandTail, 0);
                if (m_stoppedLoopDepth != 0) {
                    --m_stoppedLoopDepth;
                }
            } else {
                command =
                    new EffCmdLoopEndExec(m_command, &m_commandFlags, m_commandTail, &restart);
            }
            if (restart != 0) {
                m_command = restart;
                stride = sizeof(EffectLoopStartData);
            } else {
                stride = sizeof(EffectCommandData);
                --m_loopDepth;
            }
            break;
        }
        case COMMAND_CALLBACK:
            command = new EffCmdCallbackExec(m_command, &m_commandFlags);
            stride = COMMAND_CALLBACK_STRIDE;
            break;
        case COMMAND_REQUEST_STOP:
            command = new EffCmdRequestStopExec(m_command, &m_commandFlags, this);
            stride = sizeof(EffectCommandData);
            break;
        default:
            return;
        }
        if (command != 0) {
            if (m_commandTail != 0) {
                m_commandTail->m_next = command;
                command->m_prev = m_commandTail;
                m_commandTail = command;
            } else {
                m_commandHead = m_commandTail = command;
            }
        } else {
            m_commandFlags |= COMMAND_STOP_REQUESTED;
            return;
        }
        if (m_command->hasNext != 0 && stride != 0) {
            m_command = reinterpret_cast<const EffectCommandData *>(
                reinterpret_cast<const unsigned char *>(m_command) + stride);
        } else {
            m_command = 0;
        }
    }
}

void EffectLocus::EmitUnits(float deltaTime) {
    Matrix34 current;
    Quat previousRotation;
    Quat currentRotation;
    Vector3 scale;
    Vector3 currentScale;
    if ((m_definitionFlags & EFFECT_DEF_LINK_TRANSFORM) != 0) {
        current = g_identityMatrix;
    } else {
        current = m_transform;
    }
    currentRotation = Quat::FromMatrix(current);
    currentScale.x = std::sqrt(current.values[0][0] * current.values[0][0] +
                               current.values[1][0] * current.values[1][0] +
                               current.values[2][0] * current.values[2][0]);
    currentScale.y = std::sqrt(current.values[0][1] * current.values[0][1] +
                               current.values[1][1] * current.values[1][1] +
                               current.values[2][1] * current.values[2][1]);
    currentScale.z = std::sqrt(current.values[0][2] * current.values[0][2] +
                               current.values[1][2] * current.values[1][2] +
                               current.values[2][2] * current.values[2][2]);
    EffectSystem::GetInstance()->SetPool(m_nodePool);
    EffectLocusExecUnit *unit;
    if (m_previousUnit == 0) {
        // The original assumes both initial allocations succeed.
        m_previousUnit = new EffectLocusExecUnit;
        m_previousUnit->m_transform = current;
        unit = new EffectLocusExecUnit;
        m_head = m_tail = unit;
        unit->m_transform = current;
        unit->m_age = m_accumulatedTime;
        m_accumulatedTime = 0.0f;
        ++m_unitCount;
        ++m_addedCount;
    } else {
        m_accumulatedTime += deltaTime;
        // The original does not reject zero or negative intervals.
        while (m_accumulatedTime > m_interval) {
            unit = new EffectLocusExecUnit;
            if (unit == 0) {
                unit = m_head;
                m_head = m_head->m_next;
                if (m_head != 0) {
                    m_head->m_prev = 0;
                }
                //! @bug When recycling the only node (m_head == m_tail, e.g. m_capacity == 2),
                //! the original clears m_head without clearing m_tail; reallocating that block
                //! then links m_tail to itself and leaves m_head null.
#ifndef SHADOW_MATCHING
                if (m_head == 0) {
                    m_tail = 0;
                }
#endif
                delete unit;
                --m_unitCount;
                ++m_removedCount;
                unit = new EffectLocusExecUnit;
                if (unit == 0) {
                    break;
                }
            }
            Matrix34 *previous;
            if (m_tail != 0) {
                previous = &m_tail->m_transform;
            } else {
                previous = &m_previousUnit->m_transform;
            }
            ++m_unitCount;
            ++m_addedCount;
            if (m_tail != 0) {
                m_tail->m_next = unit;
                unit->m_prev = m_tail;
                m_tail = unit;
            } else {
                m_head = m_tail = unit;
            }
            float t = m_interval / m_accumulatedTime;
            previousRotation = Quat::FromMatrix(*previous);
            scale.x = std::sqrt(previous->values[0][0] * previous->values[0][0] +
                                previous->values[1][0] * previous->values[1][0] +
                                previous->values[2][0] * previous->values[2][0]);
            scale.y = std::sqrt(previous->values[0][1] * previous->values[0][1] +
                                previous->values[1][1] * previous->values[1][1] +
                                previous->values[2][1] * previous->values[2][1]);
            scale.z = std::sqrt(previous->values[0][2] * previous->values[0][2] +
                                previous->values[1][2] * previous->values[1][2] +
                                previous->values[2][2] * previous->values[2][2]);
            unit->m_transform =
                Matrix34::Rotation(Quat::Slerp(previousRotation, currentRotation, t));
            unit->m_transform.values[0][3] =
                (1.0f - t) * previous->values[0][3] + t * current.values[0][3];
            unit->m_transform.values[1][3] =
                (1.0f - t) * previous->values[1][3] + t * current.values[1][3];
            unit->m_transform.values[2][3] =
                (1.0f - t) * previous->values[2][3] + t * current.values[2][3];
            scale.x = (1.0f - t) * scale.x + t * currentScale.x;
            scale.y = (1.0f - t) * scale.y + t * currentScale.y;
            scale.z = (1.0f - t) * scale.z + t * currentScale.z;
            unit->m_transform.Scale(scale);
            m_accumulatedTime -= m_interval;
            unit->m_age = m_accumulatedTime;
        }
        m_previousUnit->m_transform = current;
    }
}

void EffectLocus::DrainUnits(float deltaTime) {
    if ((m_definitionFlags & EFFECT_DEF_INFINITE_LIFETIME) == 0) {
        return;
    }
    if (m_previousUnit == 0 || m_head == 0) {
        return;
    }
    m_accumulatedTime += deltaTime;
    EffectSystem::GetInstance()->SetPool(m_nodePool);
    while (m_accumulatedTime > m_interval && m_head != 0) {
        EffectLocusExecUnit *unit = m_head;
        m_head = m_head->m_next;
        if (m_head != 0) {
            m_head->m_prev = 0;
        }
        delete unit;
        --m_unitCount;
        ++m_removedCount;
        m_accumulatedTime -= m_interval;
    }
    if (m_head == 0) {
        m_tail = 0;
    }
}

void EffectLocus::ExpireUnits(float deltaTime) {
    const EffectLocusDefinition *definition =
        static_cast<const EffectLocusDefinition *>(m_definition);
    if ((m_definitionFlags & EFFECT_DEF_INFINITE_LIFETIME) != 0) {
        return;
    }
    float lifetime = definition->lifetime + 0.0001f;
    EffectLocusExecUnit *unit = m_head;
    while (unit != 0) {
        EffectLocusExecUnit *next = unit->m_next;
        if ((m_flags & ELEMENT_UPDATED) != 0) {
            unit->m_age += deltaTime;
        }
        if (unit->m_age > lifetime) {
            if (unit->m_prev != 0) {
                unit->m_prev->m_next = unit->m_next;
            }
            if (unit->m_next != 0) {
                unit->m_next->m_prev = unit->m_prev;
            }
            if (unit == m_head) {
                m_head = unit->m_next;
            }
            if (unit == m_tail) {
                m_tail = unit->m_prev;
            }
            delete unit;
            --m_unitCount;
            ++m_removedCount;
        }
        unit = next;
    }
}

void EffectLocus::Update(float deltaTime) {
    if (!IsActive()) {
        return;
    }
    if (IsPaused()) {
        return;
    }
    m_addedCount = 0;
    m_removedCount = 0;
    const EffectLocusDefinition *definition =
        static_cast<const EffectLocusDefinition *>(m_definition);
    if ((m_flags & ELEMENT_UPDATED) != 0) {
        m_elapsed += deltaTime;
    }
    if ((m_definitionFlags & EFFECT_DEF_INFINITE_DURATION) == 0 &&
        m_elapsed > definition->duration + 0.0001f) {
        Deactivate();
        return;
    }
    EffectSystem::GetInstance()->SetPool(m_commandPool);
    ParseCommands();
    if ((m_commandFlags & COMMAND_STOP_REQUESTED) == 0) {
        UpdateCommands(deltaTime);
    }
    if ((m_commandFlags & COMMAND_STOP_REQUESTED) != 0) {
        Deactivate();
        return;
    }
    UpdateTransform(deltaTime);
    if (IsStopRequested()) {
        if ((m_definitionFlags & EFFECT_DEF_FINISH_COMMANDS) != 0 && m_commandHead != 0) {
            EmitUnits(deltaTime);
            ExpireUnits(deltaTime);
        } else {
            DrainUnits(deltaTime);
            //! @bug For finite-lifetime loci, DrainUnits returns early without switching the
            //! active pool from m_commandPool, so ExpireUnits frees nodes into m_commandPool
            //! instead of m_nodePool.
#ifndef SHADOW_MATCHING
            EffectSystem::GetInstance()->SetPool(m_nodePool);
#endif
            ExpireUnits(deltaTime);
            if (m_unitCount == 0) {
                Deactivate();
            }
        }
    } else {
        EmitUnits(deltaTime);
        ExpireUnits(deltaTime);
    }
}

} // namespace System
} // namespace Effect
