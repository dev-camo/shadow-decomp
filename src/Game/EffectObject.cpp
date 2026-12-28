/* EffectObject methods; original filename unknown. */
#include "Game/EffectObject.h"
#include "Game/EffectCommandExec.h"
#include "Game/UnkEffectFileData.h"
#include "Game/EffectPool.h"

namespace Effect {
namespace System {

EffectObject::EffectObject(UnkEffectElementData4 *definition, EffectLaunchInfo *info,
                           EffectManager *manager)
    : EffectElement(definition, info, manager), m_commandFlags(0), m_definitionFlags(0),
      m_command(0), m_commandHead(0), m_commandTail(0), m_pool(0) {
    m_size -= sizeof(EffectElement);
    m_size += sizeof(EffectObject);
    if (!(m_flags & ELEMENT_ACTIVE)) {
        return;
    }
    m_definitionFlags = definition->flags;
    m_pool = new EffectPool(sizeof(EffCmdVector3Exec), definition->commandCount);
    if (m_pool == 0 || (definition->commandCount != 0 &&
                        m_pool->m_blockStride * (m_pool->m_usedCount + m_pool->m_freeCount) == 0)) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    m_size +=
        m_pool->m_blockStride * (m_pool->m_usedCount + m_pool->m_freeCount) + sizeof(EffectPool);
    m_color[0] = (definition->color[0] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[1] = (definition->color[1] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_color[2] = (definition->color[2] & 0xFF) << MATERIAL_FRACTION_BITS;
    m_alpha = (definition->alpha & 0xFF) << MATERIAL_FRACTION_BITS;
    m_command = definition->command;
}

EffectObject::~EffectObject() {
    EffectCommandExec *command = m_commandHead;
    EffectSystem::GetInstance()->SetPool(m_pool);
    while (command != 0) {
        EffectCommandExec *next = command->m_next;
        delete command;
        command = next;
    }
    if (m_pool != 0) {
        delete m_pool;
    }
}

void EffectObject::ParseCommands() {
    while (m_command != 0) {
        if (m_commandTail != 0 && dynamic_cast<EffCmdWaitExec *>(m_commandTail) != 0) {
            return;
        }
        EffectCommandExec *command;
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
        case COMMAND_WAIT:
            command = new EffCmdWaitExec(m_command, &m_commandFlags, m_commandTail);
            stride = sizeof(EffectWaitData);
            break;
        case COMMAND_LOOP_START:
            command = new EffCmdLoopStartExec(m_command, &m_commandFlags);
            stride = sizeof(EffectLoopStartData);
            ++m_loopDepth;
            if (m_stoppedLoopDepth != 0 || (m_flags & ELEMENT_STOP_REQUESTED)) {
                ++m_stoppedLoopDepth;
            }
            break;
        case COMMAND_LOOP_END: {
            const EffectCommandData *restart = 0;
            if (m_stoppedLoopDepth != 0 || (m_flags & ELEMENT_STOP_REQUESTED)) {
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
                --m_loopDepth;
                stride = sizeof(EffectCommandData);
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

void EffectObject::Update(float deltaTime) {
    if (!(m_flags & ELEMENT_ACTIVE)) {
        return;
    }
    if (m_flags & ELEMENT_PAUSED) {
        return;
    }
    if ((m_flags & ELEMENT_STOP_REQUESTED) &&
        (!(m_definitionFlags & EFFECT_DEF_FINISH_COMMANDS) || m_commandHead == 0)) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    const UnkEffectElementData4 *definition =
        static_cast<const UnkEffectElementData4 *>(m_definition);
    if (m_flags & ELEMENT_UPDATED) {
        m_elapsed += deltaTime;
    }
    if (!(m_definitionFlags & EFFECT_DEF_INFINITE_DURATION) &&
        m_elapsed > 0.0001f + definition->duration) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    EffectSystem::GetInstance()->SetPool(m_pool);
    ParseCommands();
    if (!(m_commandFlags & COMMAND_STOP_REQUESTED)) {
        EffectCommandExec *next;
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
                next = command->m_next;
                delete command;
                command = next;
            } else {
                command = command->m_next;
            }
        }
    }
    if (m_commandFlags & COMMAND_STOP_REQUESTED) {
        m_flags &= ~ELEMENT_ACTIVE;
    } else {
        UpdateTransform(deltaTime);
    }
}

} // namespace System
} // namespace Effect
