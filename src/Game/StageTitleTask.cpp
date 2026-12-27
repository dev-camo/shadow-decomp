/* StageTitleTask and the stage title display that owns it (file name inferred from the class name
 * in RTTI). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/StageTitleTask.h"
#include "Game/TPjsCsd.h"
#include "Game/Task.h"
#include "Game/FileManager.h"
#include "Game/GameState.h"
#include "Game/Render.h"
#include <cstdio>
#include <dolphin/types.h>

/* StageTitleTask (class name from RTTI, base Task, vtable at USA 0x8054417C): the task that keeps
 * the stage title updating and drawing while it shows. It holds no state of its own; its update
 * drives the UnkObject_80208D4C singleton. */
class StageTitleTask : public Task {
  public:
    StageTitleTask(Task *parent) : Task(parent) {
        m_name = "StageTitleTask";
    }
    virtual ~StageTitleTask();
    /* Updates the stage title singleton (UnkObject_80208D4C::Update); deltaTime is unused. */
    virtual void Update(f32 deltaTime);
};
CHECK_SIZEOF(StageTitleTask, 0x28);

bool UnkObject_80208D4C::Open(int stageNumber) {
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
    FileManager *files = FileManager::Instance();
    if (!files->m_exists(textures)) {
        return false;
    }
    if (m_csd.fn_8003F938("csdFiles/stageTitle/StageTitle", textures)) {
        m_csd.SetSceneName("StageTitle");
        m_csd.fn_8003E414(1, true);
        m_csd.fn_8003E414(2, false);
        m_csd.fn_8003FB10();
        m_state = STATE_OPEN;
        m_csd.fn_8003FE2C();
        return true;
    }
    return false;
}

bool UnkObject_80208D4C::Update() {
    switch (m_state) {
    case STATE_IDLE:
        return false;
    case STATE_OPEN:
        m_csd.fn_8003FE2C();
        m_csd.fn_8003FDF4();
        break;
    case STATE_CLOSE:
        m_csd.fn_8003FB10();
        m_state = STATE_CLOSING;
        /* fall through */
    case STATE_CLOSING:
        if (!m_csd.field_0x50) {
            Destroy();
        } else {
            m_csd.fn_8003FE2C();
            m_csd.fn_8003FDF4();
        }
        break;
    case STATE_OPENING:
        break;
    }
    return true;
}

void UnkObject_80208D4C::Close() {
    if (m_state != STATE_IDLE) {
        m_state = STATE_CLOSE;
        if (m_task == 0) {
            m_task =
                new StageTitleTask(RenderLevelManager::Instance()->GetLevel(RenderLevel_OnFade));
        }
    }
}

void UnkObject_80208D4C::Destroy() {
    m_csd.fn_8003E490();
    m_state = STATE_IDLE;
    if (m_task != 0) {
        m_task->Finish();
        m_task = 0;
    }
}

UnkObject_80208D4C::UnkObject_80208D4C() : m_state(STATE_IDLE) {}

StageTitleTask::~StageTitleTask() {}

void StageTitleTask::Update(f32) {
    UnkObject_80208D4C::Instance()->Update();
}
