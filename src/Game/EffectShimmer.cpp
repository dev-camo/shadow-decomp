/* EffectShimmer methods; original filename unknown. */
#include "Game/EffectShimmer.h"
#include "Game/EffectCommandExec.h"
#include "Game/EffectFileData.h"
#include "Game/EffectPool.h"

namespace Effect {
namespace System {

/* Accessed payload prefixes; type and member names are inferred from EffectShimmer and
 * EffectShimmerRW3, and complete serialized extents are unknown. */
struct EffectShimmerWaveParam : EffectShimmerParam {
    /* 0x04 */ int divisions[2];
    /* 0x0C */ float dimensions[2];
    /* 0x14 */ Vector2 amplitude;
    /* 0x1C */ Vector2 cycle;
    /* 0x24 */ Vector2 waveLength;
};
CHECK_SIZEOF(EffectShimmerWaveParam, 0x2C);

struct EffectShimmerRadialParam : EffectShimmerParam {
    /* 0x04 */ int divisions[2];
    /* 0x0C */ unsigned char repetitions;
    /* 0x10 */ float dimensions[2];
    /* 0x18 */ float amplitude;
    /* 0x1C */ float cycle;
    /* 0x20 */ float waveLength;
};
CHECK_SIZEOF(EffectShimmerRadialParam, 0x24);

/* Class identities and inheritance are recorded in the original RTTI. */
class EffCmd2DAmplitudeExec : public EffCmdVector2Exec {
  public:
    EffCmd2DAmplitudeExec(const EffectCommandData *command, unsigned int *flags, Vector3 *target)
        : EffCmdVector2Exec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmd2DAmplitudeExec, 0x30);

class EffCmd2DCycleExec : public EffCmdVector2Exec {
  public:
    EffCmd2DCycleExec(const EffectCommandData *command, unsigned int *flags, Vector3 *target)
        : EffCmdVector2Exec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmd2DCycleExec, 0x30);

class EffCmd2DWaveLengthExec : public EffCmdVector2Exec {
  public:
    EffCmd2DWaveLengthExec(const EffectCommandData *command, unsigned int *flags, Vector3 *target)
        : EffCmdVector2Exec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmd2DWaveLengthExec, 0x30);

class EffCmdAmplitudeExec : public EffCmdSingleExec {
  public:
    EffCmdAmplitudeExec(const EffectCommandData *command, unsigned int *flags, float *target)
        : EffCmdSingleExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmdAmplitudeExec, 0x28);

class EffCmdCycleExec : public EffCmdSingleExec {
  public:
    EffCmdCycleExec(const EffectCommandData *command, unsigned int *flags, float *target)
        : EffCmdSingleExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmdCycleExec, 0x28);

class EffCmdWaveLengthExec : public EffCmdSingleExec {
  public:
    EffCmdWaveLengthExec(const EffectCommandData *command, unsigned int *flags, float *target)
        : EffCmdSingleExec(command, flags, target) {}
};
CHECK_SIZEOF(EffCmdWaveLengthExec, 0x28);

EffectShimmer::EffectShimmer(EffectElementDefinition *definition, EffectLaunchInfo *info,
                             EffectManager *manager)
    : EffectElement(definition, info, manager), m_commandFlags(0), m_definitionFlags(0),
      m_command(0), m_commandHead(0), m_commandTail(0), m_commandPool(0) {
    m_size -= sizeof(EffectElement);
    m_size += sizeof(EffectShimmer);
    if (!IsActive()) {
        return;
    }
    const EffectShimmerDefinition *data = static_cast<const EffectShimmerDefinition *>(definition);
    m_parameters = data->parameters;
    m_definitionFlags = data->flags;
    m_duration = data->duration;
    m_commandPool = new EffectPool(0x30, data->commandCount);
    if (m_commandPool == 0 || (data->commandCount != 0 && m_commandPool->GetBufferSize() == 0)) {
        Deactivate();
        return;
    }
    m_size += m_commandPool->GetTotalSize();
    m_command = data->command;
    //! @bug The original initializes only the components used by the shimmer mode (.x and .y for
    //! EFFECT_SHIMMER_WAVE, .x for EFFECT_SHIMMER_RADIAL), leaving the rest uninitialized even
    //! though 2D shimmer commands (EffCmdVector2Exec) read all three components of their target.
#ifndef SHADOW_MATCHING
    m_amplitude.Set(0.0f, 0.0f, 0.0f);
    m_cycle.Set(0.0f, 0.0f, 0.0f);
    m_waveLength.Set(0.0f, 0.0f, 0.0f);
#endif
    switch (data->parameters->type) {
    case EFFECT_SHIMMER_WAVE: {
        EffectShimmerWaveParam *wave = static_cast<EffectShimmerWaveParam *>(data->parameters);
        m_divisions[0] = wave->divisions[0];
        m_divisions[1] = wave->divisions[1];
        m_dimensions[0] = wave->dimensions[0];
        m_dimensions[1] = wave->dimensions[1];
        m_amplitude.x = wave->amplitude.x;
        m_amplitude.y = wave->amplitude.y;
        m_cycle.x = wave->cycle.x;
        m_cycle.y = wave->cycle.y;
        m_waveLength.x = wave->waveLength.x;
        m_waveLength.y = wave->waveLength.y;
        break;
    }
    case EFFECT_SHIMMER_RADIAL: {
        EffectShimmerRadialParam *radial =
            static_cast<EffectShimmerRadialParam *>(data->parameters);
        m_divisions[0] = radial->divisions[0];
        m_divisions[1] = radial->divisions[1];
        m_dimensions[0] = radial->dimensions[0];
        m_dimensions[1] = radial->dimensions[1];
        m_amplitude.x = radial->amplitude;
        m_cycle.x = radial->cycle;
        m_waveLength.x = radial->waveLength;
        m_repetitions = radial->repetitions;
        break;
    }
    }
    m_alpha = (data->alpha & 0xFF) << MATERIAL_FRACTION_BITS;
    for (int i = 0; i < 2; ++i) {
        if (m_divisions[i] < 1) {
            m_divisions[i] = 1;
        }
    }
}

EffectShimmer::~EffectShimmer() {
    EffectCommandExec *command = m_commandHead;
    EffectSystem::GetInstance()->SetPool(m_commandPool);
    while (command != 0) {
        EffectCommandExec *next = command->m_next;
        delete command;
        command = next;
    }
    if (m_commandPool != 0) {
        delete m_commandPool;
    }
}

void EffectShimmer::UpdateCommands(float deltaTime) {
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

void EffectShimmer::ParseCommands() {
    while (m_command != 0) {
        if (m_commandTail != 0 && dynamic_cast<EffCmdWaitExec *>(m_commandTail) != 0) {
            return;
        }
        EffectCommandExec *command = 0;
        unsigned int stride = 0;
        switch (m_command->type) {
        case COMMAND_MAT_ALPHA:
            command = new EffCmdMatAlphaExec(m_command, &m_commandFlags, &m_alpha);
            stride = COMMAND_MAT_ALPHA_STRIDE;
            break;
        case COMMAND_2D_AMPLITUDE:
            command = new EffCmd2DAmplitudeExec(m_command, &m_commandFlags, &m_amplitude);
            stride = sizeof(EffectVector2Data);
            break;
        case COMMAND_2D_CYCLE:
            command = new EffCmd2DCycleExec(m_command, &m_commandFlags, &m_cycle);
            stride = sizeof(EffectVector2Data);
            break;
        case COMMAND_2D_WAVE_LENGTH:
            command = new EffCmd2DWaveLengthExec(m_command, &m_commandFlags, &m_waveLength);
            stride = sizeof(EffectVector2Data);
            break;
        case COMMAND_AMPLITUDE:
            command = new EffCmdAmplitudeExec(m_command, &m_commandFlags, &m_amplitude.x);
            stride = sizeof(EffectSingleData);
            break;
        case COMMAND_CYCLE:
            command = new EffCmdCycleExec(m_command, &m_commandFlags, &m_cycle.x);
            stride = sizeof(EffectSingleData);
            break;
        case COMMAND_WAVE_LENGTH:
            command = new EffCmdWaveLengthExec(m_command, &m_commandFlags, &m_waveLength.x);
            stride = sizeof(EffectSingleData);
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

void EffectShimmer::Update(float deltaTime) {
    if (!IsActive()) {
        return;
    }
    if (IsPaused()) {
        return;
    }
    if (IsStopRequested() &&
        ((m_definitionFlags & EFFECT_DEF_FINISH_COMMANDS) == 0 || m_commandHead == 0)) {
        Deactivate();
        return;
    }
    if ((m_flags & ELEMENT_UPDATED) != 0) {
        m_elapsed += deltaTime;
    }
    if ((m_definitionFlags & EFFECT_DEF_INFINITE_DURATION) == 0 &&
        m_elapsed > m_duration + 0.0001f) {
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
}

} // namespace System
} // namespace Effect
