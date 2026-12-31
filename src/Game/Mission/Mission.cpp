/* Mission::Mission (class name from RTTI): the base of the mission classes. File name inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Mission/Mission.h"
#include "Game/GameInfo/CsdOneShot.h"
#include "Game/GameState/GameState.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Mission/MissionManager.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include <cstdio>
#include <cstring>

namespace Mission {

Mission::Mission(int id, Type::Id type)
    : m_missionId(id), m_type(type), m_state(STATE_OPEN), m_savedState(STATE_OPEN),
      m_isInProgress(false), m_savedIsInProgress(false), m_basicMessages(id, type) {}

Mission::~Mission() {}

void Mission::Complete() {
    m_state = STATE_COMPLETED;
    OnComplete();
}

void Mission::Fail() {
    if (m_state != STATE_COMPLETED) {
        m_state = STATE_FAILED;
        OnFail();
    }
}

int Mission::GetCount(int counter) {
    if (counter == Counter::Success) {
        return m_state == STATE_COMPLETED;
    }
    return m_state == STATE_FAILED;
}

int Mission::GetMaxCount() {
    return 1;
}

int Mission::GetFailureCount() {
    return 1;
}

float Mission::GetTimeLimit() {
    return 0.0f;
}

void Mission::AddCount(int value, int counter) {}

void Mission::SetCount(int value, int counter) {}

void Mission::SetMaxCount(int value, int counter) {}

int Mission::fn_8016B214(int) {
    return 0;
}

void Mission::fn_8016B210(int, int) {}

void Mission::Update(float dt) {
    if (m_state != STATE_FAILED && m_state != STATE_COMPLETED) {
        OnUpdate(dt);
    }
}

void Mission::Save() {
    m_savedState = m_state;
    m_savedIsInProgress = m_isInProgress;
    m_basicMessages.Save();
    OnSave();
}

void Mission::Continue() {
    m_state = m_savedState;
    m_isInProgress = m_savedIsInProgress;
    m_basicMessages.Restore();
    OnContinue();
}

void Mission::Restart() {
    m_savedState = STATE_OPEN;
    m_state = STATE_OPEN;
    m_savedIsInProgress = false;
    m_isInProgress = false;
    m_basicMessages.Reset();
    OnRestart();
}

void Mission::OnComplete() {
    if (StageActionManager::Instance()->m_actionId == StageAction::Dead) {
        return;
    }

    m_basicMessages.OnEvent(BasicMessageManage::EVENT_COMPLETED);
    StageActionManager::Instance()->ChangeEntry(StageAction::Goal, false);
}

void Mission::OnFail() {
    if (StageActionManager::Instance()->m_actionId == StageAction::Dead) {
        return;
    }

    MissionManager *manager = MissionManager::Instance();
    if (m_type == manager->m_selected) {
        manager->SelectMission(Type::Normal);
    }
    m_isInProgress = false;
    m_basicMessages.OnEvent(BasicMessageManage::EVENT_FAILED);

    if (!manager->m_allHaveTimeLimit) {
        char file[0x40];
        memset(file, 0, sizeof(file));
        /* The index must select one of the six three-character suffixes. */
        const Language language = g_gameState.languageSettings.language;
        sprintf(file, "CsdFiles/MissionFailed%s", g_languageSuffixes[language]);
        if (m_type == Type::Hero) {
            CreateCsdOneShot(file, "mf", "Hero");
        } else if (m_type == Type::Dark) {
            CreateCsdOneShot(file, "mf", "Dark");
        }
        AudioManager::Instance()->Play(SE_CN40_FAILED, 0, 0);
    }

    manager->CheckAllFailed();
}

void Mission::OnRestart() {}

void Mission::OnContinue() {}

void Mission::OnSave() {}

int Mission::GetKind() {
    return Kind::Basic;
}

} // namespace Mission
