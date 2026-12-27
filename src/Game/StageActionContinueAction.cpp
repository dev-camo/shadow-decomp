/* StageAction::ContinueAction (file name inferred from the namespace/class name). Definitions are
 * in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/EffectManagerPJS.h"
#include "Game/Gadget.h"
#include "Game/PlayerManage.h"
#include "Game/PlayerUtility.h"
#include "Game/Singleton.h"
#include "Game/StageAction.h"
#include "Game/StageInitalizeTask.h"
#include "Game/Task.h"
#include "Game/UnkActor_800740E4.h"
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
#include "Game/UnkManager_80109D64.h"
#include "Game/TaskManager.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

using SonicteamUSA::System::Fade::FadeManager;

namespace StageAction {

ContinueAction::ContinueAction() : m_state(0), m_timer(0) {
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
    case 0:
        if (GetFadeState() == FadeManager::STATE_COVERED) {
            UnkManager_80109D64::Instance()->fn_801FABE4();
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
            GadgetMultiTrigerManagerSingleton::Instance()->fn_80165D4C();
            m_timer = 2;
            m_state = 1;
        }
        break;
    case 1:
        if (m_timer-- < 0) {
            if (StageStatus::Instance()->GetPlayer(0)->m_lives.m_count == 0) {
                SetManager::Instance()->Continue();
                StageActionManager::Instance()->ChangeEntry(StageAction::TryAgain, true);
            } else {
                StageStatus::Instance()->Continue();
#if defined(VERSION_GUPE8P)
                MissionManager::Instance()->fn_8016DF7C();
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
                m_state = 2;
            }
        }
        break;
    case 2:
        if (m_timer-- < 0) {
            SetManager::Instance()->Continue();
            new TStageInitalizeTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene),
                                    TStageInitalizeTask::STEP_KEEP_PLAYERS);
            StageActionManager::Instance()->ChangeEntry(StageAction::Init, true);
            EnemyManager::Instance()->Continue();
#if !defined(VERSION_GUPE8P)
            MissionManager::Instance()->fn_8016DF7C();
#endif
            CLIGHT::Instance()->ClearNumPlayer();
            const StageInfo *record =
                StageInfoTable::Instance()->FindRecord(g_gameState.currentStage.stageNumber);
            if (record != 0 && record->resume != 0) {
                record->resume();
            }
            g_gameState.frameTime.field_0x24 = 1.0f;
            g_gameState.frameTime.character.scale = 1.0f;
        }
        break;
    }
}

bool ContinueAction::IsStageReset() {
    if (m_state == 2) {
        return true;
    }
    return false;
}

} // namespace StageAction
