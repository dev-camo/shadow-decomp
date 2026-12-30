/* Game/AudioManagerTask.cpp (file name inferred from its class, whose type name is
 * AudioManagerTask): the audio manager with its sound slots and the task that updates it every
 * frame. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/AudioGCN.h"
#include "Game/AudioManager.h"
#include "Game/AudioManagerTask.h"
#include "Game/AudioTableUnit.h"
#include "Game/IAudio.h"
#include "Game/IsndADX.h"
#include "Game/IsndCallSE.h"
#include "Game/SoundEffectRange.h"
#include "Game/SoundId.h"
#include "Game/SaveData.h"

/* The system sounds that play during a pause. The names of this table, the next one and ringPan
 * are those of Sonic Heroes' tables (see AudioManager). */
static const u16 SEID_ON_PAUSE[6] = {SE_SY00_WINOPEN, SE_SY01_WINCLOSE, SE_SY02_CURSOL,
                                     SE_SY03_OK,      SE_SY04_CANCEL,   SE_SY05_CANT};

/* The system sounds that start while the others are muted, as after the goal. */
static u16 SEID_ON_GOAL[10] = {
    SE_SY00_WINOPEN, SE_SY01_WINCLOSE, SE_SY02_CURSOL,   SE_SY03_OK,       SE_SY04_CANCEL,
    SE_SY05_CANT,    SE_SY06_COUNTUP,  SE_SY07_COUNTEND, SE_SY08_REGISTER, SE_SY09_RANKING};

/* The pans of the ring's sound. PlayRing uses the first two in turn. */
static s8 ringPan[14] = {-64, 64, -64, -64, 64, 64, -64, -64, 64, 64, -64, -64, 64, 64};

void AudioManager::Initialize() {
    m_audio = new AudioGCN();
    IsndADX::Initialize();
    m_slots = new IsndCallSE[SLOT_COUNT];
    ResetSE();
}

void AudioManager::Finalize() {
    if (m_slots != 0) {
        delete[] m_slots;
        m_slots = 0;
    }
    IsndADX::Finalize();
    delete m_audio;
    m_audio = 0;
}

void AudioManager::LoadCommonSE() {
    if (m_audio != 0) {
        m_audio->LoadBank(IAudio::BANK_SYSTEM, 0);
        m_table = new AudioTableUnit;
        m_table->LoadGroup(Stage::None, AudioTableUnit::GROUP_SYSTEM);
        m_table->LoadGroup(Stage::None, AudioTableUnit::GROUP_WEAPON);
        m_table->LoadGroup(Stage::None, AudioTableUnit::GROUP_PLAYER);
        m_table->LoadGroup(Stage::None, AudioTableUnit::GROUP_GADGET);
        m_table->LoadGroup(Stage::None, AudioTableUnit::GROUP_ENEMY);
        m_table->LoadGroup(Stage::None, AudioTableUnit::GROUP_PLAYER_HERO);
        m_table->LoadGroup(Stage::None, AudioTableUnit::GROUP_PLAYER_DARK);
    }
    ResetSE();
}

void AudioManager::ReleaseCommonSE() {
    if (m_audio != 0) {
        m_audio->ReleaseBank(IAudio::BANK_SYSTEM);
    }
    if (m_table != 0) {
        m_table->ReleaseTable(AudioTableUnit::GROUP_PLAYER_DARK);
        m_table->ReleaseTable(AudioTableUnit::GROUP_PLAYER_HERO);
        m_table->ReleaseTable(AudioTableUnit::GROUP_ENEMY);
        m_table->ReleaseTable(AudioTableUnit::GROUP_GADGET);
        m_table->ReleaseTable(AudioTableUnit::GROUP_PLAYER);
        m_table->ReleaseTable(AudioTableUnit::GROUP_WEAPON);
        m_table->ReleaseTable(AudioTableUnit::GROUP_SYSTEM);
        delete m_table;
        m_table = 0;
    }
}

