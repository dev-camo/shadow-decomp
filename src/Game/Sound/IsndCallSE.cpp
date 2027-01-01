/* IsndCallSE.cpp (file name inferred from the class): the sound effect slots of the audio
 * manager. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Common/CharInfo.h"
#include "Game/Player/PlayerManage.h"
#include "Game/GameState/GameState.h"
#include "Game/Camera/CameraManager.h"
#include "Game/Sound/IsndAudioTableUnit.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/IsndCallSE.h"
#include "Game/Sound/SoundEffectRange.h"
#include "Game/Math/Geometry.h"
#include "Game/Player/PlayerManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <cmath>

using SonicteamUSA::System::Camera::CameraManager;

IsndCallSE::IsndCallSE() {
    ResetParameter(-1);
}

void IsndCallSE::ResetParameter(s8 handle) {
    if (handle >= 0) {
        m_handle = handle;
    }
    m_bank = -1;
    m_number = -1;
    m_priority = 0;
    m_pan = 0;
    m_currentVolume = 0;
    m_rear = 0;
    m_volume = 0;
    m_maxVolume = 0;
    m_state = 0;
    m_flags = 0;
    m_pitch = 0;
    m_count = 0;
    m_startCount = 0;
    m_playCount = 0;
    m_id = 0;
    m_owner = 0;
    m_position.x = m_position.y = m_position.z = 0.0f;
    m_range = 0.0f;
    m_distance = 0.0f;
    m_entry = 0;
}

void IsndCallSE::GetMidiInfoFromHandle(s8 *player, s8 *channel) {
    if (m_handle > 0x26) {
        *player = m_handle - 0x23;
        *channel = 0;
    } else {
        *player = m_handle >> 4;
        *channel = m_handle & 0xF;
    }
}

void IsndCallSE::SetParameterForNew(u16 id, SE_TABLE *entry, u8 priority) {
    m_entry = entry;
    m_bank = m_entry->bank;
    m_number = m_entry->number;
    m_priority = priority;
    m_pan = 0;
    m_rear = 0;
    m_pitch = 0;
    m_maxVolume = 0;
    m_volume = 0;
    m_flags = 0;
    if (m_entry->count > 0) {
        m_count = m_startCount = m_entry->count;
    } else {
        m_count = m_startCount = 120;
    }
    m_playCount = 0;
    m_id = id;
    m_owner = 0;
    m_position.x = m_position.y = m_position.z = 0.0f;
    m_range = GetRange(m_entry);
    m_distance = 0.0f;
}

void IsndCallSE::RequestStart() {
    m_flags = SE_FLAG_START | SE_FLAG_STOP;
}

void IsndCallSE::InitCount(u16 option, s16 count) {
    int frames;
    if (count == 0) {
        if (m_entry->count == 0) {
            frames = 120;
        } else {
            /* The cast of the byte is the original's, though it changes nothing: the PS2 release
             * (SLUS-21261) has it here (0x307CC0) and in RenewCount (0x307AF0). */
            frames = static_cast<s16>(m_entry->count);
        }
    } else {
        frames = count;
    }

    if (option & SE_OPTION_RESTART) {
        m_count = frames;
        m_startCount = frames;
        m_flags |= SE_FLAG_RESTART;
    } else {
        m_count = frames;
        if (option & SE_OPTION_RENEW) {
            m_flags |= SE_FLAG_RENEW;
        }
    }
}

void IsndCallSE::InitPosition(u16 option, const Vector3 *position) {
    if ((option & SE_OPTION_POSITION) && position) {
        /* Original behaviour: the option is tested a second time (USA (GUPE8P) 0x801D96B0). In
         * Sonic Heroes the first condition is only the position, and without the option the
         * position counts for the start (SE_FLAG_POSITION_AT_START). */
        if (option & SE_OPTION_POSITION) {
            m_position = *position;
            m_flags |= SE_FLAG_POSITION;
            if (!(m_entry->flags & SE_TABLE_NO_PAN)) {
                m_flags |= SE_FLAG_POSITION_PAN;
            }
            if (option & SE_OPTION_PITCH) {
                m_flags |= SE_FLAG_POSITION_PITCH;
            }
        }
        return;
    }
}

bool IsndCallSE::IsOutOfRange() {
    if (!m_entry || !(m_flags & SE_FLAG_POSITION)) {
        return false;
    }

    if (m_entry->flags & SE_TABLE_RANGE_LIMIT) {
        float range = GetRange(m_entry);
        if (GetDistanceFromOffsetVolume(&m_position) > range) {
            return true;
        }
    }
    return false;
}

void IsndCallSE::RenewCount(u16 option, s16 count) {
    int frames;
    if (count == 0) {
        if (m_entry->count == 0) {
            frames = 120;
        } else {
            frames = static_cast<s16>(m_entry->count);
        }
    } else {
        frames = count;
    }

    if (option & SE_OPTION_RESTART) {
        m_startCount = frames;
        m_flags |= SE_FLAG_RESTART;
    }
    if (option & SE_OPTION_RENEW) {
        m_count = frames;
        m_flags |= SE_FLAG_RENEW;
    }
}

