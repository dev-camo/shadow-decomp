/* The commands of the effect system. The name of the file is that of their base class (inferred).
 * Except for EffCmdLaunchExec's, the commands' destructors are implicit. The compiler emits them in
 * two places: that of EffCmdRequestStopExec, the last class with functions in this file, before all
 * other functions (USA (GUPE8P) 0x80422070) and the others after them. */
#include "Game/Effect/EffectCommandExec.h"
#include "Game/Effect/EffectElement.h"
#include "Game/Effect/EffectSystem.h"
#include "Game/Effect/EffectManager.h"
#include "Game/Effect/EffectArranger.h"
#include "Game/Effect/EffectFileData.h"
/* Matching workaround: <cmath> is included as in EffectRayRW3.cpp. The constructors of the vector,
 * scale and color commands address each of their .rodata constants separately. */
#include <cmath>

namespace Effect {
namespace System {

EffCmdSingleExec::EffCmdSingleExec(const EffectCommandData *command, unsigned int *flags,
                                   float *target)
    : EffectCommandExec(command), m_flags(flags), m_target(target), m_elapsed(0.0f) {
    const EffectSingleData *data = static_cast<const EffectSingleData *>(m_command);
    m_rate = data->range * EffectSystem::GetInstance()->Random() + data->value;
    m_duration = data->duration;
    if (data->durationRange != 0) {
        m_duration += data->durationRange * EffectSystem::GetInstance()->Random();
    }
    if (m_duration < 0.0001f) {
        if (data->relative != 0) {
            *m_target += m_rate;
        } else {
            *m_target = m_rate;
        }
        m_target = 0;
    } else {
        if (data->relative == 0) {
            m_rate -= *target;
        }
        m_rate /= m_duration;
        m_duration += 0.0001f;
    }
}

bool EffCmdSingleExec::Update(float deltaTime) {
    if (!m_target) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    if (!m_started) {
        m_started = true;
        return true;
    }
    m_elapsed += deltaTime;
    if (m_elapsed > m_duration) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    *m_target += m_rate * deltaTime;
    return true;
}

EffCmdVector2Exec::EffCmdVector2Exec(const EffectCommandData *command, unsigned int *flags,
                                     Vector3 *target)
    : EffectCommandExec(command), m_flags(flags), m_target(target), m_elapsed(0.0f) {
    const EffectVector2Data *data = static_cast<const EffectVector2Data *>(m_command);
    if (data->sharedRandom != 0) {
        float random = EffectSystem::GetInstance()->Random();
        m_rate.x = data->range.x * random + data->value.x;
        m_rate.y = data->range.y * random + data->value.y;
    } else {
        m_rate.x = data->range.x * EffectSystem::GetInstance()->Random() + data->value.x;
        m_rate.y = data->range.y * EffectSystem::GetInstance()->Random() + data->value.y;
    }
    //! @bug The original leaves m_rate.z uninitialized even though the Vector3 operations below
    //! and in Update read and write all three components.
#ifndef SHADOW_MATCHING
    // Preserve m_target->z across immediate and timed, relative and absolute updates.
    m_rate.z = (data->relative != 0) ? 0.0f : m_target->z;
#endif
    m_duration = data->duration;
    if (data->durationRange != 0) {
        m_duration += data->durationRange * EffectSystem::GetInstance()->Random();
    }
    if (m_duration < 0.0001f) {
        if (data->relative != 0) {
            *m_target += m_rate;
        } else {
            *m_target = m_rate;
        }
        m_target = 0;
    } else {
        if (data->relative == 0) {
            m_rate -= *m_target;
        }
        float inverseDuration = 1.0f / m_duration;
        m_rate *= inverseDuration;
        m_duration += 0.0001f;
    }
}

bool EffCmdVector2Exec::Update(float deltaTime) {
    if (!m_target) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    if (!m_started) {
        m_started = true;
        return true;
    }
    m_elapsed += deltaTime;
    if (m_elapsed > m_duration) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    *m_target += m_rate * deltaTime;
    return true;
}

EffCmdVector3Exec::EffCmdVector3Exec(const EffectCommandData *command, unsigned int *flags,
                                     Vector3 *target)
    : EffectCommandExec(command), m_flags(flags), m_target(target), m_elapsed(0.0f) {
    const EffectVector3Data *data = static_cast<const EffectVector3Data *>(m_command);
    if (data->sharedRandom != 0) {
        float random = EffectSystem::GetInstance()->Random();
        m_rate.x = data->range.x * random + data->value.x;
        m_rate.y = data->range.y * random + data->value.y;
        m_rate.z = data->range.z * random + data->value.z;
    } else {
        m_rate.x = data->range.x * EffectSystem::GetInstance()->Random() + data->value.x;
        m_rate.y = data->range.y * EffectSystem::GetInstance()->Random() + data->value.y;
        m_rate.z = data->range.z * EffectSystem::GetInstance()->Random() + data->value.z;
    }
    m_duration = data->duration;
    if (data->durationRange != 0) {
        m_duration += data->durationRange * EffectSystem::GetInstance()->Random();
    }
    if (m_duration < 0.0001f) {
        if (data->relative != 0) {
            *m_target += m_rate;
        } else {
            *m_target = m_rate;
        }
        m_target = 0;
    } else {
        if (data->relative == 0) {
            m_rate -= *m_target;
        }
        float inverseDuration = 1.0f / m_duration;
        m_rate *= inverseDuration;
        m_duration += 0.0001f;
    }
}

bool EffCmdVector3Exec::Update(float deltaTime) {
    if (!m_target) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    if (!m_started) {
        m_started = true;
        return true;
    }
    m_elapsed += deltaTime;
    if (m_elapsed > m_duration) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    *m_target += m_rate * deltaTime;
    return true;
}

EffCmdPtnAnimExec::EffCmdPtnAnimExec(const EffectCommandData *command, unsigned int *flags,
                                     Vector3 *lower, Vector3 *upper)
    : EffectCommandExec(command), m_flags(flags), m_lower(lower), m_upper(upper), m_current(0),
      m_elapsed(0.0f) {
    const EffectPtnAnimData *data = static_cast<const EffectPtnAnimData *>(m_command);
    switch (data->mode) {
    case PTN_ANIM_2X2:
        m_divisions = 2;
        break;
    case PTN_ANIM_4X4:
        m_divisions = 4;
        break;
    case PTN_ANIM_8X8:
        m_divisions = 8;
        break;
    default:
        /* The original still computes the rectangle with this zero divisor. */
        m_divisions = 0;
        break;
    }
    m_current = m_start = data->start;
    if (data->startRange != 0) {
        m_current +=
            static_cast<unsigned char>(data->startRange * EffectSystem::GetInstance()->Random());
    }
    m_end = data->end;
    m_interval = data->interval;
    if (data->intervalRange != 0) {
        m_interval += data->intervalRange * EffectSystem::GetInstance()->Random();
    }
    unsigned char column = m_current % m_divisions;
    unsigned char row = m_current / m_divisions;
    float cellSize = 1.0f / m_divisions;
    m_lower->x = column * cellSize;
    m_lower->y = row * cellSize;
    m_upper->x = (column + 1) * cellSize;
    m_upper->y = (row + 1) * cellSize;
    /* The encoded interval disables updates even if its random range was nonzero. */
    if (data->interval == 0) {
        m_divisions = 0;
    }
}

bool EffCmdPtnAnimExec::Update(float deltaTime) {
    if (m_divisions == 0) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    if (!m_started) {
        m_started = true;
        return true;
    }
    m_elapsed += deltaTime;
    float threshold = m_interval + 0.0001f;
    if (m_elapsed < threshold) {
        return true;
    }
    const EffectPtnAnimData *data = static_cast<const EffectPtnAnimData *>(m_command);
    if (data->loop != 0) {
        do {
            m_elapsed -= m_interval;
            if (m_current++ == m_end) {
                m_current = m_start;
            }
        } while (m_elapsed > threshold);
    } else {
        do {
            m_elapsed -= m_interval;
        } while (m_current++ != m_end && m_elapsed > threshold);
        /* The postincrement above can wrap at 255 before this completion test. */
        if (m_current > m_end) {
            if (m_command->stop != 0) {
                *m_flags |= COMMAND_STOP_REQUESTED;
            }
            return false;
        }
    }
    unsigned char column = m_current % m_divisions;
    unsigned char row = m_current / m_divisions;
    float cellSize = 1.0f / m_divisions;
    m_lower->x = column * cellSize;
    m_lower->y = row * cellSize;
    m_upper->x = (column + 1) * cellSize;
    m_upper->y = (row + 1) * cellSize;
    return true;
}

EffCmdGlareSWExec::EffCmdGlareSWExec(const EffectCommandData *command, unsigned int *flags)
    : EffectCommandExec(command), m_flags(flags) {
    const EffectGlareSWData *data = static_cast<const EffectGlareSWData *>(m_command);
    *m_flags |= COMMAND_GLARE_CHANGED;
    if (data->enabled != 0) {
        *m_flags |= COMMAND_GLARE_ENABLED;
    } else {
        *m_flags &= ~COMMAND_GLARE_ENABLED;
    }
}

bool EffCmdGlareSWExec::Update(float) {
    if (m_command->stop != 0) {
        *m_flags |= COMMAND_STOP_REQUESTED;
    }
    return false;
}

EffCmd3DSclExec::EffCmd3DSclExec(const EffectCommandData *command, unsigned int *flags,
                                 Vector3 *target)
    : EffectCommandExec(command), m_flags(flags), m_target(target), m_elapsed(0.0f) {
    const EffectVector3Data *data = static_cast<const EffectVector3Data *>(m_command);
    if (data->sharedRandom != 0) {
        float random = EffectSystem::GetInstance()->Random();
        m_rate.x = data->range.x * random + data->value.x;
        m_rate.y = data->range.y * random + data->value.y;
        m_rate.z = data->range.z * random + data->value.z;
    } else {
        m_rate.x = data->range.x * EffectSystem::GetInstance()->Random() + data->value.x;
        m_rate.y = data->range.y * EffectSystem::GetInstance()->Random() + data->value.y;
        m_rate.z = data->range.z * EffectSystem::GetInstance()->Random() + data->value.z;
    }
    m_duration = data->duration;
    if (data->durationRange != 0) {
        m_duration += data->durationRange * EffectSystem::GetInstance()->Random();
    }
    if (m_duration < 0.0001f) {
        if (data->relative != 0) {
            m_target->x *= m_rate.x;
            m_target->y *= m_rate.y;
            m_target->z *= m_rate.z;
        } else {
            *m_target = m_rate;
        }
        m_target = 0;
    } else {
        if (data->relative != 0) {
            m_rate.x *= m_target->x;
            m_rate.y *= m_target->y;
            m_rate.z *= m_target->z;
        }
        m_rate -= *target;
        float inverseDuration = 1.0f / m_duration;
        m_rate *= inverseDuration;
        m_duration += 0.0001f;
    }
}

bool EffCmd3DSclExec::Update(float deltaTime) {
    if (!m_target) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    if (!m_started) {
        m_started = true;
        return true;
    }
    m_elapsed += deltaTime;
    if (m_elapsed > m_duration) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    *m_target += m_rate * deltaTime;
    return true;
}

EffCmd2DSclExec::EffCmd2DSclExec(const EffectCommandData *command, unsigned int *flags,
                                 Vector3 *target)
    : EffectCommandExec(command), m_flags(flags), m_target(target), m_elapsed(0.0f) {
    const EffectVector2Data *data = static_cast<const EffectVector2Data *>(m_command);
    if (data->sharedRandom != 0) {
        float random = EffectSystem::GetInstance()->Random();
        m_rate.x = data->range.x * random + data->value.x;
        m_rate.y = data->range.y * random + data->value.y;
    } else {
        m_rate.x = data->range.x * EffectSystem::GetInstance()->Random() + data->value.x;
        m_rate.y = data->range.y * EffectSystem::GetInstance()->Random() + data->value.y;
    }
    //! @bug The original leaves m_rate.z uninitialized even though the Vector3 operations below
    //! and in Update read and write all three components.
#ifndef SHADOW_MATCHING
    // Preserve m_target->z across immediate and timed, relative and absolute updates.
    m_rate.z = m_target->z;
#endif
    m_duration = data->duration;
    if (data->durationRange != 0) {
        m_duration += data->durationRange * EffectSystem::GetInstance()->Random();
    }
    if (m_duration < 0.0001f) {
        if (data->relative != 0) {
            m_target->x *= m_rate.x;
            m_target->y *= m_rate.y;
        } else {
            *m_target = m_rate;
        }
        m_target = 0;
    } else {
        if (data->relative != 0) {
            m_rate.x *= m_target->x;
            m_rate.y *= m_target->y;
        }
        m_rate -= *m_target;
        float inverseDuration = 1.0f / m_duration;
        m_rate *= inverseDuration;
        m_duration += 0.0001f;
    }
}

bool EffCmd2DSclExec::Update(float deltaTime) {
    if (!m_target) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    if (!m_started) {
        m_started = true;
        return true;
    }
    m_elapsed += deltaTime;
    if (m_elapsed > m_duration) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    *m_target += m_rate * deltaTime;
    return true;
}

EffCmdMatColorExec::EffCmdMatColorExec(const EffectCommandData *command, unsigned int *flags,
                                       int *target)
    : EffectCommandExec(command), m_flags(flags), m_target(target), m_elapsed(0.0f) {
    const EffectMatColorData *data = static_cast<const EffectMatColorData *>(m_command);
    if (data->sharedRandom != 0) {
        float random = EffectSystem::GetInstance()->Random();
        m_rate[0] = data->value[0];
        if (data->range[0] != 0) {
            m_rate[0] += static_cast<int>(data->range[0] * random);
        }
        m_rate[1] = data->value[1];
        if (data->range[1] != 0) {
            m_rate[1] += static_cast<int>(data->range[1] * random);
        }
        m_rate[2] = data->value[2];
        if (data->range[2] != 0) {
            m_rate[2] += static_cast<int>(data->range[2] * random);
        }
    } else {
        m_rate[0] = data->value[0];
        if (data->range[0] != 0) {
            m_rate[0] += static_cast<int>(data->range[0] * EffectSystem::GetInstance()->Random());
        }
        m_rate[1] = data->value[1];
        if (data->range[1] != 0) {
            m_rate[1] += static_cast<int>(data->range[1] * EffectSystem::GetInstance()->Random());
        }
        m_rate[2] = data->value[2];
        if (data->range[2] != 0) {
            m_rate[2] += static_cast<int>(data->range[2] * EffectSystem::GetInstance()->Random());
        }
    }
    m_duration = data->duration;
    if (data->durationRange != 0) {
        m_duration += data->durationRange * EffectSystem::GetInstance()->Random();
    }
    int i;
    if (data->relative != 0) {
        for (i = 0; i < 3; ++i) {
            m_rate[i] <<= MATERIAL_FRACTION_BITS;
            m_rate[i] += m_target[i];
            if (m_rate[i] > MATERIAL_CHANNEL_MAX) {
                m_rate[i] = MATERIAL_CHANNEL_MAX;
            } else if (m_rate[i] < MATERIAL_CHANNEL_CUTOFF) {
                m_rate[i] = 0;
            }
            m_rate[i] -= m_target[i];
        }
    } else {
        for (i = 0; i < 3; ++i) {
            m_rate[i] <<= MATERIAL_FRACTION_BITS;
            if (m_rate[i] > MATERIAL_CHANNEL_MAX) {
                m_rate[i] = MATERIAL_CHANNEL_MAX;
            } else if (m_rate[i] < MATERIAL_CHANNEL_CUTOFF) {
                m_rate[i] = 0;
            }
        }
    }
    /* Immediate commands write the computed relative deltas directly, too. */
    if (m_duration < 0.0001f) {
        for (int i = 0; i < 3; ++i) {
            m_target[i] = m_rate[i];
        }
        m_target = 0;
    } else {
        if (data->relative == 0) {
            for (int i = 0; i < 3; ++i) {
                m_rate[i] -= m_target[i];
            }
        }
        float inverseDuration = 1.0f / m_duration;
        for (int i = 0; i < 3; ++i) {
            m_rate[i] = static_cast<int>(m_rate[i] * inverseDuration);
        }
        m_duration += 0.0001f;
    }
}

bool EffCmdMatColorExec::Update(float deltaTime) {
    if (!m_target) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    if (!m_started) {
        m_started = true;
        return true;
    }
    m_elapsed += deltaTime;
    if (m_elapsed > m_duration) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    for (int i = 0; i < 3; ++i) {
        if (m_rate[i] != 0) {
            m_target[i] += static_cast<int>(m_rate[i] * deltaTime);
            if (m_target[i] > MATERIAL_CHANNEL_MAX) {
                m_target[i] = MATERIAL_CHANNEL_MAX;
                m_rate[i] = 0;
            } else if (m_target[i] < MATERIAL_CHANNEL_CUTOFF) {
                m_target[i] = 0;
                m_rate[i] = 0;
            }
        }
    }
    return true;
}

EffCmdMatAlphaExec::EffCmdMatAlphaExec(const EffectCommandData *command, unsigned int *flags,
                                       int *target)
    : EffectCommandExec(command), m_flags(flags), m_target(target), m_elapsed(0.0f) {
    const EffectMatAlphaData *data = static_cast<const EffectMatAlphaData *>(m_command);
    m_rate = data->value;
    m_rate += static_cast<int>(data->range * EffectSystem::GetInstance()->Random());
    /* A nonzero range takes a second sample in the original. */
    if (data->range != 0) {
        m_rate += static_cast<int>(data->range * EffectSystem::GetInstance()->Random());
    }
    m_duration = data->duration;
    if (data->durationRange != 0) {
        m_duration += data->durationRange * EffectSystem::GetInstance()->Random();
    }
    m_rate <<= MATERIAL_FRACTION_BITS;
    if (data->relative != 0) {
        m_rate += *m_target;
        if (m_rate > MATERIAL_CHANNEL_MAX) {
            m_rate = MATERIAL_CHANNEL_MAX;
        } else if (m_rate < MATERIAL_CHANNEL_CUTOFF) {
            m_rate = 0;
        }
        m_rate -= *m_target;
    } else {
        if (m_rate > MATERIAL_CHANNEL_MAX) {
            m_rate = MATERIAL_CHANNEL_MAX;
        } else if (m_rate < MATERIAL_CHANNEL_CUTOFF) {
            m_rate = 0;
        }
    }
    /* Immediate commands write the computed relative delta directly, too. */
    if (m_duration < 0.0001f) {
        *m_target = m_rate;
        m_target = 0;
    } else {
        if (data->relative == 0) {
            m_rate -= *m_target;
        }
        m_rate = static_cast<int>(m_rate / m_duration);
        m_duration += 0.0001f;
    }
}

bool EffCmdMatAlphaExec::Update(float deltaTime) {
    if (!m_target) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    if (!m_started) {
        m_started = true;
        return true;
    }
    m_elapsed += deltaTime;
    if (m_elapsed > m_duration) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    if (m_rate != 0) {
        *m_target += static_cast<int>(m_rate * deltaTime);
        if (*m_target > MATERIAL_CHANNEL_MAX) {
            *m_target = MATERIAL_CHANNEL_MAX;
            m_rate = 0;
        } else if (*m_target < MATERIAL_CHANNEL_CUTOFF) {
            /* Dropping the target reports termination on the next update. */
            m_target = 0;
            m_rate = 0;
        }
    }
    return true;
}

EffCmdWaitExec::EffCmdWaitExec(const EffectCommandData *command, unsigned int *flags,
                               EffectCommandExec *last)
    : EffectCommandExec(command), m_flags(flags), m_elapsed(0.0f) {
    const EffectWaitData *data = static_cast<const EffectWaitData *>(m_command);
    m_duration = data->duration;
    if (data->duration != 0) {
        m_duration += 0.0001f;
    }
    m_last = last;
}

bool EffCmdWaitExec::Update(float deltaTime) {
    if (m_duration < 0.0001f) {
        if (!m_last || m_last != m_prev) {
            if (m_command->stop != 0) {
                *m_flags |= COMMAND_STOP_REQUESTED;
            }
            return false;
        }
    } else {
        if (!m_started) {
            m_started = true;
            return true;
        }
        m_elapsed += deltaTime;
        if (m_elapsed > m_duration) {
            if (m_command->stop != 0) {
                *m_flags |= COMMAND_STOP_REQUESTED;
            }
            return false;
        }
    }
    return true;
}

EffCmdLoopStartExec::EffCmdLoopStartExec(const EffectCommandData *command, unsigned int *flags)
    : EffectCommandExec(command), m_flags(flags) {
    m_count = m_remaining = static_cast<const EffectLoopStartData *>(m_command)->count;
    m_finished = false;
}

bool EffCmdLoopStartExec::Update(float) {
    if (m_finished) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    return true;
}

EffCmdLoopEndExec::EffCmdLoopEndExec(const EffectCommandData *command, unsigned int *flags,
                                     EffectCommandExec *last, const EffectCommandData **restart)
    : EffectCommandExec(command), m_flags(flags), m_finished(false) {
    EffectCommandExec *current = last;
    while (current) {
        if (dynamic_cast<EffCmdLoopStartExec *>(current)) {
            EffCmdLoopStartExec *loop = dynamic_cast<EffCmdLoopStartExec *>(current);
            if (loop->m_finished) {
                current = current->m_prev;
                continue;
            }
            if (!restart) {
                current = 0;
                loop->m_finished = true;
            } else if (loop->m_count != 0) {
                if (loop->m_remaining == 0) {
                    current = 0;
                    loop->m_finished = true;
                } else {
                    loop->m_remaining--;
                    *restart = loop->m_command;
                }
            } else {
                *restart = loop->m_command;
            }
            break;
        }
        current = current->m_prev;
    }
    if (!current) {
        m_finished = true;
    }
}

bool EffCmdLoopEndExec::Update(float) {
    if (m_finished && m_command->stop != 0) {
        *m_flags |= COMMAND_STOP_REQUESTED;
    }
    return false;
}

EffCmdCallbackExec::EffCmdCallbackExec(const EffectCommandData *command, unsigned int *flags)
    : EffectCommandExec(command), m_flags(flags) {}

bool EffCmdCallbackExec::Update(float) {
    if (m_command->stop != 0) {
        *m_flags |= COMMAND_STOP_REQUESTED;
    }
    return false;
}

EffCmdLaunchExec::EffCmdLaunchExec(const EffectCommandData *command, unsigned int *flags,
                                   EffectManager *manager, EffectLaunchInfo *info,
                                   EffectArranger *parent)
    : EffectCommandExec(command), m_flags(flags), m_elapsed(0.0f), m_parent(parent) {
    const EffectLaunchData *data = static_cast<const EffectLaunchData *>(m_command);
    /* A zero base duration also suppresses the random duration range. */
    if (data->duration != 0) {
        m_duration = data->duration;
        if (data->durationRange != 0) {
            m_duration += data->durationRange * EffectSystem::GetInstance()->Random();
        }
    } else {
        m_duration = 0.0f;
    }
    if (data->sharedRandom != 0) {
        float random = EffectSystem::GetInstance()->Random();
        m_translation.x = data->translationRange.x * random + data->translation.x;
        m_translation.y = data->translationRange.y * random + data->translation.y;
        m_translation.z = data->translationRange.z * random + data->translation.z;
        random = EffectSystem::GetInstance()->Random();
        m_rotation.x = data->rotationRange.x * random + data->rotation.x;
        m_rotation.y = data->rotationRange.y * random + data->rotation.y;
        m_rotation.z = data->rotationRange.z * random + data->rotation.z;
        random = EffectSystem::GetInstance()->Random();
        m_scale.x = data->scaleRange.x * random + data->scale.x;
        m_scale.y = data->scaleRange.y * random + data->scale.y;
        m_scale.z = data->scaleRange.z * random + data->scale.z;
    } else {
        m_translation.x =
            data->translationRange.x * EffectSystem::GetInstance()->Random() + data->translation.x;
        m_translation.y =
            data->translationRange.y * EffectSystem::GetInstance()->Random() + data->translation.y;
        m_translation.z =
            data->translationRange.z * EffectSystem::GetInstance()->Random() + data->translation.z;
        m_rotation.x =
            data->rotationRange.x * EffectSystem::GetInstance()->Random() + data->rotation.x;
        m_rotation.y =
            data->rotationRange.y * EffectSystem::GetInstance()->Random() + data->rotation.y;
        m_rotation.z =
            data->rotationRange.z * EffectSystem::GetInstance()->Random() + data->rotation.z;
        m_scale.x = data->scaleRange.x * EffectSystem::GetInstance()->Random() + data->scale.x;
        m_scale.y = data->scaleRange.y * EffectSystem::GetInstance()->Random() + data->scale.y;
        m_scale.z = data->scaleRange.z * EffectSystem::GetInstance()->Random() + data->scale.z;
    }
    m_child = manager->Create(info, data->id);
    boost::shared_ptr<EffectElement> child = m_child.lock();
    if (child) {
        child->SetTimeScale(m_parent->GetTimeScale());
    }
}

EffCmdLaunchExec::~EffCmdLaunchExec() {
    boost::shared_ptr<EffectElement> child = m_child.lock();
    if (child) {
        child->Deactivate();
    }
}

bool EffCmdLaunchExec::Update(float deltaTime) {
    boost::shared_ptr<EffectElement> child = m_child.lock();
    if (!child || !child->IsActive()) {
        if (m_command->stop != 0) {
            *m_flags |= COMMAND_STOP_REQUESTED;
        }
        return false;
    }
    EffectArranger *parent = m_parent;
    if (parent->IsStopRequested() && !child->IsStopRequested()) {
        child->RequestStop();
    }
    if (parent->IsHidden() && !child->IsHidden()) {
        child->Hide();
    } else if (!parent->IsHidden() && child->IsHidden()) {
        child->Show();
    }
    if (parent->IsPaused() && !child->IsPaused()) {
        child->Pause();
    } else if (!parent->IsPaused() && child->IsPaused()) {
        child->Resume();
    }
    child->SetTimeScale(m_parent->GetTimeScale());
    if (!m_started) {
        m_started = true;
        m_transform = parent->m_transform;
        m_transform.Translate(m_translation);
        m_transform.RotateZ(m_rotation.z);
        m_transform.RotateY(m_rotation.y);
        m_transform.RotateX(m_rotation.x);
        m_transform.Scale(m_scale);
        if ((parent->m_definitionFlags & EFFECT_DEF_LINK_TRANSFORM) != 0) {
            child->SetMatrixSource(&m_transform);
        } else {
            child->SetBaseMatrix(m_transform);
        }
        return true;
    }
    if (child->IsPaused()) {
        return true;
    }
    m_elapsed += deltaTime;
    if (m_duration > 0.0001f && m_elapsed > m_duration) {
        if (m_command->type == COMMAND_TIMED_LAUNCH &&
            static_cast<const EffectTimedLaunchData *>(m_command)->stopAtDuration != 0 &&
            !child->IsStopRequested()) {
            child->RequestStop();
        }
        if (!child->IsStopRequested()) {
            if (m_command->stop != 0) {
                *m_flags |= COMMAND_STOP_REQUESTED;
            }
            return false;
        }
    }
    if ((parent->m_definitionFlags & EFFECT_DEF_LINK_TRANSFORM) != 0) {
        m_transform = parent->m_transform;
        m_transform.Translate(m_translation);
        m_transform.RotateZ(m_rotation.z);
        m_transform.RotateY(m_rotation.y);
        m_transform.RotateX(m_rotation.x);
        m_transform.Scale(m_scale);
    }
    return true;
}

EffCmdRequestStopExec::EffCmdRequestStopExec(const EffectCommandData *command, unsigned int *flags,
                                             EffectElement *target)
    : EffectCommandExec(command), m_flags(flags) {
    if (target) {
        target->RequestStop();
    }
}

bool EffCmdRequestStopExec::Update(float) {
    if (m_command->stop != 0) {
        *m_flags |= COMMAND_STOP_REQUESTED;
    }
    return false;
}

/* Command-stream traversal adjacent to Effect::System RTTI data; name inferred from its use
 * sizing the command pool. Lengths are encoded record sizes in bytes. */
unsigned int CountCommands(const EffectCommandData *command) {
    unsigned int count = 0;

    while (command) {
        unsigned int size = 0;

        switch (command->type) {
        case COMMAND_TYPE_00:
        case COMMAND_GLARE_SWITCH:
            break;
        case COMMAND_PTN_ANIM:
            size = sizeof(EffectPtnAnimData);
            break;
        case COMMAND_3D_POSITION:
            size = sizeof(EffectVector3Data);
            break;
        case COMMAND_3D_ROTATION:
            size = sizeof(EffectVector3Data);
            break;
        case COMMAND_2D_ROTATION:
            size = sizeof(EffectSingleData);
            break;
        case COMMAND_3D_SCALE:
            size = sizeof(EffectVector3Data);
            break;
        case COMMAND_2D_SCALE:
            size = sizeof(EffectVector2Data);
            break;
        case COMMAND_3D_VELOCITY:
            size = sizeof(EffectVector3Data);
            break;
        case COMMAND_GRAVITY:
            size = sizeof(EffectSingleData);
            break;
        case COMMAND_FRICTION:
            size = sizeof(EffectSingleData);
            break;
        case COMMAND_MAT_COLOR:
            size = COMMAND_MAT_COLOR_STRIDE;
            break;
        case COMMAND_MAT_ALPHA:
            size = COMMAND_MAT_ALPHA_STRIDE;
            break;
        case COMMAND_WAIT:
            size = sizeof(EffectWaitData);
            break;
        case COMMAND_LOOP_START:
            size = sizeof(EffectLoopStartData);
            break;
        case COMMAND_LOOP_END:
            size = sizeof(EffectCommandData);
            break;
        case COMMAND_CALLBACK:
            size = COMMAND_CALLBACK_STRIDE;
            break;
        case COMMAND_LAUNCH:
            size = sizeof(EffectLaunchData);
            break;
        case COMMAND_TIMED_LAUNCH:
            size = sizeof(EffectTimedLaunchData);
            break;
        case COMMAND_REQUEST_STOP:
            size = sizeof(EffectCommandData);
            break;
        case COMMAND_GEN_QUANTITY:
            size = sizeof(EffectSingleData);
            break;
        case COMMAND_LOCUS_POINT:
            size = sizeof(EffectLocusPointData);
            break;
        case COMMAND_TOP_COLOR:
            size = COMMAND_MAT_COLOR_STRIDE;
            break;
        case COMMAND_TOP_ALPHA:
            size = COMMAND_MAT_ALPHA_STRIDE;
            break;
        case COMMAND_LAST_COLOR:
            size = COMMAND_MAT_COLOR_STRIDE;
            break;
        case COMMAND_LAST_ALPHA:
            size = COMMAND_MAT_ALPHA_STRIDE;
            break;
        case COMMAND_LENGTH:
            size = sizeof(EffectSingleData);
            break;
        case COMMAND_WIDTH:
            size = sizeof(EffectSingleData);
            break;
        case COMMAND_2D_AMPLITUDE:
            size = sizeof(EffectVector2Data);
            break;
        case COMMAND_2D_CYCLE:
            size = sizeof(EffectVector2Data);
            break;
        case COMMAND_2D_WAVE_LENGTH:
            size = sizeof(EffectVector2Data);
            break;
        case COMMAND_AMPLITUDE:
            size = sizeof(EffectSingleData);
            break;
        case COMMAND_CYCLE:
            size = sizeof(EffectSingleData);
            break;
        case COMMAND_WAVE_LENGTH:
            size = sizeof(EffectSingleData);
            break;
        }

        if (command->hasNext != 0 && size != 0) {
            command = reinterpret_cast<const EffectCommandData *>(
                reinterpret_cast<const unsigned char *>(command) + size);
        } else {
            command = 0;
        }
        count++;
    }
    return count;
}

} // namespace System
} // namespace Effect