void AudioManager::CreateADXTask() {
    IsndADX::CreateTask();
}

void AudioManager::DestroyADXTask() {
    IsndADX::DestroyTask();
}

void AudioManager::SetStageSE(Stage::Id stage, int stageNumber, bool keepBgm) {
    StopAll();
    ResetSE();
    if (!keepBgm) {
        IsndADX::BGM_Stop();
    }
    if (m_audio != 0 && stage != Stage::None) {
        m_audio->LoadBank(IAudio::BANK_SHADOW, stageNumber);
        m_audio->LoadBank(IAudio::BANK_SUBDARK, stageNumber);
        m_audio->LoadBank(IAudio::BANK_SUBHERO, stageNumber);
        m_audio->LoadBank(IAudio::BANK_ENEMY, stageNumber);
        m_audio->LoadBank(IAudio::BANK_WEAPONS, stageNumber);
        m_audio->LoadBank(IAudio::BANK_COMMON, stageNumber);
        m_audio->LoadBank(IAudio::BANK_STAGE, stageNumber);
        m_table->LoadGroup(stage, AudioTableUnit::GROUP_STAGE);
    }
    m_flags.Clear();
    m_pauseMode = PAUSE_NONE;
    m_ringDelay = 0.0f;
}

void AudioManager::EndStageSE(bool keepBgm) {
    StopAll();
    ResetSE();
    m_flags.Clear();
    m_pauseMode = PAUSE_NONE;
    m_ringDelay = 0.0f;
    if (!keepBgm) {
        IsndADX::BGM_Stop();
    }
    if (m_audio != 0) {
        m_audio->ReleaseBank(IAudio::BANK_STAGE);
        m_audio->ReleaseBank(IAudio::BANK_COMMON);
        m_audio->ReleaseBank(IAudio::BANK_WEAPONS);
        m_audio->ReleaseBank(IAudio::BANK_ENEMY);
        m_audio->ReleaseBank(IAudio::BANK_SUBHERO);
        m_audio->ReleaseBank(IAudio::BANK_SUBDARK);
        m_audio->ReleaseBank(IAudio::BANK_SHADOW);
    }
    if (m_table != 0) {
        m_table->ReleaseTable(AudioTableUnit::GROUP_STAGE);
    }
}

AudioManager::AudioManager() {
    m_audio = 0;
    m_nextSequenceSlot = 0;
    m_nextSlot = 0;
}

AudioManager::~AudioManager() {}

void AudioManager::ResetSE() {
    if (m_audio != 0) {
        m_audio->Reset();
    }
    for (int i = 0; i < SLOT_COUNT; i++) {
        m_slots[i].ResetParameter(i);
    }
}

bool AudioManager::isPauseTone(const u16 id) {
    if (!m_flags.Test(FLAG_PAUSE)) {
        return true;
    }
    u8 category = (id & 0xF000) >> 12;
    if (category != 0xE) {
        return false;
    }
    for (int i = 0; i < 6; i++) {
        if (id == SEID_ON_PAUSE[i]) {
            return true;
        }
    }
    return false;
}

bool AudioManager::isGoalTone(const u16 id) {
    if (!m_flags.Test(FLAG_MUTE)) {
        return true;
    }
    u8 category = (id & 0xF000) >> 12;
    if (category != 0xE) {
        return false;
    }
    for (int i = 0; i < 10; i++) {
        if (id == SEID_ON_GOAL[i]) {
            return true;
        }
    }
    return false;
}

void AudioManager::Update(float dt) {
    m_ringDelay -= dt;
    if (m_ringDelay <= 0.0f) {
        m_ringDelay = 0.0f;
    }
    Exec();
    IsndADX::ExecMain();
}

