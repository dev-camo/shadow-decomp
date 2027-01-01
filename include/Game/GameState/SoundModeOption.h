#ifndef GAME_GAMESTATE_SOUNDMODEOPTION_H
#define GAME_GAMESTATE_SOUNDMODEOPTION_H

#include <dolphin/types.h>
#include "layout_check.h"

/* The sound modes, named after the choices of the options menu: "Stereo", "Monaural" and "Dolby Pro
 * Logic II" (type and enumerator names inferred). An enumeration in the original too: the value is
 * a word in the GameCube releases and a single byte in the PS2 release (SLUS-21261; SaveData::Init
 * copies it at 0x2D1B08), as the enumerations of the two compilers are. */
enum SoundMode {
    SOUND_MODE_STEREO,
    SOUND_MODE_MONO,
    SOUND_MODE_SURROUND /* Dolby Pro Logic II */
};

/* The sound mode option at 0x78 of g_gameState (name inferred). */
struct SoundModeOption {
    /* Returns mode. Matching workaround: an inferred inline member (name inferred), of which no
     * copy is known. The sound slot's GetOffsetVolume (USA (GUPE8P) 0x801D93FC) reads it and stays
     * a call in its own file (0x801D8A1C and 0x801D8BF4), which the compiler does only to a
     * function that contains a call that could be expanded as well or that has more than 30
     * statements. This one has 30, so one more statement in the original would explain the calls
     * too. Revisit when a release with a copy turns up. */
    SoundMode GetMode() const {
        return mode;
    }

    /* Sets the console's sound mode, mono for SOUND_MODE_MONO and stereo for the others, and passes
     * the mode on to AudioManager::ChangeSoundMode. Does nothing when the mode stays the same. */
    void SetMode(SoundMode newMode);
    /* Takes the mode from the console's setting. */
    void Init();

    /* 0x0 */ SoundMode mode;
};
CHECK_SIZEOF_GC(SoundModeOption, 0x4);

#endif
