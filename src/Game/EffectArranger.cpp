/* EffectArranger routines; original filename unknown. */
#include "Game/EffectArranger.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectFileData.h"
#include "Game/EffectPool.h"

namespace Effect {
namespace System {

/* Inferred predicate: whether a command list still contains a launch. */
static inline bool HasLaunchCommand(EffectCommandExec *command) {
    for (; command != 0; command = command->m_next) {
        if (command->m_command->type == COMMAND_LAUNCH ||
            command->m_command->type == COMMAND_TIMED_LAUNCH) {
            return true;
        }
    }
    return false;
}

EffectArranger::EffectArranger(EffectArrangerDefinition *definition, EffectLaunchInfo *info,
                               EffectManager *manager)
    : EffectElement(definition, info, manager), m_commandFlags(0), m_definitionFlags(0),
      m_launchInfo(0), m_command(0), m_commandHead(0), m_commandTail(0), m_commandPool(0),
      m_launchPool(0) {
    m_size -= sizeof(EffectElement);
    m_size += sizeof(EffectArranger);
    if ((m_flags & ELEMENT_ACTIVE) == 0) {
        return;
    }
    m_definitionFlags = definition->flags;
    m_commandPool = new EffectPool(0x30, definition->commandCount);
    if (m_commandPool == 0 ||
        (definition->commandCount != 0 &&
         m_commandPool->m_blockStride * (m_commandPool->m_usedCount + m_commandPool->m_freeCount) ==
             0)) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    m_size +=
        m_commandPool->m_blockStride * (m_commandPool->m_usedCount + m_commandPool->m_freeCount) +
        sizeof(EffectPool);
    m_launchPool = new EffectPool(0x80, definition->launchCount);
    if (m_launchPool == 0 ||
        (definition->launchCount != 0 &&
         m_launchPool->m_blockStride * (m_launchPool->m_usedCount + m_launchPool->m_freeCount) ==
             0)) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    /* The original accounts for the command pool again here. */
    m_size +=
        m_commandPool->m_blockStride * (m_commandPool->m_usedCount + m_commandPool->m_freeCount) +
        sizeof(EffectPool);
    m_command = definition->command;
}

EffectArranger::~EffectArranger() {
    EffectCommandExec *command = m_commandHead;
    while (command != 0) {
        EffectCommandExec *next = command->m_next;
        /* The original returns only type 0x11 to the launch pool; timed launches (0x12)
         * are released through the command pool. */
        if (command->m_command->type == COMMAND_LAUNCH) {
            EffectSystem::GetInstance()->SetPool(m_launchPool);
        } else {
            EffectSystem::GetInstance()->SetPool(m_commandPool);
        }
        delete command;
        command = next;
    }
    if (m_commandPool != 0) {
        delete m_commandPool;
    }
    if (m_launchPool != 0) {
        delete m_launchPool;
    }
}

void EffectArranger::ParseCommands() {
    EffectSystem::GetInstance()->SetPool(m_commandPool);
    while (m_command != 0) {
        if (m_commandTail != 0 && dynamic_cast<EffCmdWaitExec *>(m_commandTail) != 0) {
            return;
        }
        EffectCommandExec *command = 0;
        unsigned int stride;
        switch (m_command->type) {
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
        case COMMAND_LAUNCH:
            if ((m_flags & ELEMENT_STOP_REQUESTED) == 0 ||
                (m_definitionFlags & EFFECT_DEF_FINISH_COMMANDS) != 0) {
                EffectSystem::GetInstance()->SetPool(m_launchPool);
                command =
                    new EffCmdLaunchExec(m_command, &m_commandFlags, m_manager, m_launchInfo, this);
                EffectSystem::GetInstance()->SetPool(m_commandPool);
            }
            stride = sizeof(EffectLaunchData);
            break;
        case COMMAND_TIMED_LAUNCH:
            if ((m_flags & ELEMENT_STOP_REQUESTED) == 0 ||
                (m_definitionFlags & EFFECT_DEF_FINISH_COMMANDS) != 0) {
                EffectSystem::GetInstance()->SetPool(m_launchPool);
                command =
                    new EffCmdLaunchExec(m_command, &m_commandFlags, m_manager, m_launchInfo, this);
                EffectSystem::GetInstance()->SetPool(m_commandPool);
            }
            stride = sizeof(EffectTimedLaunchData);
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

void EffectArranger::Update(float deltaTime) {
    if ((m_flags & ELEMENT_ACTIVE) == 0) {
        return;
    }
    if ((m_flags & ELEMENT_PAUSED) != 0) {
        EffectSystem::GetInstance()->SetPool(m_launchPool);
        EffectCommandExec *next;
        EffectCommandExec *command = m_commandHead;
        while (command != 0) {
            if (command->m_command->type != COMMAND_LAUNCH &&
                command->m_command->type != COMMAND_TIMED_LAUNCH) {
                command = command->m_next;
                continue;
            }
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
        return;
    }
    const EffectArrangerDefinition *definition =
        static_cast<const EffectArrangerDefinition *>(m_definition);
    if ((m_flags & ELEMENT_UPDATED) != 0) {
        m_elapsed += deltaTime;
    }
    if ((m_definitionFlags & EFFECT_DEF_INFINITE_DURATION) == 0 &&
        m_elapsed > 0.0001f + definition->duration) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    ParseCommands();
    if ((m_commandFlags & COMMAND_STOP_REQUESTED) == 0) {
        EffectSystem::GetInstance()->SetPool(m_commandPool);
        EffectCommandExec *next;
        EffectCommandExec *command = m_commandHead;
        while (command != 0) {
            if (command->m_command->type == COMMAND_LAUNCH ||
                command->m_command->type == COMMAND_TIMED_LAUNCH) {
                command = command->m_next;
                continue;
            }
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
    if ((m_commandFlags & COMMAND_STOP_REQUESTED) != 0) {
        m_flags &= ~ELEMENT_ACTIVE;
        return;
    }
    UpdateTransform(deltaTime);
    EffectSystem::GetInstance()->SetPool(m_launchPool);
    EffectCommandExec *next;
    EffectCommandExec *command = m_commandHead;
    while (command != 0) {
        if (command->m_command->type != COMMAND_LAUNCH &&
            command->m_command->type != COMMAND_TIMED_LAUNCH) {
            command = command->m_next;
            continue;
        }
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
    if ((m_flags & ELEMENT_STOP_REQUESTED) != 0) {
        bool hasLaunchCommand = HasLaunchCommand(m_commandHead);
        if (!hasLaunchCommand &&
            ((m_definitionFlags & EFFECT_DEF_FINISH_COMMANDS) == 0 || m_commandHead == 0)) {
            m_flags &= ~ELEMENT_ACTIVE;
        }
    }
}

} // namespace System
} // namespace Effect
