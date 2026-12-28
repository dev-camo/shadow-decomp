/* StageAction::RestartAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BulletManagerTask.h"
#include "Game/EffectManagerPJS.h"
#include "Game/Gadget.h"
#include "Game/PlayerManage.h"
#include "Game/PlayerUtility.h"
#include "Game/Singleton.h"
#include "Game/StageAction.h"
#include "Game/StageInitalizeTask.h"
#include "Game/Task.h"
#include "Game/EffectScreenParamsRW3.h"
#include "Game/GameState.h"
#include "Game/Fade.h"
#include "Game/MissionManager.h"
#include "Game/StageActionManager.h"
#include "Game/StageStatus.h"
#include "Game/StageInfoTable.h"
#include "Game/SetManager.h"
#include "Game/CLIGHT.h"
#include "Game/GadgetMultiTrigerManager.h"
#include "Game/EnemyManager.h"
#include "Game/NpcManage.h"
#include "Game/PlayerManager.h"
#include "Game/MessageManager.h"
#include "Game/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Fade::FadeManager;

namespace StageAction {

RestartAction::RestartAction() : m_state(STATE_WAIT_FADE), m_timer(0) {
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = true;
    FadeOut(TRUE, TRUE, 1.0f);
    g_gameState.currentStage.SetStopped(true);
    g_gameState.frameTime.play.scale = 0.0f;
    BulletManagerSingleton::Instance()->Clear();
}

RestartAction::~RestartAction() {
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = false;
    g_gameState.frameTime.play.scale = 1.0f;
    g_gameState.clock.ResetStageTime();
}

void RestartAction::Update() {
    switch (m_state) {
    case STATE_WAIT_FADE:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            MessageManager::Instance()->Clear();
            SetManager::Instance()->FinishForRestart();
            NpcManager::Instance()->Clear();
            Sonicteam::System::Singleton<
                Effect::PJS::EffectManagerPJS,
                Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance()
                ->Clear();
            Effect::RW3::BlurParam param =
                Sonicteam::System::Singleton<
                    Effect::PJS::EffectManagerPJS,
                    Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance()
                    ->GetBlurParam();
            param.m_enable = false;
            Sonicteam::System::Singleton<
                Effect::PJS::EffectManagerPJS,
                Sonicteam::System::CreateStatic<Effect::PJS::EffectManagerPJS> >::Instance()
                ->SetBlurParam(param);
            m_timer = 2;
            m_state = STATE_RESET_PLAYERS;
        }
        break;
    case STATE_RESET_PLAYERS:
        if (m_timer-- < 0) {
            StageStatus::Instance()->Reset(false);
            PlacePlayers(false);
            for (int i = 0; i < 2; ++i) {
                boost::weak_ptr<CharInfo> wp = PlayerManager::Instance()->GetPlayer(i);
                boost::shared_ptr<CharInfo> sp = wp.lock();
                if (sp) {
                    ResetPlayer(boost::weak_ptr<CharInfo>(sp));
                }
            }
            m_timer = 2;
            m_state = STATE_REINIT;
        }
        break;
    case STATE_REINIT:
        if (m_timer-- < 0) {
            new TStageInitalizeTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene),
                                    TStageInitalizeTask::STEP_KEEP_PLAYERS);
            StageActionManager::Instance()->ChangeEntry(StageAction::Init, true);
            SetManager::Instance()->Restart();
            MissionManager::Instance()->Restart();
            GadgetMultiTrigerManagerSingleton::Instance()->fn_80165D4C();
            EnemyManager::Instance()->Restart();
            CLIGHT::Instance()->ClearNumPlayer();
            PlayerManager::Instance()->ShowPlayers();
            const StageInfo *record =
                StageInfoTable::Instance()->FindRecord(g_gameState.currentStage.stageNumber);
            if (record != 0 && record->startOver != 0) {
                record->startOver();
            }
            g_gameState.frameTime.ResetTimeScales();
            g_gameState.clock.ResetStageTime();
        }
        break;
    }
}

bool RestartAction::IsStageReset() {
    if (m_state == STATE_REINIT) {
        return true;
    }
    return false;
}

} // namespace StageAction
