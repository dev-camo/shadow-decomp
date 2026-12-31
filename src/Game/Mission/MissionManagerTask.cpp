/* Mission::MissionManagerTask and MissionManager. Definitions are ordered to match the original
 * translation unit (deferred inlining emits last-defined first). */
#include "Game/Mission/MissionManagerTask.h"
#include "Game/Math/MinMax.h"
#include "Game/GameState/GameState.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Player/Npc/NpcManage.h"
#include <vector>

namespace Mission {

const char *MissionManagerTask::s_name = "MissionManagerTask";

MissionManagerTask::~MissionManagerTask() {
    MissionManager::Instance()->Finalize();
}

void MissionManagerTask::Update(float dt) {
    MissionManager::Instance()->Update(dt);
}

} // namespace Mission

MissionManager::MissionManager()
    : m_task(0), m_stage(Stage::None), m_selected(Mission::Type::Normal) {}

MissionManager::~MissionManager() {}

void MissionManager::Initialize(Task *parent, Stage::Id stage) {
    m_stage = stage;
    m_savedSelected = Mission::Type::Normal;
    m_selected = Mission::Type::Normal;
    SelectMission(m_selected);

    if (g_gameState.sequence.isHardMode) {
        m_missions[Mission::Type::Normal] = m_factory.CreateMission(
            StageInfoTable::Instance()->GetRecord(stage)->hardMissionId, Mission::Type::Normal);
    } else {
        for (int i = 0; i < Mission::Type::Count; i++) {
            s32 id = StageInfoTable::Instance()->GetMissionId(m_stage,
                                                              static_cast<Mission::Type::Id>(i));
            m_missions[i] = m_factory.CreateMission(id, static_cast<Mission::Type::Id>(i));
        }
    }

    m_hasTimeLimit = false;
    m_timeLimit = -1.0f;
    m_allHaveTimeLimit = false;

    int missionCount = 0;
    int timeLimitCount = 0;
    for (int i = 0; i < Mission::Type::Count; i++) {
        if (m_missions[i]) {
            missionCount++;
            if (m_missions[i]->HasTimeLimit()) {
                float timeLimit = m_missions[i]->GetTimeLimit();
                m_timeLimit = Max(m_timeLimit, timeLimit);
                timeLimitCount++;
            }
        }
    }

    if (timeLimitCount > 0) {
        m_hasTimeLimit = true;
        if (timeLimitCount == missionCount) {
            m_allHaveTimeLimit = true;
        }
    }

    g_gameState.clock.ResetStageTime();
    if (m_hasTimeLimit) {
        m_timeLimit -= 0.001f;
        g_gameState.clock.SetTimeLimit(m_timeLimit);
        if (m_allHaveTimeLimit) {
            g_gameState.displayFlags.isShown[2] = 1;
        } else {
            g_gameState.displayFlags.isShown[2] = 0;
        }
    } else {
        g_gameState.clock.ClearTimeLimit();
        g_gameState.displayFlags.isShown[2] = 0;
    }

    SelectStartMission();
    m_task = new Mission::MissionManagerTask(parent);
}

void MissionManager::SelectStartMission() {
    for (int i = 0; i < Mission::Type::Count; i++) {
        if (m_missions[i]) {
            switch (m_missions[i]->GetMissionId()) {
            case 28:
                m_missions[i]->SetInProgress(true);
                m_missions[i]->m_savedIsInProgress = true;
                m_savedSelected = static_cast<Mission::Type::Id>(i);
                m_selected = static_cast<Mission::Type::Id>(i);
                SelectMission(m_selected);
                break;
            }
        }
    }
}

void MissionManager::Save() {
    for (int i = 0; i < Mission::Type::Count; i++) {
        if (m_missions[i]) {
            m_missions[i]->Save();
        }
    }
    if (m_hasTimeLimit) {
        g_gameState.clock.SaveRemainingTime();
    }
    m_savedSelected = m_selected;
}

void MissionManager::Continue() {
    for (int i = 0; i < Mission::Type::Count; i++) {
        if (m_missions[i]) {
            m_missions[i]->Continue();
        }
    }
    if (m_hasTimeLimit) {
        g_gameState.clock.RestoreRemainingTime();
    }
    SelectMission(m_savedSelected);
}

void MissionManager::Restart() {
    for (int i = 0; i < Mission::Type::Count; i++) {
        if (m_missions[i]) {
            m_missions[i]->Restart();
        }
    }
    if (m_hasTimeLimit) {
        g_gameState.clock.SetTimeLimit(m_timeLimit);
    }
    SelectMission(Mission::Type::Normal);
    SelectStartMission();
}

void MissionManager::SelectMission(Mission::Type::Id type) {
    m_selected = type;
    NpcManager::Instance()->ShowNpcs(m_selected);
    if (m_hasTimeLimit && !m_allHaveTimeLimit) {
        if (m_missions[type]) {
            if (m_missions[type]->HasTimeLimit()) {
                g_gameState.displayFlags.isShown[2] = 1;
            } else {
                g_gameState.displayFlags.isShown[2] = 0;
            }
        } else {
            g_gameState.displayFlags.isShown[2] = 0;
        }
    }
}

bool MissionManager::IsSelectable(Mission::Type::Id type) {
    if (g_gameState.currentStage.isBoss) {
        return false;
    }
    if (type == Mission::Type::Normal) {
        return true;
    }
    if (m_missions[type]) {
        return m_missions[type]->IsInProgress();
    }
    return false;
}

bool MissionManager::CompleteGoalMission() {
    std::vector<boost::shared_ptr<Mission::Mission> > goalMissions;
    goalMissions.clear();
    goalMissions.reserve(Mission::Type::Count);

    for (int i = 0; i < Mission::Type::Count; i++) {
        if (m_missions[i] && (m_missions[i]->GetKind() == Mission::Kind::TimerGoal ||
                              m_missions[i]->GetKind() == Mission::Kind::Goal)) {
            goalMissions.push_back(m_missions[i]);
        }
    }

    for (std::vector<boost::shared_ptr<Mission::Mission> >::iterator it = goalMissions.begin();
         it != goalMissions.end(); ++it) {
        if ((*it)->GetKind() == Mission::Kind::TimerGoal && !(*it)->IsFailed()) {
            (*it)->Complete();
            return true;
        }
    }

    for (std::vector<boost::shared_ptr<Mission::Mission> >::iterator it = goalMissions.begin();
         it != goalMissions.end(); ++it) {
        if ((*it)->GetKind() == Mission::Kind::Goal) {
            (*it)->Complete();
            return true;
        }
    }

    return false;
}

void MissionManager::CheckAllFailed() {
    for (int i = 0; i < Mission::Type::Count; i++) {
        if (m_missions[i] && m_missions[i]->m_state != Mission::Mission::STATE_FAILED) {
            return;
        }
    }
    StageActionManager::Instance()->ChangeEntry(StageAction::Timeup, false);
}

void MissionManager::Update(float dt) {
    for (int i = 0; i < Mission::Type::Count; i++) {
        if (m_missions[i]) {
            m_missions[i]->Update(dt);
        }
    }
}

void MissionManager::Finalize() {
    m_stage = Stage::None;
    for (int i = 0; i < Mission::Type::Count; i++) {
        m_missions[i].reset();
    }
    g_gameState.clock.ClearTimeLimit();
    m_task = 0;
}
