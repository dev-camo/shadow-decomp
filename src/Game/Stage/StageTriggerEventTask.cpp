#include "Game/Stage/StageTriggerEventTask.h"

#include "Game/System/TBlockManage.h"
#include "Game/Event/EventControl.h"
#include "Game/Event/TPjsEventActionManager.h"
#include "Game/System/FileManager.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/Stage/Action/StageActionManager.h"
#include "Game/Stage/StageTriggerEvent.h"
#include "Game/Event/EventMovieManager.h"
#include "Game/System/Singleton.h"
#include "Game/Common/TaskManager.h"
#include <cstdio>

/* The path of the last event scene file, built by StageTriggerEvent::StartEvent. */
static char s_eventPath[0x20];

StageTriggerEventTask::StageTriggerEventTask(Task *parent, bool isEventOnly) : Task(parent) {
    m_isEventOnly = isEventOnly;
    m_fadeStarted = false;
    m_name = "StageTriggerEventTask";
}

StageTriggerEventTask::~StageTriggerEventTask() {}

void StageTriggerEventTask::Update(float dt) {
    if (EventControl::Instance()->HasManager() == false) {
        if (m_isEventOnly) {
            StageActionManager::Instance()->SetEndMode(StageBase::EndMode::Exit);
            StageActionManager::Instance()->ChangeEntry(StageAction::End, false);
            Finish();
        } else {
            TBlockManage *blockManager = TBlockManage::s_instances[0];
            if (blockManager->IsLoading() == false) {
                StageActionManager::Instance()->ChangeEntry(StageAction::Play, false);
                g_gameState.currentStage.isStartEventPending = false;
                Finish();
            }
        }
    } else {
        TPjsEventActionManager *eventManager = EventControl::Instance()->GetManager();
        if (eventManager && !eventManager->m_isSkipRequested && !m_fadeStarted &&
            eventManager->m_state == TPjsEventActionManager::STATE_PLAY) {
            m_fadeStarted = true;
            FadeIn(TRUE, 0.0f);
        }
    }
}

bool StageTriggerEvent::HasPreStageEvent() {
    if (EventMovieManager::Instance()->GetNext(0, EVENT_MOVIE_PRE_STAGE, false)) {
        return true;
    }
    return false;
}

bool StageTriggerEvent::StartEvent(EventMovieKind filter) {
    EventMovieEntry entry;
    if (EventMovieManager::Instance()->GetNext(&entry, filter, true)) {
        StageActionManager::Instance()->ChangeEntry(StageAction::Event, false);
        sprintf(s_eventPath, "event/event%04d_sceneA.one", entry.movie.eventId);
        if (FileManager::Instance()->HasFile(s_eventPath)) {
            EventControl::Instance()->StartEvent(entry.movie.eventId);
        }
        if (filter != EVENT_MOVIE_POST_STAGE) {
            if (m_isEventOnly) {
                new StageTriggerEventTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene),
                                          true);
            } else {
                new StageTriggerEventTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Scene),
                                          false);
            }
        }
        return true;
    }
    return false;
}