void AudioManager::Exec() {
    if (m_table != 0) {
        m_table->ClearUseCounts();
    }
    if (m_pauseMode == PAUSE_ALL) {
        return;
    }

    IsndCallSE *sound = m_slots;
    for (int i = 0; i < SLOT_COUNT; i++) {
        if (sound->m_entry == 0) {
            sound++;
            continue;
        }

        if (m_pauseMode == PAUSE_GAME) {
            if (!isPauseTone(sound->m_id)) {
                sound++;
                continue;
            }
        }

        if (m_flags.Test(FLAG_MUTE)) {
            if (!isGoalTone(sound->m_id) && (sound->m_count > 10 || sound->m_count < 0)) {
                sound->m_count = 10;
            }
        }

        sound->Exec();
        sound++;
    }

    if (m_audio != 0) {
        m_audio->Exec();
    }
}

void AudioManager::PlayVoice(s8 bank, s8 number, u8 priority, s8 player, s8 channel, float range) {
    if (m_audio != 0) {
        m_audio->PlayVoice(bank, number, priority, player, channel, range);
    }
}

void AudioManager::StopVoice(s8 player, s8 channel) {
    if (m_audio != 0) {
        m_audio->StopVoice(player, channel);
    }
}

void AudioManager::SetVoicePan(s8 pan, s8 player, s8 channel) {
    if (m_audio != 0) {
        m_audio->SetVoicePan(pan, player, channel);
    }
}

void AudioManager::SetVoiceRear(s8 rear, s8 player, s8 channel) {
    if (m_audio != 0) {
        m_audio->SetVoiceRear(rear, player, channel);
    }
}

void AudioManager::SetVoiceVolume(s8 volume, s8 player, s8 channel) {
    if (m_audio != 0) {
        m_audio->SetVoiceVolume(volume, player, channel);
    }
}

void AudioManager::SetVoicePitch(s16 pitch, s8 player, s8 channel) {
    if (m_audio != 0) {
        m_audio->SetVoicePitch(pitch, player, channel);
    }
}

void AudioManager::ResetVoicePan(s8 player, s8 channel) {
    if (m_audio != 0) {
        m_audio->ResetVoicePan(player, channel);
    }
}

void AudioManager::SetVoiceTone(s8 player, s8 channel, s8 bank, s8 number) {
    if (m_audio != 0) {
        m_audio->SetVoiceTone(player, channel, bank, number);
    }
}

IsndCallSE *AudioManager::CreateNewCall(u16 id, u8 priority, const Vector3 *position) {
    if (!isGoalTone(id)) {
        return 0;
    }
    if (m_table != 0) {
        SE_TABLE *entry = m_table->GetDataFromID(id);
        if (entry == 0) {
            return 0;
        }
        return CreateNewCall(id, entry, priority, position);
    }
    return 0;
}

IsndCallSE *AudioManager::CreateNewCall(u16 id, SE_TABLE *entry, u8 priority,
                                        const Vector3 *position) {
    if (entry == 0) {
        return 0;
    }
    if ((entry->flags & SE_TABLE_RANGE_LIMIT) && position != 0 &&
        GetDistanceFromOffsetVolume(position) > GetRange(entry)) {
        return 0;
    }

    if (entry->priority == 10) {
        priority = 0;
    } else if (entry->priority > priority) {
        priority = entry->priority + 1;
    } else {
        priority = priority + 1;
    }

    s8 slot = GetNewHandleNum(entry, priority);
    if (slot < 0) {
        return 0;
    }
    IsndCallSE *sound = &m_slots[slot];
    sound->SetParameterForNew(id, entry, priority);
    return sound;
}

IsndCallSE *AudioManager::GetAlreadyCall(const u16 id, const void *owner) {
    if (!isGoalTone(id)) {
        return 0;
    }

    s8 i;
    s8 found = -1;
    IsndCallSE *sound = m_slots;
    for (i = 0; i < SLOT_COUNT; sound++, i++) {
        if (sound->m_owner == owner && sound->m_id == id) {
            found = i;
            break;
        }
    }
    if (found < 0) {
        return 0;
    }
    return &m_slots[found];
}

