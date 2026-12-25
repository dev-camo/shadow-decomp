#ifndef GAME_AUDIOGCN_H
#define GAME_AUDIOGCN_H

#include "Game/IAudio.h"
#include "layout_check.h"

/* The state of the reverb effect that AudioGCN keeps on the sound library's aux bus A (placeholder
 * class name, after its first function; the member names are inferred). */
class UnkReverb_801F1E24 {
  public:
    UnkReverb_801F1E24() {
        m_active = false;
        field_0x1 = 0;
        field_0x2 = 0;
    }
    void fn_801F1E24();
    void fn_801F1E88();
    /* Inferred helper with an inferred name (defined in Game/AudioGCN.cpp); the original has no
     * out-of-line copy of it. */
    inline void TurnOff();
    /* Sets field_0x1 and keeps its old value in field_0x2. Matching workaround: an inferred inline
     * member (name inferred). fn_801F1E24 calls fn_801F1E88 (USA (GUPE8P) 0x801F1E54), although the
     * compiler expands a function of that size unless it contains a call that could be expanded as
     * well. Revisit when a release with a copy turns up. */
    void SetField0x1(u8 value) {
        field_0x2 = field_0x1;
        field_0x1 = value;
    }

    /* 0x0 */ bool m_active; /* the effect is on the bus */
    /* 0x1 */ u8 field_0x1;
    /* 0x2 */ u8 field_0x2; /* fn_801F1E88 moves field_0x1 here */
};
CHECK_SIZEOF(UnkReverb_801F1E24, 0x3);

/* AudioGCN (class name from RTTI, base IAudio): the sound back end that AudioManager::Initialize
 * creates with new (0x2C bytes). It drives the sound library through eight of its sequence players.
 * The functions that take a player and a channel treat players 3 to 7 as whole sequences, which
 * they control through the library's player functions, and players 0 to 2 as sixteen MIDI channels
 * each, to which they send MIDI messages (see Game/AudioGCN.cpp). The member names are inferred. */
class AudioGCN : public IAudio {
  public:
    AudioGCN();
    virtual ~AudioGCN();
    virtual bool fn_801F29D4(const char *path);
    virtual bool fn_801F2770(int kind, int stage);
    virtual bool fn_801F271C(int kind);
    virtual void fn_801F266C(s8 bank, s8 song, u8 arg3, s8 player, s8 channel, float arg6);
    virtual void fn_801F2668();
    virtual void fn_801F2664();
    virtual void fn_801F25E8(s8 player, s8 channel);
    virtual void fn_801F2594();
    virtual void fn_801F24A4(s8 volume, s8 player, s8 channel);
    virtual void fn_801F23C4(s8 pan, s8 player, s8 channel);
    virtual void fn_801F2300(s8 value, s8 player, s8 channel);
    virtual void fn_801F2298(s8 value, s8 player, s8 channel);
    virtual void fn_801F21F8(s8 player, s8 channel);
    virtual void fn_801F214C(s16 pitch, s8 player, s8 channel);
    virtual void fn_801F1F60(s8 player, s8 channel, s8 bank, s8 program);
    virtual void fn_801F1FF4();
    virtual void fn_801F1E9C(int mode);
    virtual void fn_801F20F4(s8 player, s8 channel);
    virtual void fn_801F20F0();
    virtual void fn_801F20A4(s8 volume, s8 player, s8 channel);
    virtual void fn_801F20A0();

    /* The sound library's work area (0xE1000 bytes). */
    /* 0x04 */ void *m_work;
    /* The library's handles of the eight players (the constructor does not check that each one
     * was obtained; see there). */
    /* 0x08 */ void *m_players[8];
    /* 0x28 */ UnkReverb_801F1E24 m_reverb;
};
CHECK_SIZEOF(AudioGCN, 0x2C);

#endif
