#include "Game/StageTriggerEventTask.h"

#include "Game/TBlockManage.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/FileManager.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80178678.h"
#include "Game/EventMovieManager.h"
#include "Game/Singleton.h"
#include "Game/TaskManager.h"
#include <cstdio>

/* The path of the last event scene file, built by UnkManager_80178678::StartEvent. */
static char s_eventPath[0x20];

StageTriggerEventTask::~StageTriggerEventTask() {}

void StageTriggerEventTask::Update(float dt) {
    if (UnkObject_801723E0::Instance()->field_0x0 == 0) {
        if (field_0x28) {
            UnkManager_80074470 *stageManager = UnkManager_80074470::Instance();
            stageManager->m_endMode = StageBase::EndMode::Exit;
            UnkManager_80074470::Instance()->fn_80175EEC(StageAction::End, false);
            Finish();
        } else {
            TBlockManage *blockManager = TBlockManage::s_instances[0];
            if ((blockManager->m_loading | (blockManager->m_waitFrames != 0)) == 0) {
                UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Play, false);
                g_gameState.currentStage.isStartEventPending = false;
                Finish();
            }
        }
    } else {
        TPjsEventActionManager *eventManager = UnkObject_801723E0::Instance()->GetManager();
        if (eventManager != 0 && !eventManager->field_0x34 && !m_fadeStarted &&
            eventManager->m_state == TPjsEventActionManager::STATE_PLAY) {
            m_fadeStarted = true;
            fn_80173834(0.0f, 1);
        }
    }
}

bool UnkManager_80178678::HasPreStageEvent() {
    if (EventMovieManager::Instance()->GetNext(0, EVENT_MOVIE_PRE_STAGE, false)) {
        return true;
    }
    return false;
}

bool UnkManager_80178678::StartEvent(EventMovieKind filter) {
    EventMovieEntry entry;
    if (EventMovieManager::Instance()->GetNext(&entry, filter, true)) {
        UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Event, false);
        sprintf(s_eventPath, "event/event%04d_sceneA.one", entry.movie.eventId);
        FileManager *files = FileManager::Instance();
        if (files->m_exists(s_eventPath)) {
            UnkObject_801723E0::Instance()->StartEvent(entry.movie.eventId);
        }
        if (filter != EVENT_MOVIE_POST_STAGE) {
            if (field_0x0) {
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
