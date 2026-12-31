/* StageAction::ContinueAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Effect/EffectManagerPJS.h"
#include "Game/Gadget/Gadget.h"
#include "Game/Player/PlayerManage.h"
#include "Game/Player/PlayerUtility.h"
#include "Game/System/Singleton.h"
#include "Game/Event/StageAction.h"
#include "Game/Stage/StageInitalizeTask.h"
#include "Game/System/Task.h"
#include "Game/Effect/EffectScreenParamsRW3.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Set/SetManager.h"
#include "Game/System/CLIGHT.h"
#include "Game/Gadget/GadgetMultiTrigerManager.h"
#include "Game/Enemy/EnemyManager.h"
#include "Game/Player/Npc/NpcManage.h"
#include "Game/Player/PlayerManager.h"
#include "Game/Common/MessageManager.h"
#include "Game/Common/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Fade::FadeManager;

namespace StageAction {

ContinueAction::ContinueAction() : m_state(STATE_WAIT_FADE), m_timer(0) {
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = true;
    FadeOut(FALSE, TRUE, 1.0f);
    g_gameState.currentStage.SetStopped(true);
    g_gameState.frameTime.play.scale = 0.0f;
}

ContinueAction::~ContinueAction() {
    StageActionManager *mgr = StageActionManager::Instance();
    mgr->m_isLocked = false;
    g_gameState.frameTime.play.scale = 1.0f;
}

void ContinueAction::Update() {
    switch (m_state) {
    case STATE_WAIT_FADE:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            MessageManager::Instance()->Clear();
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
            SetManager::Instance()->FinishForContinue();
            NpcManager::Instance()->FinishForContinue();
            GadgetMultiTrigerManagerSingleton::Instance()->Reset();
            m_timer = 2;
            m_state = STATE_RESET_PLAYERS;
        }
        break;
    case STATE_RESET_PLAYERS:
        if (m_timer-- < 0) {
            if (StageStatus::Instance()->GetPlayer(0)->m_lives.m_count == 0) {
                SetManager::Instance()->Continue();
                StageActionManager::Instance()->ChangeEntry(StageAction::TryAgain, true);
            } else {
                StageStatus::Instance()->Continue();
#if defined(VERSION_GUPE8P)
                MissionManager::Instance()->Continue();
#endif
                NpcManager::Instance()->Continue();
                PlacePlayers(true);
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
        }
        break;
    case STATE_REINIT:
        if (m_timer-- < 0) {
            SetManager::Instance()->Continue();
            new TStageInitalizeTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene),
                                    TStageInitalizeTask::STEP_KEEP_PLAYERS);
            StageActionManager::Instance()->ChangeEntry(StageAction::Init, true);
            EnemyManager::Instance()->Continue();
#if !defined(VERSION_GUPE8P)
            MissionManager::Instance()->Continue();
#endif
            CLIGHT::Instance()->ClearNumPlayer();
            const StageInfo *record =
                StageInfoTable::Instance()->FindRecord(g_gameState.currentStage.stageNumber);
            if (record && record->resume) {
                record->resume();
            }
            g_gameState.frameTime.characterTimeScale = 1.0f;
            g_gameState.frameTime.character.scale = 1.0f;
        }
        break;
    }
}

bool ContinueAction::IsStageReset() {
    if (m_state == STATE_REINIT) {
        return true;
    }
    return false;
}

} // namespace StageAction
