/* AudioGCN (class name from RTTI, base IAudio): the audio manager's sound back end, which loads the
 * sound banks and plays their sounds through the sound library (gcaxSnd.h). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include <dolphin/ai.h>
#include <dolphin/ar.h>
#include <dolphin/ax.h>
#include <dolphin/mix.h>
#include <dolphin/os.h>
#include "Game/Sound/AudioGCN.h"
#include "Game/System/AllocateMemory.h"
#include "Game/System/FileManager.h"
#include "Game/GameState/GameState.h"
#include "Game/Sound/gcaxSnd.h"
#include <cstdint>

/* The key of every note that players 0 to 2 start and stop. */
#define AUDIO_GCN_KEY 0x30

/* Players from this one on play whole sequences; the players below it take MIDI messages. */
#define AUDIO_GCN_FIRST_SEQUENCE_PLAYER 3

#define AUDIO_GCN_PLAYERS 8
#define AUDIO_GCN_CHANNELS 16

/* The ARAM allocation stack given to ARInit. */
static u32 s_aramStack[4] = {0, 0, 0, 0};

/* The bank that LoadBank loads for BANK_STAGE, by the number of the stage (struct and table names
 * inferred); the list ends at -1. */
struct StageBank {
    /* 0x0 */ s32 stageNumber;
    /* 0x4 */ const char *path;
};
CHECK_SIZEOF(StageBank, 0x8);

static StageBank s_stageBanks[] = {
    {100, "sound/B71_CITY.mlt"},    {202, "sound/B71_CITY.mlt"},
    {400, "sound/B71_CITY.mlt"},    {200, "sound/B72_ELEC.mlt"},
    {403, "sound/B72_ELEC.mlt"},    {201, "sound/B73_NAZCA.mlt"},
    {402, "sound/B73_NAZCA.mlt"},   {300, "sound/B74_PARK.mlt"},
    {302, "sound/B74_PARK.mlt"},    {301, "sound/B75_JUNGLE.mlt"},
    {404, "sound/B75_JUNGLE.mlt"},  {502, "sound/B75_JUNGLE.mlt"},
    {401, "sound/B76_ARK2.mlt"},    {504, "sound/B76_ARK2.mlt"},
    {500, "sound/B77_ARK1.mlt"},    {503, "sound/B77_ARK1.mlt"},
    {603, "sound/B77_ARK1.mlt"},    {501, "sound/B78_BASE.mlt"},
    {600, "sound/B78_BASE.mlt"},    {602, "sound/B78_BASE.mlt"},
    {601, "sound/B79_DOOM.mlt"},    {604, "sound/B79_DOOM.mlt"},
    {700, "sound/B79_DOOM.mlt"},    {210, "sound/B7B_BKBOSS.mlt"},
    {412, "sound/B7B_BKBOSS.mlt"},  {310, "sound/B7C_EGGBOSS.mlt"},
    {411, "sound/B7C_EGGBOSS.mlt"}, {511, "sound/B7C_EGGBOSS.mlt"},
    {410, "sound/B7D_GUNBOSS.mlt"}, {510, "sound/B7D_GUNBOSS.mlt"},
    {611, "sound/B7E_LASTGUN.mlt"}, {613, "sound/B7E_LASTGUN.mlt"},
    {618, "sound/B7E_LASTGUN.mlt"}, {612, "sound/B7F_LASTEGG.mlt"},
    {614, "sound/B7F_LASTEGG.mlt"}, {615, "sound/B7F_LASTEGG.mlt"},
    {610, "sound/B80_LASTBK.mlt"},  {616, "sound/B80_LASTBK.mlt"},
    {617, "sound/B80_LASTBK.mlt"},  {710, "sound/B81_FINALDOOM.mlt"},
    {800, "sound/B78_BASE.mlt"},    {801, "sound/B78_BASE.mlt"},
    {802, "sound/B78_BASE.mlt"},    {-1, ""},
};

/* Unless the reverb is already off: removes the effect from the library's aux bus A and attempts
 * a locked frame update. The same statements are in AudioGCN's destructor, LoadBank, ReleaseBank
 * and StopAll. */
inline void AudioGCNReverb::TurnOff() {
    if (m_active) {
        gcaxSndDisableAuxAEffect();
        gcaxSndUpdateLockedEx(2);
        field_0x1 = 0;
        field_0x2 = 0;
        m_active = false;
    }
}