/* Matching workaround: n is declared with the search variables and initialised just before each
 * loop. Initialising it at its declaration moves the two loop bounds ahead of the candidates.
 * The first search (USA (GUPE8P) 0x801D56DC to 0x801D5768) reads the slot through a pointer to
 * const, and updates gets its value inside the comparison. Without the const 231 of the function's
 * 251 words differ, with a statement of its own for updates 4, and with the count read twice 7. Two
 * const getters of the slot would give the same code, but the PS2 release (SLUS-21261) has no call
 * in this search (0x303054 to 0x3030DC), while it calls the flags' Test further on (0x3032BC).
 * Revisit when the original slot search is known. */
s8 AudioManager::GetNewHandleNum(SE_TABLE *entry, u8 priority) {
    if (entry == 0) {
        return -1;
    }

    s8 slot = -1;
    const u16 id = entry->id;
    if (entry->flags & SE_TABLE_SEQUENCE) {
        s8 i = m_nextSequenceSlot;
        s8 n;
        const IsndCallSE *sound = &m_slots[i];
        s8 equal = -1;
        s8 lower = -1;
        u16 count;
        n = SLOT_COUNT;
        while (n > FIRST_SEQUENCE_SLOT) {
            if (sound->m_entry == 0) {
                slot = i;
                break;
            }
            u8 level = sound->m_priority;
            if (level < priority) {
                lower = i;
            } else if (priority == level) {
                u16 updates;
                if (equal < 0) {
                    /* Original behaviour: the first slot of equal priority is stored as lower,
                     * so equal stays -1. */
                    count = sound->m_playCount;
                    lower = i;
                } else if (count < (updates = sound->m_playCount)) {
                    equal = i;
                    count = updates;
                }
            }
            i++;
            n--;
            sound++;
            if (i >= SLOT_COUNT) {
                i = FIRST_SEQUENCE_SLOT;
                sound = &m_slots[FIRST_SEQUENCE_SLOT];
            }
        }

        if (slot < 0) {
            if (lower > 0) {
                slot = lower;
            } else if (equal > 0) {
                slot = equal;
            } else {
                return -1;
            }
        }
        m_nextSequenceSlot = slot + 1;
        if (m_nextSequenceSlot >= SLOT_COUNT) {
            m_nextSequenceSlot = FIRST_SEQUENCE_SLOT;
        }
    } else {
        s8 i = m_nextSlot;
        IsndCallSE *sound = &m_slots[i];
        s8 n;
        s8 lower = -1;
        s8 equal = -1;
        u16 count = 0;
        n = SINGLE_SLOT_COUNT;
        while (slot < 0 && n > 0) {
            if (sound->m_id == 0) {
                slot = i;
            } else if (sound->m_priority < priority) {
                lower = i;
            } else if (lower < 0 && sound->m_priority == priority) {
                if (equal < 0 || sound->m_playCount > count) {
                    equal = i;
                    count = sound->m_playCount;
                }
            }
            i++;
            n--;
            sound++;
            if (i >= SINGLE_SLOT_COUNT) {
                i = 0;
                sound = m_slots;
            }
        }

        if (slot < 0) {
            if (lower >= 0) {
                slot = lower;
            } else {
                slot = equal;
            }
        }
        m_nextSlot = slot + 1;
        if (m_nextSlot >= SINGLE_SLOT_COUNT) {
            m_nextSlot = 0;
        }

        if (slot >= 0) {
            IsndCallSE *replaced = &m_slots[slot];
            if (m_pauseMode == PAUSE_ALL) {
                replaced->m_currentVolume = -127;
            } else if (m_pauseMode == PAUSE_GAME) {
                if (!isPauseTone(replaced->m_id)) {
                    if (isPauseTone(id) == true) {
                        replaced->m_currentVolume = -127;
                    }
                }
            }

            s8 channel;
            s8 player;
            replaced->GetMidiInfoFromHandle(&player, &channel);
            if (replaced->m_pan != 0 || replaced->m_rear != 0) {
                replaced->m_pan = 0;
                replaced->m_rear = 0;
                ResetVoicePan(player, channel);
            }
            StopVoice(player, channel);
        }
    }
    return slot;
}