void IsndCallSE::SetPosition(const Vector3 *position) {
    if ((m_flags & SE_FLAG_POSITION) && position) {
        m_position = *position;
    }
}

s8 IsndCallSE::GetOffsetVolume() {
    float range = m_range;
    float distance = GetDistanceFromOffsetVolume(&m_position);
    if (distance >= range) {
        return -127;
    }

    s16 volume;
    SoundMode mode = g_gameState.soundMode.GetMode();
    s16 floor;
    if (mode == SOUND_MODE_SURROUND) {
        floor = 30;
    } else {
        floor = 0;
    }
    if (distance < 60.0f) {
        volume = 0;
    } else {
        float fraction = (distance - 60.0f) / (m_range - 60.0f);
        float drop = fraction;
        if (fraction < 0.0f) {
            drop = 0.0f;
        }
        drop *= floor + 127;
        volume = floor - drop;
    }

    volume += m_volume;
    if (volume < -127) {
        volume = -127;
    }

    if (mode == SOUND_MODE_SURROUND) {
        if (volume > m_maxVolume + floor) {
            volume = m_maxVolume + floor;
        }
        if (volume > 127) {
            volume = 127;
        }
    } else if (volume > m_maxVolume) {
        volume = m_maxVolume;
    }
    return volume;
}

s8 IsndCallSE::GetRealVol(s8 volume) {
    s16 percent = m_entry->volume;
    if (percent == 0) {
        return volume;
    }

    float value = 127.0f * (0.01f * percent) + volume;
    if (value < -127.0f) {
        value = -127.0f;
    } else if (value >= 127.0f) {
        value = 127.0f;
    }
    return value;
}

s8 IsndCallSE::GetOffsetPan(s8 *rear) {
    if (g_gameState.soundMode.GetMode() == SOUND_MODE_MONO) {
        return 0;
    }
    if (g_gameState.currentStage.isTwoPlayer) {
        return 0;
    }

    Vector3 camera;
    Vector3 offset(0.0f, 0.0f, 0.0f);
    camera = CameraManager::Instance()->GetEye(0);
    float yaw = CameraManager::Instance()->GetAngles(0).y;
    offset = m_position - camera;
    offset.y = 0.0f;
    float distance = offset.Length();

    if (g_gameState.soundMode.GetMode() == SOUND_MODE_SURROUND) {
        if (rear) {
            /* Original behaviour: the angle is computed and not used, and the rear value is 0. */
            float angle = std::atan2(-offset.z, -offset.x);
            float rearValue = 0.0f;
            *rear = rearValue;
        }
        return 0;
    }

    float direction = std::atan2(offset.z, offset.x);
    float angle = 16384.0f + (direction + yaw);
    float pan = 0.7f * std::sin(angle);
    pan = distance < 50.0f ? 100.0f * (pan * (distance / 50.0f)) : 100.0f * pan;

    if (pan < -127.0f) {
        pan = -127.0f;
    } else if (pan > 127.0f) {
        pan = 127.0f;
    }

    /* Original behaviour: this test is never true, because SOUND_MODE_SURROUND returned above. */
    if (g_gameState.soundMode.GetMode() == SOUND_MODE_SURROUND && rear) {
        *rear = std::fabs(127.0f * std::cos(angle));
    }
    return pan;
}

s16 IsndCallSE::GetOffsetPitch() {
    Vector3 listener(0.0f, 0.0f, 0.0f);
    float pitch = m_pitch;
    boost::weak_ptr<CharInfo> player = PlayerManager::Instance()->GetPlayer(g_player1Id);
    if (!player.expired()) {
        boost::shared_ptr<CharInfo> character = player.lock();
        listener = character->m_position;
    }

    Vector3 offset;
    offset = listener - m_position;
    float distance = offset.Length();
    if (0.0f == m_distance && 0.0f != distance) {
        m_distance = distance;
        return 0;
    }
    if (m_distance > 800.0f) {
        m_distance = distance;
        return pitch;
    }

    pitch = 20.0f * (m_distance - distance);
    if (pitch > 6144.0f) {
        pitch = 6144.0f;
    } else if (pitch < -6144.0f) {
        pitch = -6144.0f;
    }
    m_distance = distance;
    return pitch;
}

void IsndCallSE::SetPan() {
    s8 rear;
    s8 player;
    s8 channel;
    GetMidiInfoFromHandle(&player, &channel);

    if (g_gameState.soundMode.GetMode() == SOUND_MODE_SURROUND) {
        rear = m_rear;
        if (rear != 0) {
            AudioManager::Instance()->SetVoiceRear(rear, player, channel);
        } else {
            AudioManager::Instance()->SetVoicePan(m_pan, player, channel);
        }
    } else {
        AudioManager::Instance()->SetVoicePan(m_pan, player, channel);
    }
}

