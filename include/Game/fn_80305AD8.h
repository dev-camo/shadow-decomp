#ifndef GAME_FN_80305AD8_H
#define GAME_FN_80305AD8_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The rumble option at 0x7C of lbl_8057D6A0 (placeholder name after its initializer; the original
 * type is unknown). */
struct UnkRumbleOption_80305AD8 {
    /* Returns enabled. Matching workaround: an inferred inline member (name inferred), of which no
     * copy is known. Vibration::Manager::IsValidPad (USA (GUPE8P) 0x8034B214) tests it and stays a
     * call in its own file (0x8034AF6C and 0x8034B0EC), which the compiler does only to a function
     * that contains a call that could be expanded as well. Revisit when a release with a
     * copy turns up. */
    bool IsEnabled() const {
        return enabled;
    }

    /* bool inferred: UnkObject_800BB74C::fn_801E51E4 and the options screen copy it to the bool
     * UnkRecord_801E51E4::field_0xC without normalising it. */
    /* 0x0 */ bool enabled;
    /* AdvReal::MemoryCheck::Phase sets it to 1 when fn_802E4784 returns true at the end of its
     * check, otherwise to 0 (meaning unknown). */
    /* 0x1 */ u8 field_0x1;
    /* 0x2 */ u8 field_0x2;
};
CHECK_SIZEOF(UnkRumbleOption_80305AD8, 0x3);

/* The sound mode option at 0x78 of lbl_8057D6A0 (placeholder name after its initializer; the
 * original type is unknown). */
struct UnkSoundModeOption_80305B34 {
    /* Returns mode. Matching workaround: an inferred inline member (name inferred), of which no
     * copy is known. The sound slot's GetOffsetVolume (USA (GUPE8P) 0x801D93FC) reads it and stays
     * a call in its own file (0x801D8A1C and 0x801D8BF4), which the compiler does only to a
     * function that contains a call that could be expanded as well or that has more than 30
     * statements. This one has 30, so one more statement in the original would explain the calls
     * too. Revisit when a release with a copy turns up. */
    s32 GetMode() const {
        return mode;
    }

    /* 0 = stereo, 1 = mono (inferred from OSGetSoundMode and OSSetSoundMode); other units also
     * test for 2. */
    /* 0x0 */ s32 mode;
};
CHECK_SIZEOF(UnkSoundModeOption_80305B34, 0x4);

extern "C" {
void fn_80305B88(UnkSoundModeOption_80305B34 *self, s32 mode);
void fn_80305B34(UnkSoundModeOption_80305B34 *self);
/* enabled is a bool (inferred: the options menu passes a comparison result without narrowing it
 * to a byte). */
void fn_80305AF0(UnkRumbleOption_80305AD8 *self, bool enabled);
void fn_80305AD8(UnkRumbleOption_80305AD8 *self);
}

#endif
