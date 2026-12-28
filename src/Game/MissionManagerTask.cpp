/* Mission::MissionManagerTask and mission manager (MissionManager) implementation.
 * Definitions are ordered to match the original translation unit (deferred inlining emits
 * last-defined first). */
#include "Game/MissionManagerTask.h"
#include "Game/MinMax.h"
#include "Game/UnkActor_800740E4.h"
#include "Game/GameState.h"
#include "Game/MissionManager.h"
#include "Game/StageActionManager.h"
#include "Game/StageInfoTable.h"
#include "Game/NpcManage.h"
#include <vector>

namespace Mission {

const char *MissionManagerTask::s_name = "MissionManagerTask";

MissionManagerTask::~MissionManagerTask() {
    MissionManager::Instance()->fn_8016D89C();
}

void MissionManagerTask::Update(float dt) {
    MissionManager::Instance()->fn_8016D974(dt);
}

} // namespace Mission

MissionManager::MissionManager()
    : field_0x0(0), m_stage(Stage::None), m_selected(Mission::Type::Normal) {}

MissionManager::~MissionManager() {}

void MissionManager::Initialize(Task *parent, Stage::Id stage) {
    m_stage = stage;
    m_savedSelected = Mission::Type::Normal;
    m_selected = Mission::Type::Normal;
    fn_8016DE3C(m_selected);

    if (g_gameState.sequence.isHardMode) {
        field_0x8[Mission::Type::Normal] = field_0x30.fn_8016B384(
            StageInfoTable::Instance()->GetRecord(stage)->hardMissionId, Mission::Type::Normal);
    } else {
        for (int i = 0; i < 3; i++) {
            s32 id = StageInfoTable::Instance()->GetMissionId(m_stage, i);
            field_0x8[i] = field_0x30.fn_8016B384(id, i);
        }
    }

    field_0x28 = 0;
    field_0x2C = -1.0f;
    field_0x29 = 0;

    int activeCount = 0;
    int timerCount = 0;
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0) {
            activeCount++;
            if ((u8)field_0x8[i]->fn_8016AA90() != 0) {
                float duration = field_0x8[i]->fn_8016B228();
                field_0x2C = Max(field_0x2C, duration);
                timerCount++;
            }
        }
    }

    if (timerCount > 0) {
        field_0x28 = 1;
        if (timerCount == activeCount) {
            field_0x29 = 1;
        }
    }

    g_gameState.clock.ResetStageTime();
    if (field_0x28 != 0) {
        field_0x2C -= 0.001f;
        g_gameState.clock.SetTimeLimit(field_0x2C);
        if (field_0x29 != 0) {
            g_gameState.displayFlags.isShown[2] = 1;
        } else {
            g_gameState.displayFlags.isShown[2] = 0;
        }
    } else {
        g_gameState.clock.ClearTimeLimit();
        g_gameState.displayFlags.isShown[2] = 0;
    }

    fn_8016E070();
    field_0x0 = new Mission::MissionManagerTask(parent);
}

void MissionManager::fn_8016E070() {
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0) {
            switch (field_0x8[i]->GetMissionId()) {
            case 0x1C:
                field_0x8[i]->SetField0x14(1);
                field_0x8[i].get()->field_0x15 = 1;
                m_savedSelected = static_cast<Mission::Type::Id>(i);
                m_selected = static_cast<Mission::Type::Id>(i);
                fn_8016DE3C(m_selected);
                break;
            }
        }
    }
}

void MissionManager::fn_8016DFF8() {
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0) {
            field_0x8[i].get()->fn_8016B170();
        }
    }
    if (field_0x28 != 0) {
        g_gameState.clock.SaveRemainingTime();
    }
    m_savedSelected = m_selected;
}

void MissionManager::fn_8016DF7C() {
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0) {
            field_0x8[i].get()->fn_8016B110();
        }
    }
    if (field_0x28 != 0) {
        g_gameState.clock.RestoreRemainingTime();
    }
    fn_8016DE3C(m_savedSelected);
}

void MissionManager::fn_8016DEF4() {
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0) {
            field_0x8[i].get()->fn_8016B0AC();
        }
    }
    if (field_0x28 != 0) {
        g_gameState.clock.SetTimeLimit(field_0x2C);
    }
    fn_8016DE3C(Mission::Type::Normal);
    fn_8016E070();
}

void MissionManager::fn_8016DE3C(Mission::Type::Id type) {
    m_selected = type;
    NpcManager::Instance()->ShowNpcs(m_selected);
    if (field_0x28 != 0 && field_0x29 == 0) {
        if (field_0x8[type].get() != 0) {
            if ((u8)field_0x8[type].get()->fn_8016AA90() != 0) {
                g_gameState.displayFlags.isShown[2] = 1;
            } else {
                g_gameState.displayFlags.isShown[2] = 0;
            }
        } else {
            g_gameState.displayFlags.isShown[2] = 0;
        }
    }
}

u8 MissionManager::fn_8016DDC4(Mission::Type::Id type) {
    if (g_gameState.currentStage.isBoss) {
        return 0;
    }
    if (type == Mission::Type::Normal) {
        return 1;
    }
    if (field_0x8[type].get() != 0) {
        return field_0x8[type]->GetField0x14();
    }
    return 0;
}

bool MissionManager::fn_8016DA34() {
    std::vector<boost::shared_ptr<Mission::Mission> > goalMissions;
    goalMissions.clear();
    goalMissions.reserve(3);

    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0 &&
            (field_0x8[i].get()->fn_8016AF38() == Mission::Kind::TimerGoal ||
             field_0x8[i].get()->fn_8016AF38() == Mission::Kind::Goal)) {
            goalMissions.push_back(field_0x8[i]);
        }
    }

    for (std::vector<boost::shared_ptr<Mission::Mission> >::iterator it = goalMissions.begin();
         it != goalMissions.end(); ++it) {
        if (it->get()->fn_8016AF38() == Mission::Kind::TimerGoal && !(*it)->Field0xCEquals(2)) {
            it->get()->fn_8016B2A4();
            return true;
        }
    }

    for (std::vector<boost::shared_ptr<Mission::Mission> >::iterator it = goalMissions.begin();
         it != goalMissions.end(); ++it) {
        if (it->get()->fn_8016AF38() == Mission::Kind::Goal) {
            it->get()->fn_8016B2A4();
            return true;
        }
    }

    return false;
}

void MissionManager::fn_8016D9D8() {
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0 && field_0x8[i].get()->field_0xC != 2) {
            return;
        }
    }
    StageActionManager::Instance()->ChangeEntry(StageAction::Timeup, false);
}

void MissionManager::fn_8016D974(float dt) {
    for (int i = 0; i < 3; i++) {
        if (field_0x8[i].get() != 0) {
            field_0x8[i].get()->fn_8016B1D0(dt);
        }
    }
}

void MissionManager::fn_8016D89C() {
    m_stage = Stage::None;
    for (int i = 0; i < 3; i++) {
        field_0x8[i].reset();
    }
    g_gameState.clock.ClearTimeLimit();
    field_0x0 = 0;
}
