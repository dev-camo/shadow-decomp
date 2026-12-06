#ifndef GAME_AUDIOGCN_H
#define GAME_AUDIOGCN_H

#include "Game/IAudio.h"
#include "layout_check.h"

/* AudioGCN (class name from RTTI, base IAudio): the sound back end that fn_801D6858 creates with new
 * (0x2C bytes) and its constructor at USA 0x801F2B48. Only what the audio manager needs is declared
 * here: the constructor and the overrides, whose vtable is at USA 0x8053E324; the members after the
 * vtable pointer are not recovered. */
class AudioGCN : public IAudio {
  public:
    AudioGCN();
    virtual ~AudioGCN();
    virtual void fn_801F29D4();
    virtual void fn_801F2770(int kind, int arg2);
    virtual void fn_801F271C(int kind);
    virtual void fn_801F266C(s8 arg1, s8 arg2, u8 arg3, s8 high, s8 low, float arg6);
    virtual void fn_801F2668();
    virtual void fn_801F2664();
    virtual void fn_801F25E8(s8 high, s8 low);
    virtual void fn_801F2594();
    virtual void fn_801F24A4(s8 volume, s8 high, s8 low);
    virtual void fn_801F23C4(s8 pan, s8 high, s8 low);
    virtual void fn_801F2300();
    virtual void fn_801F2298(s8 rear, s8 high, s8 low);
    virtual void fn_801F21F8(s8 high, s8 low);
    virtual void fn_801F214C(s16 pitch, s8 high, s8 low);
    virtual void fn_801F1F60(s8 high, s8 low, s8 arg3, s8 arg4);
    virtual void fn_801F1FF4();
    virtual void fn_801F1E9C(int mono);
    virtual void fn_801F20F4(s8 high, s8 low);
    virtual void fn_801F20F0();
    virtual void fn_801F20A4(s8 volume, s8 high, s8 low);
    virtual void fn_801F20A0();

    /* 0x04 */ u8 field_0x4[0x2C - 0x4];
};
CHECK_SIZEOF(AudioGCN, 0x2C);

#endif
