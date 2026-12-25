/* StageAction::PlayAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/TPauseManager.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkObject_800B74B4.h"
#include <dolphin/types.h>

namespace StageAction {

PlayAction::PlayAction() {
    fn_80173834(0.0f, 1);
    g_gameState.field_0xA8.SetStopped(false);
    g_gameState.field_0xC.field_0x10 = 1.0f;
    if ((UnkObject_800B74B4::Instance()->GetRecord(g_gameState.field_0xA8.field_0x4)->field_0x8 &
         2) != 0) {
        g_gameState.field_0x60.field_0x0 = 1;
        g_gameState.field_0x60.field_0x4[0] = 0;
        g_gameState.field_0x60.field_0x4[1] = 1;
#if !defined(VERSION_GUPE8P)
        fn_8016F0B4(&UnkManager_80079808::Instance()->field_0x70C, 0);
        fn_8016F0B4(&UnkManager_80079808::Instance()->field_0x70C, 1);
#endif
    } else {
        g_gameState.field_0x60.field_0x0 = 0;
    }
    TPauseManager *pause = TPauseManager::Instance();
    if (pause != 0) {
        pause->Enable();
    }
    g_gameState.field_0xCC.keepBgm = false;
}

PlayAction::~PlayAction() {
#if !defined(VERSION_GUPE8P)
    if ((UnkObject_800B74B4::Instance()->GetRecord(g_gameState.field_0xA8.field_0x4)->field_0x8 &
         2) != 0) {
        fn_8016F094(&UnkManager_80079808::Instance()->field_0x70C, 0);
        fn_8016F094(&UnkManager_80079808::Instance()->field_0x70C, 1);
    }
#endif
}

void PlayAction::fn_8017458C() {}

} // namespace StageAction