bool AudioManager::Play(u16 id, s8 volume, const void *owner) {
    if (id == 0xFFFF) {
        return false;
    }
    IsndCallSE *sound = CreateNewCall(id, 0, 0);
    if (sound == 0) {
        return false;
    }
    sound->RequestStart();
    sound->m_currentVolume = volume;
    sound->m_owner = owner;
    return true;
}

bool AudioManager::Play(u16 id, const Vector3 *position, const void *owner, u16 option) {
    if (id == 0xFFFF) {
        return false;
    }

    if (owner != 0) {
        IsndCallSE *sound = GetAlreadyCall(id, owner);
        if (sound != 0) {
            GetOptionFromTable(sound, &option);
            sound->SetPosition(position);
            if (sound->IsOutOfRange() == true) {
                return true;
            }
            sound->RenewCount(option, 0);
            return true;
        }
    }

    IsndCallSE *sound = CreateNewCall(id, 0, position);
    if (sound == 0) {
        return false;
    }
    GetOptionFromTable(sound, &option);
    sound->RequestStart();
    sound->InitPosition(option, position);
    sound->InitCount(option, 0);
    sound->m_owner = owner;
    return true;
}

bool AudioManager::Play(u16 id, const Vector3 *position, const void *owner, const u16 option,
                        const s8 volume, const s16 count) {
    if (id == 0xFFFF) {
        return false;
    }

    if (owner != 0) {
        IsndCallSE *sound = GetAlreadyCall(id, owner);
        if (sound != 0) {
            sound->SetPosition(position);
            sound->m_currentVolume = volume;
            if (sound->IsOutOfRange() == true) {
                return true;
            }
            sound->RenewCount(option, count);
            return true;
        }
    }

    IsndCallSE *sound;
    if (option & SE_OPTION_RENEW) {
        sound = CreateNewCall(id, 1, position);
    } else {
        sound = CreateNewCall(id, 0, position);
    }
    if (sound == 0) {
        return false;
    }
    sound->RequestStart();
    sound->InitPosition(option, position);
    sound->InitCount(option, count);
    sound->m_currentVolume = volume;
    sound->m_owner = owner;
    return true;
}

bool AudioManager::PlayRing() {
    static int s_index = 1; /* of the next pan (name inferred) */

    if (m_ringDelay > 0.0f) {
        return false;
    }
    IsndCallSE *sound = CreateNewCall(SE_SY11_GETRING, 0, 0);
    if (sound == 0) {
        return false;
    }
    sound->m_flags = SE_FLAG_START | SE_FLAG_STOP | SE_FLAG_CHANGE_PAN;
    sound->m_maxVolume = 0;
    sound->m_volume = 0;
    sound->m_pan = ringPan[s_index];
    s_index = s_index == 0 ? 1 : 0;
    m_ringDelay = 1.0f / 30.0f;
    return true;
}

void AudioManager::GetOptionFromTable(IsndCallSE *sound, u16 *option) {
    if (!(*option & SE_OPTION_TABLE)) {
        return;
    }

    if (sound->HasEntryFlag(SE_TABLE_RENEW)) {
        *option |= SE_OPTION_RENEW;
    }
    if (sound->HasEntryFlag(SE_TABLE_POSITION)) {
        *option |= SE_OPTION_POSITION;
    }
}

void AudioManager::PlayBGM(const char *name) {
    IsndADX::BGM_Play(name);
    SaveData::Instance()->SetAudioFlag(name);
}

void AudioManager::StopBGM() {
    IsndADX::BGM_Stop();
}

void AudioManager::PauseADX() {
    IsndADX::ALL_Pause();
}

void AudioManager::ReleaseADX() {
    IsndADX::ALL_Release();
}

const char *AudioManager::GetBGMFileName() {
    return IsndADX::BGM_GetFileName();
}

void AudioManager::PlaySerif(int fid, int level, int id) {
    IsndADX::Serif_Play(fid, level, id);
}

