/* StageAction::InitAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80178678.h"
#include <dolphin/types.h>

/* Stage init state read by InitAction::fn_8017458C and set to 1 by fn_80176C84.cpp. */
s32 lbl_805EFC20;

namespace StageAction {

InitAction::InitAction() {
    g_gameState.field_0xA8.SetStopped(true);
    g_gameState.field_0xC.field_0x10 = 0.0f;
    lbl_805EFC20 = 0;
    g_gameState.field_0x60.field_0x0 = 0;
    g_gameState.field_0xA8.SetStopped(true);
}

InitAction::~InitAction() {}

void InitAction::fn_8017458C() {
    switch (lbl_805EFC20) {
    case 0:
        break;
    case 1:
        if (g_gameState.field_0xA8.field_0xA != 0) {
            UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Show, true);
        } else if (g_gameState.field_0xCC.field_0x5A != 0) {
            UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Flashback, true);
        } else {
            UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Play, true);
            fn_8025DBC0(UnkManager_80178678::Instance(), 0);
            UnkManagerSingleton_80044254::Instance()->SetAlpha(1.0f);
        }
        break;
    }
}

} // namespace StageAction
