#ifndef GAME_SOUNDMODEOPTION_H
#define GAME_SOUNDMODEOPTION_H

#include <dolphin/types.h>
#include "layout_check.h"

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