void AudioManager::StopSerif(int fid) {
    IsndADX::Serif_StopFile(fid);
}

void AudioManager::StopAllSerif() {
    IsndADX::Serif_AllStop();
}

void AudioManager::PlayJingle(const char *name) {
    IsndADX::Jingle_Play(name);
}

void AudioManager::StopJingle() {
    IsndADX::Jingle_Stop();
}

void AudioManager::PlaySubBGM(const char *name) {
    IsndADX::SubBGM_Play(name);
}

void AudioManager::StopSubBGM() {
    IsndADX::SubBGM_Stop();
}

void AudioManager::SetPause(PauseMode mode) {
    m_flags.Set(FLAG_PAUSE);
    m_pauseMode = mode;
    for (int i = 0; i < SLOT_COUNT; i++) {
        IsndCallSE *sound = &m_slots[i];
        if (sound->m_entry == 0) {
            continue;
        }

        if (m_pauseMode != PAUSE_ALL) {
            if (isPauseTone(sound->m_id) == true) {
                continue;
            }
        }

        s8 player;
        s8 channel;
        sound->GetMidiInfoFromHandle(&player, &channel);
        m_audio->PauseVoice(player, channel);
    }
}

void AudioManager::ReleasePause() {
    for (int i = 0; i < SLOT_COUNT; i++) {
        IsndCallSE *sound = &m_slots[i];
        if (sound->m_entry == 0) {
            continue;
        }

        if (m_pauseMode != PAUSE_ALL) {
            if (isPauseTone(sound->m_id) == true) {
                continue;
            }
        }

        s8 player;
        s8 channel;
        sound->GetMidiInfoFromHandle(&player, &channel);
        m_audio->ResumeVoice(sound->m_currentVolume, player, channel);
    }
    m_flags.Reset(FLAG_PAUSE);
    m_pauseMode = PAUSE_NONE;
}

void AudioManager::SetMute() {
    m_flags.Set(FLAG_MUTE);
}

void AudioManager::ReleaseMute() {
    m_flags.Reset(FLAG_MUTE);
}

void AudioManager::SetMuteForEvent(EventMute mute) {
    if (mute == EVENT_MUTE_ON) {
        m_flags.Set(FLAG_MUTE);
    }
}

void AudioManager::ReleaseMuteForEvent(EventMute mute) {
    if (mute == EVENT_MUTE_ON) {
        m_flags.Reset(FLAG_MUTE);
    }
}

void AudioManager::ChangeSoundMode(int mode) {
    StopAll();
    if (m_audio != 0) {
        m_audio->ChangeSoundMode(mode);
    }
    IsndADX::ChangeSoundMode(mode);
    IsndADX::Reset();
}

void AudioManager::StopAll() {
    s8 i;
    IsndCallSE *sound = m_slots;
    for (i = 0; i < SLOT_COUNT; sound++, i++) {
        sound->m_count = 0;
        sound->m_entry = 0;
        sound->m_flags |= SE_FLAG_STOP;
        if (m_pauseMode != PAUSE_NONE) {
            sound->m_currentVolume = -128;
        }
        sound->SetStop();
    }
    m_nextSlot = 0;
    m_nextSequenceSlot = FIRST_SEQUENCE_SLOT;
    if (m_audio != 0) {
        m_audio->StopAll();
    }
    m_pauseMode = PAUSE_NONE;
}

void AudioManager::SetBGMVolume(int volume) {
    IsndADX::BGM_SetVolume(volume);
}

void AudioManager::ResetBGMVolume() {
    IsndADX::BGM_ResetVolume();
}

AudioManagerTask::AudioManagerTask(Task *parent) : Task(parent) {
    m_name = s_name;
    SetUpdateWhilePaused();
}

AudioManagerTask::~AudioManagerTask() {}

void AudioManagerTask::Update(float dt) {
    AudioManager::Instance()->Update(dt);
}

const char *AudioManagerTask::s_name = "AudioManagerTask";
