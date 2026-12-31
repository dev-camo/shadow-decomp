/* StageTitleTask and the stage title display that owns it (file name inferred from the class name
 * in RTTI). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/GameInfo/StageTitleTask.h"
#include "Game/System/TPjsCsd.h"
#include "Game/System/Task.h"
#include "Game/System/FileManager.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include <cstdio>
#include <dolphin/types.h>

/* StageTitleTask (class name from RTTI, base Task, vtable at USA (GUPE8P) 0x8054417C): the task
 * that StageTitleManager::Close creates to keep updating and drawing the closing animation after
 * CNowLoadingThread stops driving Update directly. It holds no state of its own; its update calls
 * StageTitleManager::Update. */
class StageTitleTask : public Task {
  public:
    StageTitleTask(Task *parent);
    virtual ~StageTitleTask();
    /* Updates the stage title singleton (StageTitleManager::Update); deltaTime is unused. */
    virtual void Update(f32 deltaTime);
};
CHECK_SIZEOF(StageTitleTask, 0x28);

StageTitleTask::StageTitleTask(Task *parent) : Task(parent) {
    m_name = "StageTitleTask";
}

bool StageTitleManager::Open(int stageNumber) {
    /* Room for the 30-character directory and base name, any int stageNumber, a three-character
     * language suffix and ".txd"; the language index must be 0-5 (the table has six entries). */
    char textures[0x80];

    if (m_state != STATE_IDLE) {
        return false;
    }
    m_state = STATE_OPENING;
    if (g_gameState.currentStage.isBoss) {
        return false;
    }
    sprintf(textures, "csdFiles/stageTitle/StageTitle%04d%s.txd", stageNumber,
            g_languageSuffixes[g_gameState.languageSettings.language]);
    if (FileManager::Instance()->HasFile(textures) == false) {
        return false;
    }
    if (m_csd.LoadFile("csdFiles/stageTitle/StageTitle", textures)) {
        m_csd.SetSceneName("StageTitle");
        m_csd.AddMotionByIndex(1, true);
        m_csd.AddMotionByIndex(2, false);
        m_csd.StartNextMotion();
        m_state = STATE_OPEN;
        m_csd.Update();
        return true;
    }
    return false;
}

bool StageTitleManager::Update() {
    switch (m_state) {
    case STATE_IDLE:
        return false;
    case STATE_OPEN:
        m_csd.Update();
        m_csd.Draw();
        break;
    case STATE_CLOSE:
        m_csd.StartNextMotion();
        m_state = STATE_CLOSING;
        /* fall through */
    case STATE_CLOSING:
        if (!m_csd.m_isPlaying) {
            Destroy();
        } else {
            m_csd.Update();
            m_csd.Draw();
        }
        break;
    case STATE_OPENING:
        break;
    }
    return true;
}

void StageTitleManager::Close() {
    if (m_state != STATE_IDLE) {
        m_state = STATE_CLOSE;
        if (!m_task) {
            m_task =
                new StageTitleTask(RenderLevelManager::Instance()->GetLevel(RenderLevel_OnFade));
        }
    }
}

void StageTitleManager::Destroy() {
    m_csd.Unload();
    m_state = STATE_IDLE;
    if (m_task) {
        m_task->Finish();
        m_task = 0;
    }
}

StageTitleManager::StageTitleManager() : m_state(STATE_IDLE) {}

StageTitleTask::~StageTitleTask() {}

void StageTitleTask::Update(f32) {
    StageTitleManager::Instance()->Update();
}
