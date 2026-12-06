#ifndef GAME_IAUDIO_H
#define GAME_IAUDIO_H

#include <dolphin/types.h>

/* IAudio (class name from RTTI; no base class): the interface of the sound back end that the audio
 * manager keeps at its word 0 (an AudioGCN, created in fn_801D6858). The destructor and the three
 * empty virtual functions are inline: Game/AudioManagerTask.cpp emits weak copies of them and of
 * the vtable, and those are the copies the linker kept (USA 0x8053CE40 for the vtable). AudioGCN's
 * vtable points to the three empty functions, and its constructor stores this vtable first. The
 * pure virtual functions carry the placeholder names of AudioGCN's overrides; the parameters are
 * known only where the audio manager passes them (the voice functions take the two numbers of a
 * sound slot's voice as high and low), and the void returns are inferred. */
class IAudio {
  public:
    virtual ~IAudio() {}
    virtual void fn_801D690C() {}
    virtual void fn_801D6910() {}
    /* Called by fn_801D5ED0 after the sound slots' frame update. */
    virtual void fn_801D6090() {}
    virtual void fn_801F29D4() = 0;
    /* fn_801D6340 calls it for kinds 1 to 7 with its third argument, fn_801D6644 with 0 and 0. */
    virtual void fn_801F2770(int kind, int arg2) = 0;
    /* fn_801D615C calls it for kinds 1 to 7, fn_801D658C with 0. */
    virtual void fn_801F271C(int kind) = 0;
    virtual void fn_801F266C(s8 arg1, s8 arg2, u8 arg3, s8 high, s8 low, float arg6) = 0;
    virtual void fn_801F2668() = 0;
    virtual void fn_801F2664() = 0;
    virtual void fn_801F25E8(s8 high, s8 low) = 0;
    /* fn_801D4C5C calls it after it has stopped every sound slot. */
    virtual void fn_801F2594() = 0;
    virtual void fn_801F24A4(s8 volume, s8 high, s8 low) = 0;
    virtual void fn_801F23C4(s8 pan, s8 high, s8 low) = 0;
    virtual void fn_801F2300() = 0;
    virtual void fn_801F2298(s8 rear, s8 high, s8 low) = 0;
    virtual void fn_801F21F8(s8 high, s8 low) = 0;
    virtual void fn_801F214C(s16 pitch, s8 high, s8 low) = 0;
    virtual void fn_801F1F60(s8 high, s8 low, s8 arg3, s8 arg4) = 0;
    /* Called just before every sound slot is given its voice (fn_801D6858, fn_801D6644,
     * fn_801D615C, fn_801D6340). */
    virtual void fn_801F1FF4() = 0;
    /* Called by fn_801D4D0C with its argument, which it also passes to fn_801D763C. */
    virtual void fn_801F1E9C(int mono) = 0;
    /* Called for the sound slots that fn_801D4FBC pauses. */
    virtual void fn_801F20F4(s8 high, s8 low) = 0;
    virtual void fn_801F20F0() = 0;
    /* Called for the paused sound slots with their volume when the sounds resume (fn_801D4EA0). */
    virtual void fn_801F20A4(s8 volume, s8 high, s8 low) = 0;
    virtual void fn_801F20A0() = 0;
};

#endif
