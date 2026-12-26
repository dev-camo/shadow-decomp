/* Button helpers of the AdvReal phases (file and function names inferred). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/MenuInput.h"
#include "Game/Singleton.h"
#include "Game/SaveMessageManager.h"
#include "Game/fn_803560C8.h"
#include <dolphin/types.h>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The set each caller's button value selects (each entry equals its index). */
static const int s_sets[10] = {0, 1, 2, 3, 4, 5, 6, 7, 8, 9};

bool IsMenuButtonPressed(MenuButton button, u32 pad) {
    if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->IsHidden()) {
        return IsButtonSetTriggered(s_sets[button], pad);
    }
    return false;
}

bool IsMenuButtonRepeated(MenuButton button, u32 pad) {
    if (Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->IsHidden()) {
        return IsButtonSetRepeated(s_sets[button], pad);
    }
    return false;
}

int GetLastDecidePad() {
    return GetLastButtonSet1Pad();
}

bool UsesJapaneseButtons() {
    return IsJapaneseButtonLayout();
}