/* Sets up the SDK's sound libraries and the sound library with a work area of 0xE1000 bytes. When
 * the library's setup returns 0, it takes the eight players and selects mono output if the
 * console's sound mode is mono (OSGetSoundMode returns OS_SOUND_MODE_MONO) and stereo otherwise.
 * The reverb is put on in every case. The work area's allocation is not checked, gcaxSndInit
 * returns 0 in every case, and the eight gcaxSndOpenPlayer results are ignored (it leaves a handle
 * untouched when none is free or the library is not set up), so normal use requires a valid work
 * area and all eight players' handles. */
AudioGCN::AudioGCN() {
    ARInit(s_aramStack, 4);
    ARQInit();
    AIInit(NULL);
    AXInit();
    MIXInit();
    AXRegisterCallback(gcaxSndAxCallback);

    m_work = AllocateMemory(0xE1000, HEAP_ETC);
    if (gcaxSndInit(m_work, 0, 0) == 0) {
        for (s8 i = 0; i < AUDIO_GCN_PLAYERS; i++) {
            gcaxSndOpenPlayer(&m_players[i]);
        }

        if (OSGetSoundMode() == OS_SOUND_MODE_MONO) {
            ChangeSoundMode(SOUND_MODE_MONO);
        } else {
            ChangeSoundMode(SOUND_MODE_STEREO);
        }
    }
    m_reverb.TurnOn();
}

/* Takes the reverb off, shuts the sound library down, releases its work area and shuts the SDK's
 * mixer and AX down. */
AudioGCN::~AudioGCN() {
    m_reverb.TurnOff();
    gcaxSndQuit();
    if (m_work) {
        FreeMemory(m_work);
        m_work = NULL;
    }
    MIXQuit();
    AXQuit();
}

/* Reads the bank list file at path and loads its banks into the sound library. Returns false when
 * path is null, when the file cannot be read, when the library gives no load request (it is not
 * set up, or none is free) or when loading the banks (gcaxSndLoadBankList) reports an error, and
 * true otherwise: an error from gcaxSndSetLoadData only skips the load and is not kept. Once the
 * file has been read, the load request (when one was taken) and the file's buffer are released in
 * every case. */
bool AudioGCN::LoadBankFile(const char *path) {
    if (!path) {
        return false;
    }

    u32 size;
    void *load = NULL;
    void *file = FileManager::Instance()->Load(path, &size);
    if (!file) {
        return false;
    }

    /* Unsigned: the original tests it with an unsigned comparison at the end. */
    u32 error = gcaxSndOpenLoad(&load);
    if (error == 0) {
        if (gcaxSndSetLoadData(load, static_cast<u8 *>(file), size,
                               reinterpret_cast<GcaxCallback>(static_cast<std::intptr_t>(-1)),
                               NULL) == 0) {
            error = gcaxSndLoadBankList(load);
        }
    }
    if (load) {
        gcaxSndCloseLoad(load);
    }
    FreeMemory(file);

    if (error != 0) {
        return false;
    }
    return true;
}

/* Loads the bank file of kind: BANK_SYSTEM, BANK_COMMON, BANK_WEAPONS, and BANK_ENEMY name one file
 * each, BANK_SHADOW..BANK_SUBDARK take the "_J" file in the JP area and the "_E" file otherwise,
 * and BANK_STAGE takes the file that s_stageBanks lists for stageNumber (none when the stage is not
 * listed). Other kinds load nothing. The reverb is taken off before the load and put on after it.
 * Returns LoadBankFile's result, or false when nothing was loaded. */
bool AudioGCN::LoadBank(int kind, int stageNumber) {
    m_reverb.TurnOff();

    bool loaded = false;
    switch (kind) {
    case BANK_SYSTEM:
        loaded = LoadBankFile("sound/B0_SYSTEM.mlt");
        break;
    case BANK_COMMON:
        loaded = LoadBankFile("sound/B1_COMMON.mlt");
        break;
    case BANK_WEAPONS:
        loaded = LoadBankFile("sound/B2_WEAPONS.mlt");
        break;
    case BANK_SHADOW:
        if (g_gameState.buildSettings.area == AREA_JP) {
            loaded = LoadBankFile("sound/B3_SHADOW_J.mlt");
        } else {
            loaded = LoadBankFile("sound/B3_SHADOW_E.mlt");
        }
        break;
    case BANK_SUBHERO:
        if (g_gameState.buildSettings.area == AREA_JP) {
            loaded = LoadBankFile("sound/B4_SUBHERO_J.mlt");
        } else {
            loaded = LoadBankFile("sound/B4_SUBHERO_E.mlt");
        }
        break;
    case BANK_SUBDARK:
        if (g_gameState.buildSettings.area == AREA_JP) {
            loaded = LoadBankFile("sound/B5_SUBDARK_J.mlt");
        } else {
            loaded = LoadBankFile("sound/B5_SUBDARK_E.mlt");
        }
        break;
    case BANK_ENEMY:
        loaded = LoadBankFile("sound/B6_ENEMY.mlt");
        break;
    case BANK_STAGE:
        for (int i = 0; s_stageBanks[i].stageNumber != -1; i++) {
            if (stageNumber == s_stageBanks[i].stageNumber) {
                loaded = LoadBankFile(s_stageBanks[i].path);
                break;
            }
        }
        break;
    }

    m_reverb.TurnOn();
    return loaded;
}