void IsndCallSE::Exec() {
    s8 player;
    s8 channel;
    GetMidiInfoFromHandle(&player, &channel);

    if (m_flags & SE_FLAG_START) {
        m_distance = 0.0f;
        if (m_handle < 0x26) {
            AudioManager::Instance()->SetVoiceTone(player, channel, m_bank, m_number);
        }

        if (m_flags & SE_FLAG_POSITION) {
            m_currentVolume = GetOffsetVolume();
            if (m_flags & SE_FLAG_POSITION_AT_START) {
                m_flags &= ~SE_FLAG_POSITION;
                m_flags &= ~SE_FLAG_POSITION_AT_START;
            }
        } else if (m_flags & SE_FLAG_CHANGE_VOLUME) {
            m_currentVolume = m_volume;
            m_flags &= ~SE_FLAG_CHANGE_VOLUME;
        } else {
            m_currentVolume = m_volume;
        }

        AudioManager::Instance()->SetVoiceVolume(GetRealVol(m_currentVolume), player, channel);

        if (m_flags & SE_FLAG_POSITION_PAN) {
            m_pan = GetOffsetPan(&m_rear);
            SetPan();
        }
        if (m_flags & SE_FLAG_CHANGE_PAN) {
            m_flags &= ~SE_FLAG_CHANGE_PAN;
            SetPan();
        }
        if (m_flags & SE_FLAG_POSITION_PITCH) {
            m_pitch = GetOffsetPitch();
        }
        if (m_flags & SE_FLAG_CHANGE_PITCH) {
            m_flags &= ~SE_FLAG_CHANGE_PITCH;
        }
        AudioManager::Instance()->SetVoicePitch(m_pitch, player, channel);
        AudioManager::Instance()->PlayVoice(m_bank, m_number, m_priority, player, channel, m_range);

        m_flags &= ~SE_FLAG_START;
        m_state |= s_startedState;
        m_playCount++;
        return;
    }

    if (m_count != 0) {
        if (m_flags & SE_FLAG_POSITION) {
            s8 volume = GetOffsetVolume();
            if (m_currentVolume != volume) {
                AudioManager::Instance()->SetVoiceVolume(GetRealVol(volume), player, channel);
                m_currentVolume = volume;
            }

            if ((m_entry->flags & SE_TABLE_RANGE_LIMIT) && m_currentVolume < -110) {
                m_count = 1;
            }
        }

        if (m_flags & SE_FLAG_CHANGE_VOLUME) {
            s8 volume = m_volume;
            if (m_currentVolume != volume) {
                AudioManager::Instance()->SetVoiceVolume(GetRealVol(volume), player, channel);
                m_currentVolume = volume;
            }
            m_flags &= ~SE_FLAG_CHANGE_VOLUME;
        }

        if (m_flags & SE_FLAG_POSITION_PAN) {
            s8 rear = 0;
            s8 pan = GetOffsetPan(&rear);
            if (m_pan != pan || m_rear != rear) {
                SetPan();
                m_pan = pan;
                m_rear = rear;
            }
        }

        if (m_flags & SE_FLAG_CHANGE_PAN) {
            AudioManager::Instance()->SetVoicePan(m_pan, player, channel);
            m_flags &= ~SE_FLAG_CHANGE_PAN;
        }

        if (m_flags & SE_FLAG_POSITION_PITCH) {
            s16 pitch = GetOffsetPitch();
            if (m_pitch != pitch) {
                /* Original behaviour: the previous pitch is passed on, not the new one. */
                AudioManager::Instance()->SetVoicePitch(m_pitch, player, channel);
                m_pitch = pitch;
            }
        }

        if (m_flags & SE_FLAG_CHANGE_PITCH) {
            AudioManager::Instance()->SetVoicePitch(m_pitch, player, channel);
            m_flags &= ~SE_FLAG_CHANGE_PITCH;
        }

        m_count--;
        m_playCount++;
    }

    if (m_count != 0) {
        return;
    }

    if (m_flags & SE_FLAG_RESTART) {
        m_flags |= SE_FLAG_START;
        m_count = m_startCount;
        m_state = 0x1F;
        m_flags &= ~SE_FLAG_RESTART;
        m_flags |= SE_FLAG_STOP;
    } else if (m_flags & SE_FLAG_STOP) {
        if (m_pan != 0 || m_rear != 0) {
            AudioManager::Instance()->ResetVoicePan(player, channel);
            m_pan = 0;
            m_rear = 0;
        }
        if (m_pitch != 0) {
            AudioManager::Instance()->SetVoicePitch(0, player, channel);
            m_pitch = 0;
        }
        AudioManager::Instance()->StopVoice(player, channel);
        m_owner = 0;
        m_id = 0;
        m_count = 0;
        m_flags = 0;
        m_playCount = 0;
        m_entry = 0;
    }
}

void IsndCallSE::SetStop() {
    s8 player;
    s8 channel;
    GetMidiInfoFromHandle(&player, &channel);

    AudioManager::Instance()->ResetVoicePan(player, channel);
    m_pan = 0;
    m_rear = 0;
    AudioManager::Instance()->StopVoice(player, channel);
    m_owner = 0;
    m_id = 0;
    m_count = 0;
    m_flags = 0;
    m_playCount = 0;
    m_entry = 0;
}

const u32 IsndCallSE::s_startedState = 0x80;
