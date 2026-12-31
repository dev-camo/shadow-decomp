/* Button helpers of the AdvReal phases (file and function names inferred). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Advertise/MenuInput.h"
#include "Game/System/Singleton.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Peripheral/PadButtonSet.h"
#include <dolphin/types.h>

using Sonicteam::System::CreateStatic;
using Sonicteam::System::Singleton;

/* The set of each MenuButton. */
static const ButtonSet s_sets[10] = {
    BUTTON_SET_START, BUTTON_SET_DECIDE, BUTTON_SET_CANCEL, BUTTON_SET_UP, BUTTON_SET_DOWN,
    BUTTON_SET_LEFT,  BUTTON_SET_RIGHT,  BUTTON_SET_SELECT, BUTTON_SET_R,  BUTTON_SET_L,
};

bool IsMenuButtonPressed(MenuButton button, u32 pad) {
    return Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->IsHidden()
               ? IsButtonSetPressed(s_sets[button], pad)
               : false;
}

bool IsMenuButtonRepeated(MenuButton button, u32 pad) {
    return Singleton<SaveMessageManager, CreateStatic<SaveMessageManager> >::Instance()->IsHidden()
               ? IsButtonSetRepeated(s_sets[button], pad)
               : false;
}

int GetLastDecidePad() {
    return GetLastDecideButtonPad();
}

bool UsesJapaneseButtons() {
    return IsJapaneseButtonLayout();
}
