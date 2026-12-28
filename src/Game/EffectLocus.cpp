/* EffectLocus methods; original filename unknown. */
#include "Game/EffectLocus.h"
#include "Game/EffectLocusExecUnit.h"
#include "Game/EffectCommandExec.h"
#include "Game/UnkEffectFileData.h"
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

EffectLocus::EffectLocus(UnkEffectElementData7 *definition, EffectLaunchInfo *info,
                         EffectManager *manager)
    : EffectElement(definition, info, manager), m_head(0), m_tail(0), m_previousUnit(0),
      m_commandFlags(0), m_definitionFlags(0), m_unitCount(0), m_accumulatedTime(0.0f),
      m_command(0), m_commandHead(0), m_commandTail(0), m_commandPool(0), m_nodePool(0) {
    m_size -= sizeof(EffectElement);
    m_size += sizeof(EffectLocus);
    if ((m_flags & ELEMENT_ACTIVE) == 0) {
        return;
    }
    if (definition->subdivision < 0) {
        m_capacity = definition->frameCount / (1 - definition->subdivision) + 1;
        m_interval = static_cast<float>(1 - definition->subdivision);
    } else {
        m_capacity = definition->frameCount * (definition->subdivision + 1) + 1;
        m_interval = 1.0f / (definition->subdivision + 1);
    }
    m_definitionFlags |= definition->emitterFlags;
    m_definitionFlags |= definition->flags;
    m_definitionFlags |= definition->renderFlags;
    m_nodePool = new EffectPool(sizeof(EffectLocusExecUnit), m_capacity);
    if (m_nodePool == 0 ||
        (m_capacity != 0 &&
         m_nodePool->m_blockStride * (m_nodePool->m_usedCount + m_nodePool->m_freeCount) == 0)) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    m_size += m_nodePool->m_blockStride * (m_nodePool->m_usedCount + m_nodePool->m_freeCount) +
              sizeof(EffectPool);
    int commandCount = definition->commandCount;
    m_commandPool = new EffectPool(0x30, commandCount);
    if (m_commandPool == 0 ||
        (commandCount != 0 &&
         m_commandPool->m_blockStride * (m_commandPool->m_usedCount + m_commandPool->m_freeCount) ==
             0)) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    m_size +=
        m_commandPool->m_blockStride * (m_commandPool->m_usedCount + m_commandPool->m_freeCount) +
        sizeof(EffectPool);
    m_command = definition->command;
    const EffectCommandData *point = definition->points;
    m_pointCount = 0;
    while (point != 0) {
        unsigned int stride;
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
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    m_color[0] = (definition->color[1] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[1] = (definition->color[2] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[2] = (definition->color[3] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_alpha = (definition->color[0] & 0xFF) << MATERIAL_FRACTION_BITS;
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

void EffectLocus::ParseCommands() {
    while (m_command != 0) {
        if (m_commandTail != 0 && dynamic_cast<EffCmdWaitExec *>(m_commandTail) != 0) {
            return;
        }
        EffectCommandExec *command = 0;
        unsigned int stride;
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
            if (m_stoppedLoopDepth != 0 || (m_flags & ELEMENT_STOP_REQUESTED) != 0) {
                ++m_stoppedLoopDepth;
            }
            break;
        case COMMAND_LOOP_END: {
            const EffectCommandData *restart = 0;
            if (m_stoppedLoopDepth != 0 || (m_flags & ELEMENT_STOP_REQUESTED) != 0) {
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
    if ((m_definitionFlags & EFFECT_DEF_LINK_TRANSFORM) != 0) {
        current = g_identityMatrix;
    } else {
        current = m_transform;
    }
    currentRotation = Quat::FromMatrix(current);
    float currentScaleX = std::sqrt(current.values[2][0] * current.values[2][0] +
                                    (current.values[0][0] * current.values[0][0] +
                                     current.values[1][0] * current.values[1][0]));
    float currentScaleY = std::sqrt(current.values[2][1] * current.values[2][1] +
                                    (current.values[0][1] * current.values[0][1] +
                                     current.values[1][1] * current.values[1][1]));
    float currentScaleZ = std::sqrt(current.values[2][2] * current.values[2][2] +
                                    (current.values[0][2] * current.values[0][2] +
                                     current.values[1][2] * current.values[1][2]));
    EffectSystem::GetInstance()->SetPool(m_nodePool);
    if (m_previousUnit == 0) {
        // The original assumes both initial allocations succeed.
        m_previousUnit = new EffectLocusExecUnit;
        m_previousUnit->m_transform = current;
        EffectLocusExecUnit *unit = new EffectLocusExecUnit;
        m_tail = unit;
        m_head = unit;
        unit->m_transform = current;
        unit->m_age = m_accumulatedTime;
        m_accumulatedTime = 0.0f;
        ++m_unitCount;
        ++m_addedCount;
    } else {
        m_accumulatedTime += deltaTime;
        // The original does not reject zero or negative intervals.
        while (m_accumulatedTime > m_interval) {
            EffectLocusExecUnit *unit = new EffectLocusExecUnit;
            if (unit == 0) {
                EffectLocusExecUnit *old = m_head;
                m_head = old->m_next;
                if (m_head != 0) {
                    m_head->m_prev = 0;
                }
                delete old;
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
                m_tail = unit;
                m_head = unit;
            }
            float t = m_interval / m_accumulatedTime;
            previousRotation = Quat::FromMatrix(*previous);
            scale.x = std::sqrt(previous->values[2][0] * previous->values[2][0] +
                                (previous->values[0][0] * previous->values[0][0] +
                                 previous->values[1][0] * previous->values[1][0]));
            scale.y = std::sqrt(previous->values[2][1] * previous->values[2][1] +
                                (previous->values[0][1] * previous->values[0][1] +
                                 previous->values[1][1] * previous->values[1][1]));
            scale.z = std::sqrt(previous->values[2][2] * previous->values[2][2] +
                                (previous->values[0][2] * previous->values[0][2] +
                                 previous->values[1][2] * previous->values[1][2]));
            unit->m_transform =
                Matrix34::Rotation(Quat::Slerp(previousRotation, currentRotation, t));
            float previousWeight = 1.0f - t;
            unit->m_transform.values[0][3] =
                previousWeight * previous->values[0][3] + t * current.values[0][3];
            unit->m_transform.values[1][3] =
                previousWeight * previous->values[1][3] + t * current.values[1][3];
            unit->m_transform.values[2][3] =
                previousWeight * previous->values[2][3] + t * current.values[2][3];
            scale.x = previousWeight * scale.x + t * currentScaleX;
            scale.y = previousWeight * scale.y + t * currentScaleY;
            scale.z = previousWeight * scale.z + t * currentScaleZ;
            unit->m_transform.Scale(scale);
            m_accumulatedTime -= m_interval;
            unit->m_age = m_accumulatedTime;
        }
        m_previousUnit->m_transform = current;
    }
}

inline void EffectLocus::ExpireUnits(float deltaTime) {
    const UnkEffectElementData7 *definition =
        static_cast<const UnkEffectElementData7 *>(m_definition);
    if ((m_definitionFlags & EFFECT_DEF_INFINITE_LIFETIME) != 0) {
        return;
    }
    float lifetime = 0.0001f + definition->lifetime;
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

/* Matching workaround: this helper boundary is inferred. With the traversal written directly
 * in Update, GC/2.7 saves the next unit in r30 instead of r29 in all three ExpireUnits loops.
 * Revisit if the original command list interface is recovered. */
inline void EffectLocus::UpdateCommands(float deltaTime) {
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

void EffectLocus::Update(float deltaTime) {
    if ((m_flags & ELEMENT_ACTIVE) == 0) {
        return;
    }
    if ((m_flags & ELEMENT_PAUSED) != 0) {
        return;
    }
    m_addedCount = 0;
    m_removedCount = 0;
    const UnkEffectElementData7 *definition =
        static_cast<const UnkEffectElementData7 *>(m_definition);
    if ((m_flags & ELEMENT_UPDATED) != 0) {
        m_elapsed += deltaTime;
    }
    if ((m_definitionFlags & EFFECT_DEF_INFINITE_DURATION) == 0 &&
        m_elapsed > definition->duration + 0.0001f) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    EffectSystem::GetInstance()->SetPool(m_commandPool);
    ParseCommands();
    if ((m_commandFlags & COMMAND_STOP_REQUESTED) == 0) {
        UpdateCommands(deltaTime);
    }
    if ((m_commandFlags & COMMAND_STOP_REQUESTED) != 0) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    UpdateTransform(deltaTime);
    if ((m_flags & ELEMENT_STOP_REQUESTED) != 0) {
        if ((m_definitionFlags & EFFECT_DEF_FINISH_COMMANDS) != 0 && m_commandHead != 0) {
            EmitUnits(deltaTime);
            ExpireUnits(deltaTime);
        } else {
            if ((m_definitionFlags & EFFECT_DEF_INFINITE_LIFETIME) != 0 && m_previousUnit != 0 &&
                m_head != 0) {
                m_accumulatedTime += deltaTime;
                EffectSystem::GetInstance()->SetPool(m_nodePool);
                while (m_accumulatedTime > m_interval && m_head != 0) {
                    EffectLocusExecUnit *unit = m_head;
                    m_head = unit->m_next;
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
            // The original expiration path uses the currently selected pool.
            ExpireUnits(deltaTime);
            if (m_unitCount == 0) {
                m_flags &= ~ELEMENT_ACTIVE;
            }
        }
    } else {
        EmitUnits(deltaTime);
        ExpireUnits(deltaTime);
    }
}

} // namespace System
} // namespace Effect
