/* Button helpers of the AdvReal phases (placeholder file name after its first function; the
 * original file is unknown). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/fn_802B7CC0.h"
#include "Game/Singleton.h"
#include "Game/UnkManager_80117514.h"
#include "Game/fn_803560C8.h"
#include <dolphin/types.h>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The set each caller's set number selects (each entry equals its index). */
static const int s_sets[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

bool fn_802B7D5C(int set, u32 pad) {
    if (fn_802E5810(
            Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance())) {
        return fn_80356260(s_sets[set], pad);
    }
    return false;
}

bool fn_802B7D00(int set, u32 pad) {
    if (fn_802E5810(
            Singleton<UnkManager_80117514, CreateStatic<UnkManager_80117514> >::Instance())) {
        return fn_80356190(s_sets[set], pad);
    }
    return false;
}

int fn_802B7CE0(void) {
    return fn_803560C0();
}

bool fn_802B7CC0(void) {
    return fn_803560B8();
}
