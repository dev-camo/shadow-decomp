#ifndef GAME_GAMESTATE_OPTIONFLAGS_H
#define GAME_GAMESTATE_OPTIONFLAGS_H

#include <dolphin/types.h>
#include "layout_check.h"

/* Three flags at 0x7C of g_gameState (name inferred): whether the controllers rumble, whether the
 * game may save, and a third one that the GameCube releases only clear. In the North American Xbox
 * release the save check sets it, and the load and the save test it. */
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

    /* bool inferred: SaveData::Init and the options screen copy it to the bool
     * SYSTEM_DATA::isRumbleEnabled without normalising it. */
    /* 0x0 */ bool isRumbleEnabled;
    /* The options menu saves only while this is set. AdvReal::MemoryCheck stores the result of its
     * check of the memory card in it, loading or saving the data sets it, and a save that fails
     * clears it. */
    /* 0x1 */ bool canSave;
    /* 0x2 */ u8 field_0x2;
};
CHECK_SIZEOF(OptionFlags, 0x3);

#endif
