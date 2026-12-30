/* EffectArranger routines; original filename unknown. */
#include "Game/EffectArranger.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectFileData.h"
#include "Game/EffectPool.h"

namespace Effect {
namespace System {

EffectArranger::EffectArranger(EffectElementDefinition *definition, EffectLaunchInfo *info,
                               EffectManager *manager)
    : EffectElement(definition, info, manager), m_commandFlags(0), m_definitionFlags(0),
      m_launchInfo(0), m_command(0), m_commandHead(0), m_commandTail(0), m_commandPool(0),
      m_launchPool(0) {
    m_size -= sizeof(EffectElement);
    m_size += sizeof(EffectArranger);
    if (!IsActive()) {
        return;
    }
    const EffectArrangerDefinition *data =
        static_cast<const EffectArrangerDefinition *>(definition);
    m_definitionFlags = data->flags;
    m_commandPool = new EffectPool(0x30, data->commandCount);
    if (m_commandPool == 0 || (data->commandCount != 0 && m_commandPool->GetBufferSize() == 0)) {
        Deactivate();
        return;
    }
    m_size += m_commandPool->GetTotalSize();
    m_launchPool = new EffectPool(0x80, data->launchCount);
    if (m_launchPool == 0 || (data->launchCount != 0 && m_launchPool->GetBufferSize() == 0)) {
        Deactivate();
        return;
    }
    /* The original accounts for the command pool again here. */
    m_size += m_commandPool->GetTotalSize();
    m_command = data->command;
}

EffectArranger::~EffectArranger() {
    EffectCommandExec *command = m_commandHead;
    while (command != 0) {
        EffectCommandExec *next = command->m_next;
        //! @bug ParseCommands allocates both COMMAND_LAUNCH and COMMAND_TIMED_LAUNCH from
        //! m_launchPool and UpdateLaunchCommands releases both through m_launchPool, but the
        //! original destructor only selects m_launchPool for COMMAND_LAUNCH, putting live
        //! COMMAND_TIMED_LAUNCH executors on m_commandPool's free list and potentially leaving
        //! m_commandPool->m_usedCount negative while m_launchPool->m_usedCount stays positive.
        //! Shipped SSHADOWEFFECT.EFD arrangers (CSshoot, CSshootMAX, ChaosSpearMAX, CSHit,
        //! CSHitMAX) use COMMAND_TIMED_LAUNCH. Builds without SHADOW_MATCHING select m_launchPool
        //! for both launch command types.
#ifdef SHADOW_MATCHING
        if (command->m_command->type == COMMAND_LAUNCH) {
#else
        if (command->m_command->type == COMMAND_LAUNCH ||
            command->m_command->type == COMMAND_TIMED_LAUNCH) {
#endif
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

void EffectArranger::UpdateCommands(float deltaTime) {
    EffectSystem::GetInstance()->SetPool(m_commandPool);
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
            EffectCommandExec *next = command->m_next;
            delete command;
            command = next;
        } else {
            command = command->m_next;
        }
    }
}

void EffectArranger::UpdateLaunchCommands(float deltaTime) {
    EffectSystem::GetInstance()->SetPool(m_launchPool);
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
            EffectCommandExec *next = command->m_next;
            delete command;
            command = next;
        } else {
            command = command->m_next;
        }
    }
}

void EffectArranger::ParseCommands() {
    EffectSystem::GetInstance()->SetPool(m_commandPool);
    while (m_command != 0) {
        if (m_commandTail != 0 && dynamic_cast<EffCmdWaitExec *>(m_commandTail) != 0) {
            return;
        }
        EffectCommandExec *command = 0;
        unsigned int stride = 0;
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
        case COMMAND_LAUNCH:
            if (!IsStopRequested() || (m_definitionFlags & EFFECT_DEF_FINISH_COMMANDS) != 0) {
                EffectSystem::GetInstance()->SetPool(m_launchPool);
                command =
                    new EffCmdLaunchExec(m_command, &m_commandFlags, m_manager, m_launchInfo, this);
                EffectSystem::GetInstance()->SetPool(m_commandPool);
            }
            stride = sizeof(EffectLaunchData);
            break;
        case COMMAND_TIMED_LAUNCH:
            if (!IsStopRequested() || (m_definitionFlags & EFFECT_DEF_FINISH_COMMANDS) != 0) {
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

bool EffectArranger::HasLaunchCommand() const {
    EffectCommandExec *command = m_commandHead;
    while (command != 0) {
        if (command->m_command->type == COMMAND_LAUNCH ||
            command->m_command->type == COMMAND_TIMED_LAUNCH) {
            return true;
        }
        command = command->m_next;
    }
    return false;
}

void EffectArranger::Update(float deltaTime) {
    if (!IsActive()) {
        return;
    }
    if (IsPaused()) {
        UpdateLaunchCommands(deltaTime);
        return;
    }
    const EffectArrangerDefinition *definition =
        static_cast<const EffectArrangerDefinition *>(m_definition);
    if ((m_flags & ELEMENT_UPDATED) != 0) {
        m_elapsed += deltaTime;
    }
    if ((m_definitionFlags & EFFECT_DEF_INFINITE_DURATION) == 0 &&
        m_elapsed > 0.0001f + definition->duration) {
        Deactivate();
        return;
    }
    ParseCommands();
    if ((m_commandFlags & COMMAND_STOP_REQUESTED) == 0) {
        UpdateCommands(deltaTime);
    }
    if ((m_commandFlags & COMMAND_STOP_REQUESTED) != 0) {
        Deactivate();
        return;
    }
    UpdateTransform(deltaTime);
    UpdateLaunchCommands(deltaTime);
    if (IsStopRequested()) {
        if (!HasLaunchCommand() &&
            ((m_definitionFlags & EFFECT_DEF_FINISH_COMMANDS) == 0 || m_commandHead == 0)) {
            Deactivate();
        }
    }
}

} // namespace System
} // namespace Effect
