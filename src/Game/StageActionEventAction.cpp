/* StageAction::EventAction (file name inferred from the namespace/class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BulletManagerTask.h"
#include "Game/PlayerManage.h"
#include "Game/StageAction.h"
#include "Game/TPauseManager.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80074194.h"
#include "Game/UnkManager_80079808.h"
#include "Game/UnkManager_80109D64.h"
#include "Game/AudioManager.h"

namespace {
/* Cached sound-restriction mode saved in EventAction::EventAction and passed to
 * AudioManager::ReleaseMuteForEvent in EventAction::~EventAction (USA (GUPE8P) .sbss 0x805EFC18;
 * name inferred). */
int s_soundMode;
} // namespace

namespace StageAction {

EventAction::EventAction() {
    fn_800A8CF4(UnkManager_80074194::Instance());
    g_gameState.currentStage.SetStopped(true);

    g_gameState.frameTime.playTimeScale = 0.0f;
    g_gameState.splitScreen.screenMode = 0;
    TPauseManager *pause = TPauseManager::Instance();
    if (pause != 0) {
        pause->Disable();
    }

    s_soundMode = (UnkObject_801723E0::Instance()->field_0x0 == 0) ? 1 : 0;
    AudioManager::Instance()->SetMuteForEvent(s_soundMode);
    fn_80058B38(UnkManagerSingleton_800522A8::Instance());
    fn_800A8D9C(UnkManager_80074194::Instance());

    UnkState_8016F0CC *sub = &UnkManager_80079808::Instance()->field_0x70C;
    fn_8016F0B4(sub, 0);
    fn_8016F0B4(sub, 1);

    UnkManager_80109D64 *msg = UnkManager_80109D64::Instance();
    msg->field_0x2C = 1;
    UnkManager_80109D64::Instance()->Disable();
    msg = UnkManager_80109D64::Instance();
    msg->field_0x2D = 1;

    m_savedIsShown = g_gameState.displayFlags.isShown[0];
    g_gameState.displayFlags.isShown[0] = 0;
}

EventAction::~EventAction() {
    UnkState_8016F0CC *sub = &UnkManager_80079808::Instance()->field_0x70C;
    fn_8016F094(sub, 0);
    fn_8016F094(sub, 1);

    AudioManager::Instance()->ReleaseMuteForEvent(s_soundMode);
    g_gameState.frameTime.playTimeScale = 1.0f;
    fn_800A8DFC(UnkManager_80074194::Instance());
    UnkManager_80109D64::Instance()->Enable();
    UnkManager_80109D64 *msg = UnkManager_80109D64::Instance();
    msg->field_0x2D = 0;
    g_gameState.displayFlags.isShown[0] = m_savedIsShown;
}

void EventAction::fn_8017458C() {}

} // namespace StageAction