/* Takes the reverb off and returns false; kind is not read. */
bool AudioGCN::ReleaseBank(int kind) {
    m_reverb.TurnOff();
    return false;
}

/* Starts a sound. On players 3 to 7 it starts song of bank; on players 0 to 2 it plays a note at
 * full velocity on channel. The note priority is 15 when priority is 3, 2 when it is 2 and 1
 * otherwise. range is not read. */
void AudioGCN::PlayVoice(s8 bank, s8 song, u8 priority, s8 player, s8 channel, float range) {
    s8 notePriority;
    if (priority == 3) {
        notePriority = 15;
    } else if (priority == 2) {
        notePriority = 2;
    } else {
        notePriority = 1;
    }

    if (player >= AUDIO_GCN_FIRST_SEQUENCE_PLAYER) {
        gcaxSndStartSequence(m_players[player], bank, song, notePriority);
    } else {
        GcaxMidiMessage msg;
        gcaxSndBuildMidiMessage(m_players[player], &msg, channel | GCAX_MIDI_NOTE_ON, AUDIO_GCN_KEY,
                                127);
        gcaxSndSendMidiMessage(m_players[player], &msg, notePriority);
    }
}

void AudioGCN::PlayVoice(s8 bank, s8 song, s8 player, s8 channel, const RwV3d *position,
                         float range) {}

void AudioGCN::ContinueVoice(s8 bank, s8 song, s8 player, s8 channel, const RwV3d *position,
                             float range) {}

/* Stops a sound: the sequence of players 3 to 7, the note of channel on players 0 to 2. */
void AudioGCN::StopVoice(s8 player, s8 channel) {
    if (player >= AUDIO_GCN_FIRST_SEQUENCE_PLAYER) {
        gcaxSndStopSequence(m_players[player]);
    } else {
        GcaxMidiMessage msg;
        gcaxSndBuildMidiMessage(m_players[player], &msg, channel | GCAX_MIDI_NOTE_OFF,
                                AUDIO_GCN_KEY, 0);
        gcaxSndSendMidiMessage(m_players[player], &msg, 0);
    }
}

/* Takes the reverb off and then attempts the library's locked frame update
 * (gcaxSndUpdateLocked). */
void AudioGCN::StopAll() {
    m_reverb.TurnOff();
    gcaxSndUpdateLocked();
}

/* Sets a sound's volume. Players 3 to 7 take volume as it is, with a fade time of 0. On players
 * 0 to 2 the channel's volume controller is set to volume + 100 limited to 1 through 127, after a
 * positive volume has been scaled by 0.2126 (which maps 127 to 27) and truncated to a signed
 * byte. The sum is held and limited in a 16-bit variable, as the original compares it. */
void AudioGCN::SetVoiceVolume(s8 volume, s8 player, s8 channel) {
    if (player >= AUDIO_GCN_FIRST_SEQUENCE_PLAYER) {
        gcaxSndFadeVolume(m_players[player], volume, 0);
    } else {
        s16 value = volume;
        if (value > 0) {
            value = (s8)(0.2126f * volume);
        }
        value += 100;
        if (value < 1) {
            value = 1;
        }
        if (value > 127) {
            value = 127;
        }

        GcaxMidiMessage msg;
        gcaxSndBuildMidiMessage(m_players[player], &msg, channel | GCAX_MIDI_CONTROL_CHANGE,
                                GCAX_MIDI_CC_VOLUME, (s8)value);
        gcaxSndSendMidiMessage(m_players[player], &msg, 0);
    }
}

/* Sets a sound's pan. Players 3 to 7 pass it to fn_8043EF48, which does nothing. On players 0 to
 * 2 the channel's pan controller is set to 0.5 * pan + 64, truncated to a signed byte and then
 * limited to 0 through 127 in a 16-bit variable (the original tests its sign as 16 bits). */
