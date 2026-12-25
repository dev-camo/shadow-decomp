/* StageAction::EndAction (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageAction.h"
#include "Game/TOneFileAsyncManager.h"
#include "Game/TPauseManager.h"
#include "Game/GameState.h"
#include "Game/TOneFile.h"
#include "Game/InitManager.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/AudioManager.h"
#include "Game/LandManager.h"
#include <dolphin/types.h>

namespace StageAction {

EndAction::EndAction() : m_flag(0), m_timer(10) {
    fn_80173878(1.0f, 0, 1);
    UnkManager_80074470 *manager = UnkManager_80074470::Instance();
    manager->field_0x14 = true;
    TPauseManager::Instance()->Disable();
    LandManager *landManager = LandManager::Instance();
    landManager->m_loadingStopped = true;
    AudioManager::Instance()->SetMute();
}

EndAction::~EndAction() {
    AudioManager::Instance()->ReleaseMute();
    g_gameState.splitScreen.screenMode = 0;
    fn_80178778(fn_80177D14());
}

void EndAction::fn_8017458C() {
    if (fn_80044E10() == UnkManager_80044254::STATE_COVERED) {
        if (fn_8025D104(InitManagerSingleton::Instance(), 2) ||
            !TOneFileAsyncManagerSingleton::Instance()->IsEmpty() || g_oneFileLoadCount != 0) {
            if (!m_flag) {
                m_flag = 1;
            }
            m_timer = 10;
        } else {
            m_timer--;
            if (m_timer == 0) {
                UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Reset, false);
                UnkManager_80074470 *manager = UnkManager_80074470::Instance();
                manager->field_0x14 = false;
                m_timer = 10;
            }
        }
    }
}

} // namespace StageAction
