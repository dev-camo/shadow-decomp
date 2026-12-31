#ifndef GAME_SOUND_AUDIOGCN_H
#define GAME_SOUND_AUDIOGCN_H

#include "Game/Sound/IAudio.h"
#include "layout_check.h"

/* The state of the reverb effect that AudioGCN keeps on the sound library's aux bus A (class,
 * method, and member names inferred from AudioGCN's use of it). */
class AudioGCNReverb {
  public:
    AudioGCNReverb() {
        m_active = false;
        field_0x1 = 0;
        field_0x2 = 0;
    }
    void TurnOn();
    void Reset();
    /* Inferred helper with an inferred name (defined in AudioGCN.cpp); the original has no
     * out-of-line copy of it. */
    inline void TurnOff();
    /* Sets field_0x1 and keeps its old value in field_0x2. Matching workaround: an inferred inline
     * member (name inferred). TurnOn calls Reset (USA (GUPE8P) 0x801F1E54), although the compiler
     * expands a function of that size unless it contains a call that could be expanded as well.
     * Revisit when a release with a copy turns up. */
    void SetField0x1(u8 value) {
        field_0x2 = field_0x1;
        field_0x1 = value;
    }

    /* 0x0 */ bool m_active; /* the effect is on the bus */
    /* 0x1 */ u8 field_0x1;
    /* 0x2 */ u8 field_0x2; /* Reset moves field_0x1 here */
};
CHECK_SIZEOF(AudioGCNReverb, 0x3);

/* AudioGCN (class name from RTTI, base IAudio): the sound back end that AudioManager::Initialize
 * creates with new (0x2C bytes). It drives the sound library through eight of its sequence players.
 * The functions that take a player and a channel treat players 3 to 7 as whole sequences, which
 * they control through the library's player functions, and players 0 to 2 as sixteen MIDI channels
 * each, to which they send MIDI messages (see AudioGCN.cpp). The member and method names are
 * inferred. */
class AudioGCN : public IAudio {
  public:
    AudioGCN();
    virtual ~AudioGCN();
    virtual bool LoadBankFile(const char *path);
    virtual bool LoadBank(int kind, int stageNumber);
    virtual bool ReleaseBank(int kind);
    virtual void PlayVoice(s8 bank, s8 song, u8 priority, s8 player, s8 channel, float range);
    virtual void PlayVoice(s8 bank, s8 song, s8 player, s8 channel, const RwV3d *position,
                           float range);
    virtual void ContinueVoice(s8 bank, s8 song, s8 player, s8 channel, const RwV3d *position,
                               float range);
    virtual void StopVoice(s8 player, s8 channel);
    virtual void StopAll();
    virtual void SetVoiceVolume(s8 volume, s8 player, s8 channel);
    virtual void SetVoicePan(s8 pan, s8 player, s8 channel);
    virtual void fn_801F2300(s8 value, s8 player, s8 channel);
    virtual void SetVoiceRear(s8 rear, s8 player, s8 channel);
    virtual void ResetVoicePan(s8 player, s8 channel);
    virtual void SetVoicePitch(s16 pitch, s8 player, s8 channel);
    virtual void SetVoiceTone(s8 player, s8 channel, s8 bank, s8 program);
    virtual void Reset();
    virtual void ChangeSoundMode(int mode);
    virtual void PauseVoice(s8 player, s8 channel);
    virtual void PauseAll();
    virtual void ResumeVoice(s8 volume, s8 player, s8 channel);
    virtual void ResumeAll();

    /* The sound library's work area (0xE1000 bytes). */
    /* 0x04 */ void *m_work;
    /* The library's handles of the eight players (the constructor does not check that each one
     * was obtained; see there). */
    /* 0x08 */ void *m_players[8];
    /* 0x28 */ AudioGCNReverb m_reverb;
};
CHECK_SIZEOF(AudioGCN, 0x2C);

#endif
