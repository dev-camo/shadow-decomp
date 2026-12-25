#include "Game/StageTriggerEventTask.h"

#include "Game/TBlockManage.h"
#include "Game/TPjsEventActionManager.h"
#include "Game/UnkFileManager_800371D8.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80044254.h"
#include "Game/UnkManager_80074470.h"
#include "Game/UnkManager_80178678.h"
#include "Game/UnkManager_801D3140.h"
#include "Game/Singleton.h"
#include "Game/TaskManager.h"
#include <cstdio>

/* The path of the last event scene file, built by fn_8025DBC0. */
static char s_eventPath[0x20];

StageTriggerEventTask::~StageTriggerEventTask() {}

void StageTriggerEventTask::Update(float dt) {
    if (UnkObject_801723E0::Instance()->field_0x0 == 0) {
        if (field_0x28) {
            UnkManager_80074470 *stageManager = UnkManager_80074470::Instance();
            stageManager->field_0x10 = 2;
            UnkManager_80074470::Instance()->fn_80175EEC(StageAction::End, false);
            Finish();
        } else {
            TBlockManage *block = lbl_8051CE88[0];
            if ((block->field_0x978 | (block->field_0x40 != 0)) == 0) {
                UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Play, false);
                g_gameState.currentStage.isStartEventPending = false;
                Finish();
            }
        }
    } else {
        TPjsEventActionManager *eventManager = UnkObject_801723E0::Instance()->GetManager();
        if (eventManager != 0 && !eventManager->field_0x34 && !field_0x29 &&
            eventManager->m_state == TPjsEventActionManager::STATE_PLAY) {
            field_0x29 = true;
            fn_80173834(0.0f, 1);
        }
    }
}

bool fn_8025DD20() {
    if (fn_8025D41C(UnkManager_801D3140::Instance(), 0, 0, false)) {
        return true;
    }
    return false;
}

bool fn_8025DBC0(UnkManager_80178678 *manager, int filter) {
    UnkEntry_801D3140 entry;
    if (fn_8025D41C(UnkManager_801D3140::Instance(), &entry, filter, true)) {
        UnkManager_80074470::Instance()->fn_80175EEC(StageAction::Event, false);
        sprintf(s_eventPath, "event/event%04d_sceneA.one", entry.movie.eventId);
        UnkFileManager_800371D8 *files = UnkFileManager_800371D8::Instance();
        if (files->m_exists(s_eventPath)) {
            UnkObject_801723E0::Instance()->fn_8017430C(entry.movie.eventId);
        }
        if (filter != 1) {
            if (manager->field_0x0) {
                new StageTriggerEventTask(TaskManager::Instance()->GetTaskRoot(3), true);
            } else {
                new StageTriggerEventTask(TaskManager::Instance()->GetTaskRoot(3), false);
            }
        }
        return true;
    }
    return false;
}