void AudioGCN::SetVoicePan(s8 pan, s8 player, s8 channel) {
    if (player >= AUDIO_GCN_FIRST_SEQUENCE_PLAYER) {
        fn_8043EF48(m_players[player], pan, 0);
    } else {
        s16 value = (s8)(0.5f * pan + 64.0f);
        if (value > 127) {
            value = 127;
        } else if (value < 0) {
            value = 0;
        }

        GcaxMidiMessage msg;
        gcaxSndBuildMidiMessage(m_players[player], &msg, channel | GCAX_MIDI_CONTROL_CHANGE,
                                GCAX_MIDI_CC_PAN, (s8)value);
        gcaxSndSendMidiMessage(m_players[player], &msg, 0);
    }
}

/* On players 0 to 2, sets the channel's GCAX_MIDI_CC_SURROUND_REAR (0x3F) controller to
 * 0.5 * value + 64, converted and limited as in SetVoicePan. Nothing on players 3 to 7. */
void AudioGCN::fn_801F2300(s8 value, s8 player, s8 channel) {
    if (player < AUDIO_GCN_FIRST_SEQUENCE_PLAYER) {
        s16 scaled = (s8)(0.5f * value + 64.0f);
        if (scaled > 127) {
            scaled = 127;
        } else if (scaled < 0) {
            scaled = 0;
        }

        GcaxMidiMessage msg;
        gcaxSndBuildMidiMessage(m_players[player], &msg, channel | GCAX_MIDI_CONTROL_CHANGE,
                                GCAX_MIDI_CC_SURROUND_REAR, (s8)scaled);
        gcaxSndSendMidiMessage(m_players[player], &msg, 0);
    }
}

/* On players 0 to 2, sets the channel's GCAX_MIDI_CC_SURROUND_PAN (0x3E) controller to value.
 * Nothing on players 3 to 7. The value is held in a 16-bit variable, like the controller values of
 * the three functions above. */
void AudioGCN::SetVoiceRear(s8 rear, s8 player, s8 channel) {
    if (player < AUDIO_GCN_FIRST_SEQUENCE_PLAYER) {
        s16 data = rear;

        GcaxMidiMessage msg;
        gcaxSndBuildMidiMessage(m_players[player], &msg, channel | GCAX_MIDI_CONTROL_CHANGE,
                                GCAX_MIDI_CC_SURROUND_PAN, data);
        gcaxSndSendMidiMessage(m_players[player], &msg, 0);
    }
}

/* Centres a sound: pan 0 and, when g_gameState.soundMode.mode is SOUND_MODE_SURROUND, first
 * GCAX_MIDI_CC_SURROUND_PAN (0x3E) with value 0 (SetVoiceRear). */
void AudioGCN::ResetVoicePan(s8 player, s8 channel) {
    if (g_gameState.soundMode.mode == SOUND_MODE_SURROUND) {
        SetVoiceRear(0, player, channel);
        SetVoicePan(0, player, channel);
    } else {
        SetVoicePan(0, player, channel);
    }
}

/* Sets a sound's pitch, limited to -0x4000 through 0x3FFF. Players 3 to 7 take it as their pitch
 * shift, with a fade time of 0. Players 0 to 2 get a pitch bend message whose first data byte is
 * the low seven bits of pitch + 0x4000 and whose second is that sum shifted right by eight bits.
 */
void AudioGCN::SetVoicePitch(s16 pitch, s8 player, s8 channel) {
    if (pitch > 0x3FFF) {
        pitch = 0x3FFF;
    } else if (pitch < -0x4000) {
        pitch = -0x4000;
    }

    if (player >= AUDIO_GCN_FIRST_SEQUENCE_PLAYER) {
        /* Matching workaround: an s32 between two s16. The original extends the value once more for
         * the call (extsh at USA 0x801F218C), and so does the RC1 prototype (disc ID GUPP8P,
         * 0x801EF2D8). With pitch itself as the argument the instruction is missing. Revisit when
         * the original type of the argument or of the declared parameter is known. */
        s32 steps = pitch;
        gcaxSndFadePitch(m_players[player], steps, 0);
    } else {
        s16 bend = pitch + 0x4000;
        GcaxMidiMessage msg;
        gcaxSndBuildMidiMessage(m_players[player], &msg, channel | GCAX_MIDI_PITCH_BEND,
                                bend & 0x7F, bend >> 8);
        gcaxSndSendMidiMessage(m_players[player], &msg, 0);
    }
}

/* Pauses a sound: the sequence of players 3 to 7; on players 0 to 2 it sets the volume -128
 * instead. */
