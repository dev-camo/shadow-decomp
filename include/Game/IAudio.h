#ifndef GAME_IAUDIO_H
#define GAME_IAUDIO_H

#include <dolphin/types.h>

/* IAudio (class name from RTTI; no base class): the interface of the sound back end that the audio
 * manager keeps in m_audio (an AudioGCN, created in AudioManager::Initialize). The destructor and
 * the three empty virtual functions are inline: Game/AudioManagerTask.cpp emits weak copies of them
 * and of the vtable, and those are the copies the linker kept (USA (GUPE8P) 0x8053CE40 for the
 * vtable). AudioGCN's vtable points to the three empty functions, and its constructor stores this
 * vtable first. The pure virtual functions carry the placeholder names of AudioGCN's overrides, and
 * their parameters and results are those of the overrides (Game/AudioGCN.cpp describes each one).
 * The functions that address one voice take the two numbers of a sound slot's voice as player and
 * channel (names inferred from AudioGCN's use of them). AudioGCN indexes its players with player
 * and ORs channel into MIDI status bytes without a check or mask, so callers must pass a player
 * from 0 to 7 and a channel from 0 to 15. The bool results are inferred: AudioGCN returns 0 or 1
 * and the audio manager ignores the results. */
class IAudio {
  public:
    virtual ~IAudio() {}
    virtual void fn_801D690C() {}
    virtual void fn_801D6910() {}
    /* Called by AudioManager::Exec after the sound slots' frame update. */
    virtual void fn_801D6090() {}
    virtual bool fn_801F29D4(const char *path) = 0;
    /* AudioManager::SetStageSE calls it for kinds 1 to 7 with the stage's ID, LoadCommonSE with 0
     * and 0. */
    virtual bool fn_801F2770(int kind, int stage) = 0;
    /* AudioManager::EndStageSE calls it for kinds 1 to 7, ReleaseCommonSE with 0. */
    virtual bool fn_801F271C(int kind) = 0;
    virtual void fn_801F266C(s8 bank, s8 song, u8 arg3, s8 player, s8 channel, float arg6) = 0;
    virtual void fn_801F2668() = 0;
    virtual void fn_801F2664() = 0;
    virtual void fn_801F25E8(s8 player, s8 channel) = 0;
    /* AudioManager::StopAll calls it after it has stopped every sound slot. */
    virtual void fn_801F2594() = 0;
    virtual void fn_801F24A4(s8 volume, s8 player, s8 channel) = 0;
    virtual void fn_801F23C4(s8 pan, s8 player, s8 channel) = 0;
    virtual void fn_801F2300(s8 value, s8 player, s8 channel) = 0;
    virtual void fn_801F2298(s8 value, s8 player, s8 channel) = 0;
    virtual void fn_801F21F8(s8 player, s8 channel) = 0;
    virtual void fn_801F214C(s16 pitch, s8 player, s8 channel) = 0;
    virtual void fn_801F1F60(s8 player, s8 channel, s8 bank, s8 program) = 0;
    /* AudioManager::ResetSE calls it before it resets the sound slots. */
    virtual void fn_801F1FF4() = 0;
    /* Called by AudioManager::ChangeSoundMode with its argument, which it also passes to
     * IsndADX::ChangeSoundMode. */
    virtual void fn_801F1E9C(int mode) = 0;
    /* Called for the sound slots that AudioManager::SetPause pauses. */
    virtual void fn_801F20F4(s8 player, s8 channel) = 0;
    virtual void fn_801F20F0() = 0;
    /* Called for the paused sound slots with their volume when the sounds resume
     * (AudioManager::ReleasePause). */
    virtual void fn_801F20A4(s8 volume, s8 player, s8 channel) = 0;
    virtual void fn_801F20A0() = 0;
};

#endif
