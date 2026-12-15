#ifndef GAME_FN_8000D270_H
#define GAME_FN_8000D270_H

#include "Game/UnkManager_80009548.h"

/* Enable the entry at index. The manager enables entry 0 after creating both units,
 * and the follower manager enables entry 1 for split screen. Both require a live entry.
 * Matching workaround: inline puts the kept copy immediately after fn_8000D1E0, before
 * vector::push_back. A separate definition follows the insertion helpers. Recheck if
 * the original declaration or the vector implementation becomes available. */
extern "C" inline void fn_8000D270(UnkManager_80009548 *manager, int index) {
    fn_8000D0F0(manager, index)->field_0x0 = 1;
}

#endif