void AudioGCN::PauseVoice(s8 player, s8 channel) {
    if (player >= AUDIO_GCN_FIRST_SEQUENCE_PLAYER) {
        gcaxSndPausePlayer(m_players[player]);
    } else {
        SetVoiceVolume(-128, player, channel);
    }
}

void AudioGCN::PauseAll() {}

/* Resumes a paused sound: the sequence of players 3 to 7; on players 0 to 2 it sets the volume
 * again. */
void AudioGCN::ResumeVoice(s8 volume, s8 player, s8 channel) {
    if (player >= AUDIO_GCN_FIRST_SEQUENCE_PLAYER) {
        gcaxSndResumePlayer(m_players[player]);
    } else {
        SetVoiceVolume(volume, player, channel);
    }
}

void AudioGCN::ResumeAll() {}

/* Resets all channels of all players in the library, then, for every channel of every player,
 * centres it (ResetVoicePan) and queues a message on the player that the library ignores. */
void AudioGCN::Reset() {
    gcaxSndResetAllChannels();
    for (s8 player = 0; player < AUDIO_GCN_PLAYERS; player++) {
        for (s8 channel = 0; channel < AUDIO_GCN_CHANNELS; channel++) {
            ResetVoicePan(player, channel);

            //! @bug This controller number is passed as the status byte. gcaxSndProcessMidiEvents
            //! has no case for status 0x70 (0x79 without the channel bits), so nothing happens.
            GcaxMidiMessage msg;
            gcaxSndBuildMidiMessage(m_players[player], &msg, GCAX_MIDI_CC_RESET_ALL_CONTROLLERS, 0);
            gcaxSndSendMidiMessage(m_players[player], &msg, 0);
        }
    }
}

/* Selects the sound that channel of player plays: the bank controller, then a program change. */
void AudioGCN::SetVoiceTone(s8 player, s8 channel, s8 bank, s8 program) {
    GcaxMidiMessage msg;
    gcaxSndBuildMidiMessage(m_players[player], &msg, channel | GCAX_MIDI_CONTROL_CHANGE,
                            GCAX_MIDI_CC_BANK_LSB, bank);
    gcaxSndSendMidiMessage(m_players[player], &msg, 0);

    gcaxSndBuildMidiMessage(m_players[player], &msg, channel | GCAX_MIDI_PROGRAM_CHANGE, program);
    gcaxSndSendMidiMessage(m_players[player], &msg, 0);
}

/* Selects the output mode, a SoundMode; other values change nothing. For SOUND_MODE_SURROUND the
 * mixer and the library's mix stay stereo and AX is set to Dolby Pro Logic II. The console's sound
 * mode overrides the request: when OSGetSoundMode returns OS_SOUND_MODE_MONO, every mode becomes
 * SOUND_MODE_MONO, and when it returns OS_SOUND_MODE_STEREO, SOUND_MODE_MONO becomes
 * SOUND_MODE_STEREO. */
void AudioGCN::ChangeSoundMode(int mode) {
    if (OSGetSoundMode() == OS_SOUND_MODE_MONO) {
        mode = SOUND_MODE_MONO;
    }
    if (OSGetSoundMode() == OS_SOUND_MODE_STEREO && mode == SOUND_MODE_MONO) {
        mode = SOUND_MODE_STEREO;
    }

    switch (mode) {
    case SOUND_MODE_MONO:
        MIXSetSoundMode(MIX_SOUND_MODE_MONO);
        gcaxSndSetMixMode(GCAX_MIX_MODE_MONO);
        gcaxSndSetSurroundMode(0);
        break;
    case SOUND_MODE_STEREO:
        MIXSetSoundMode(MIX_SOUND_MODE_STEREO);
        gcaxSndSetMixMode(GCAX_MIX_MODE_STEREO);
        gcaxSndSetSurroundMode(0);
        break;
    case SOUND_MODE_SURROUND:
        MIXSetSoundMode(MIX_SOUND_MODE_STEREO);
        gcaxSndSetMixMode(GCAX_MIX_MODE_STEREO);
        gcaxSndSetSurroundMode(1);
        break;
    }
}

void AudioGCNReverb::Reset() {
    SetField0x1(0);
}

/* Unless the reverb is already on: puts the library's high-quality reverb on aux bus A and
 * attempts a locked frame update. */
void AudioGCNReverb::TurnOn() {
    if (!m_active) {
        gcaxSndEnableAuxAReverb(0, 0);
        Reset();
        gcaxSndUpdateLockedEx(2);
        field_0x1 = 0;
        field_0x2 = 0;
        m_active = true;
    }
}
