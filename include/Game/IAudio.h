#ifndef GAME_IAUDIO_H
#define GAME_IAUDIO_H

#include <dolphin/types.h>

/* IAudio (class name from RTTI; no base class): the interface of the sound back end that the audio
 * manager keeps in m_audio (an AudioGCN, created in AudioManager::Initialize). The destructor and
 * the three empty virtual functions are inline: Game/AudioManagerTask.cpp emits weak copies of them
 * and of the vtable, and those are the copies the linker kept (USA (GUPE8P) 0x8053CE40 for the
 * vtable). AudioGCN's vtable points to the three empty functions, and its constructor stores this
 * vtable first. Method names are inferred from AudioGCN's overrides and AudioManager's callers;
 * empty virtuals and the uncalled fn_801F2300 keep placeholder names. The functions that address
 * one voice take the two numbers of a sound slot's voice as player and channel (names inferred from
 * AudioGCN's use of them). AudioGCN indexes its players with player and ORs channel into MIDI
 * status bytes without a check or mask, so callers must pass a player from 0 to 7 and a channel
 * from 0 to 15. The bool results are inferred: AudioGCN returns 0 or 1 and the audio manager
 * ignores the results. */
class IAudio {
  public:
    /* Bank slots passed to LoadBank and ReleaseBank (names inferred from AudioGCN::LoadBank's
     * .mlt file names). */
    enum BankKind {
        BANK_SYSTEM = 0,
        BANK_COMMON = 1,
        BANK_WEAPONS = 2,
        BANK_SHADOW = 3,
        BANK_SUBHERO = 4,
        BANK_SUBDARK = 5,
        BANK_ENEMY = 6,
        BANK_STAGE = 7
    };

    virtual ~IAudio() {}
    virtual void fn_801D690C() {}
    virtual void fn_801D6910() {}
    /* Called by AudioManager::Exec after the sound slots' frame update. */
    virtual void fn_801D6090() {}
    virtual bool LoadBankFile(const char *path) = 0;
    /* AudioManager::SetStageSE calls it for kinds BANK_COMMON through BANK_STAGE with the stage's
     * number, LoadCommonSE with BANK_SYSTEM and 0. */
    virtual bool LoadBank(int kind, int stageNumber) = 0;
    /* AudioManager::EndStageSE calls it for kinds BANK_COMMON through BANK_STAGE, ReleaseCommonSE
     * with BANK_SYSTEM. */
    virtual bool ReleaseBank(int kind) = 0;
    virtual void PlayVoice(s8 bank, s8 song, u8 priority, s8 player, s8 channel, float range) = 0;
    virtual void fn_801F2668() = 0;
    virtual void fn_801F2664() = 0;
    virtual void StopVoice(s8 player, s8 channel) = 0;
    /* AudioManager::StopAll calls it after it has stopped every sound slot. */
    virtual void StopAll() = 0;
    virtual void SetVoiceVolume(s8 volume, s8 player, s8 channel) = 0;
    virtual void SetVoicePan(s8 pan, s8 player, s8 channel) = 0;
    virtual void fn_801F2300(s8 value, s8 player, s8 channel) = 0;
    virtual void SetVoiceRear(s8 rear, s8 player, s8 channel) = 0;
    virtual void ResetVoicePan(s8 player, s8 channel) = 0;
    virtual void SetVoicePitch(s16 pitch, s8 player, s8 channel) = 0;
    virtual void SetVoiceTone(s8 player, s8 channel, s8 bank, s8 program) = 0;
    /* AudioManager::ResetSE calls it before it resets the sound slots. */
    virtual void Reset() = 0;
    /* Called by AudioManager::ChangeSoundMode with its argument, which it also passes to
     * IsndADX::ChangeSoundMode. */
    virtual void ChangeSoundMode(int mode) = 0;
    /* Called for the sound slots that AudioManager::SetPause pauses. */
    virtual void PauseVoice(s8 player, s8 channel) = 0;
    virtual void fn_801F20F0() = 0;
    /* Called for the paused sound slots with their volume when the sounds resume
     * (AudioManager::ReleasePause). */
    virtual void ResumeVoice(s8 volume, s8 player, s8 channel) = 0;
    virtual void fn_801F20A0() = 0;
};

#endif
