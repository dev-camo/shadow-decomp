/* The functions of SequenceState (file name from the class). That they have a file of their own is
 * inferred: the score data's functions follow here, but in the North American Xbox release the two
 * (0x258610 and 0x258640) stand between those of CurrentStage and GameClock. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/GameState/SequenceState.h"
#include <cstring>

void SequenceState::Init() {
    memset(metCharacters, 0, sizeof(metCharacters));
    canSkipEvent = true;
    keepBgm = false;
    isHardMode = false;
    isFlashback = false;
    lastStoryLives = 5;
    characters[0] = CHARACTER_SHADOW;
    characters[1] = CHARACTER_2P_YELLOW;
}

void SequenceState::Reset() {
    memset(metCharacters, 0, sizeof(metCharacters));
    canSkipEvent = true;
    keepBgm = false;
    isHardMode = false;
    isFlashback = false;
    lastStoryLives = 5;
}
