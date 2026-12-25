#ifndef GAME_FN_80305AD8_H
#define GAME_FN_80305AD8_H

#include <dolphin/types.h>
#include "layout_check.h"

/* Three flags at 0x7C of g_gameState (name inferred): whether the controllers rumble, whether the
 * game may save, and a third one that only the North American Xbox release uses: its save check
 * sets it, and its load and save test it. */
struct OptionFlags {
    /* Returns isRumbleEnabled. Matching workaround: an inferred inline member (name inferred), of
     * which no copy is known. Vibration::Manager::IsValidPad (USA (GUPE8P) 0x8034B214) tests it and
     * stays a call in its own file (0x8034AF6C and 0x8034B0EC), which the compiler does only to a
     * function that contains a call that could be expanded as well. Revisit when a release with a
     * copy turns up. */
    bool IsRumbleEnabled() const {
        return isRumbleEnabled;
    }

    /* Turns the rumble on or off; turning it off stops all vibrations. enable is a bool (inferred:
     * the options menu passes a comparison result without narrowing it to a byte). */
    void SetRumbleEnabled(bool enable);
    /* Turns the rumble on and clears the other two flags. */
    void Init();

    /* The names of the members are inferred. */

    /* bool inferred: UnkObject_800BB74C::fn_801E51E4 and the options screen copy it to the bool
     * UnkRecord_801E51E4::field_0xC without normalising it. */
    /* 0x0 */ bool isRumbleEnabled;
    /* The options menu saves only while this is set. AdvReal::MemoryCheck stores the result of its
     * check of the memory card in it, loading or saving the data sets it, and a save that fails
     * clears it. */
    /* 0x1 */ bool canSave;
    /* 0x2 */ u8 field_0x2;
};
CHECK_SIZEOF(OptionFlags, 0x3);

/* The sound mode option at 0x78 of g_gameState (name inferred). */
struct SoundModeOption {
    /* Returns mode. Matching workaround: an inferred inline member (name inferred), of which no
     * copy is known. The sound slot's GetOffsetVolume (USA (GUPE8P) 0x801D93FC) reads it and stays
     * a call in its own file (0x801D8A1C and 0x801D8BF4), which the compiler does only to a
     * function that contains a call that could be expanded as well or that has more than 30
     * statements. This one has 30, so one more statement in the original would explain the calls
     * too. Revisit when a release with a copy turns up. */
    s32 GetMode() const {
        return mode;
    }

    /* Sets the console's sound mode, mono for 1 and stereo for any other value, and passes the mode
     * on to AudioManager::ChangeSoundMode. Does nothing when the mode stays the same. */
    void SetMode(s32 newMode);
    /* Takes the mode from the console's setting. */
    void Init();

    /* 0 = stereo, 1 = mono (inferred from OSGetSoundMode and OSSetSoundMode); other units also
     * test for 2. */
    /* 0x0 */ s32 mode;
};
CHECK_SIZEOF(SoundModeOption, 0x4);

#endif
