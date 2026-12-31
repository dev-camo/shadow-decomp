/* StageSequence::PlayHard::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/Sequence/StageSequencePlayHard.h"
#include "Game/System/Singleton.h"
#include "Game/Stage/StageManager.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/System/TMessageDisp.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The 23 stages of the Expert Mode (name inferred). */
static Stage::Id s_hardModeStages[23] = {
    Stage::City1,        Stage::Circuit,      Stage::Canyon1,    Stage::Highway,
    Stage::HorrorCastle, Stage::PrisonIsland, Stage::Circus,     Stage::City2,
    Stage::ARKPast1,     Stage::Canyon2,      Stage::EWorld,     Stage::Ruins,
    Stage::ARKRuins1,    Stage::Sky,          Stage::Jungle,     Stage::Space,
    Stage::ARKPast2,     Stage::GunsBase,     Stage::DoomsBase1, Stage::EggmansBase,
    Stage::ARKRuins2,    Stage::DoomsBase2,   Stage::DoomsCore,
};

namespace StageSequence {
namespace PlayHard {

struct Phase::Impl {
    /* Expert Mode sequence states stored in m_state (names inferred from Update and its helpers;
     * the PS2 release SLUS-21261 accesses m_state as one byte at 0x65F848, 0x65F59C, 0x65F184,
     * 0x65F324, 0x65EFB8, 0x65EE34, and 0x65EE98). */
    enum State { STATE_PLAYING = 0, STATE_STAFFROLL = 1, STATE_SAVE = 2, STATE_DONE = 3 };

    Impl();
    ~Impl();
    bool Update();
    void UpdatePlaying();
    void UpdateStaffroll();
    void UpdateSave();
    void RequestExit();

    /* 0x00 */ State m_state;                                 /* name inferred */
    /* 0x04 */ boost::shared_ptr<TMessageDisp> m_saveMessage; /* name inferred */
    /* 0x0C */ SaveCycle::CycleTask *m_saveTask;              /* name inferred */
    /* 0x10 */ boost::shared_ptr<StageBase::Base> m_stage;    /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayHard::Phase::Impl, 0x18);

Phase::Impl::Impl() : m_saveTask(0) {
    SaveData *save = SaveData::Instance();
    switch (g_stageSequenceArgs.m_hardStart) {
    case StageSequenceArgs::HARD_NEW: {
        save->m_current.game.progress.hardModeClearedStageCount = 0;
        save->m_current.game.progress.hardModeLives = 0;
        SaveData *resetSave = SaveData::Instance();
        resetSave->m_current.game.progress.hardModeLives = 3;
        break;
    }
    case StageSequenceArgs::HARD_RESUME:
        if (static_cast<u32>(save->m_current.game.progress.hardModeClearedStageCount) >= 23) {
            save->m_current.game.progress.hardModeClearedStageCount = 0;
            save->m_current.game.progress.hardModeLives = 0;
        }
        break;
    }

    g_gameState.sequence.isHardMode = true;
    Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
    m_stage = boost::shared_ptr<StageBase::Base>(new StageManager(
        StageInfoTable::Instance()
            ->GetRecord(s_hardModeStages[save->m_current.game.progress.hardModeClearedStageCount])
            ->stageNumber,
        false));
    m_state = STATE_PLAYING;
}

Phase::Impl::~Impl() {}

bool Phase::Impl::Update() {
    switch (m_state) {
    case STATE_PLAYING:
        UpdatePlaying();
        break;
    case STATE_STAFFROLL:
        UpdateStaffroll();
        break;
    case STATE_SAVE:
        UpdateSave();
        break;
    case STATE_DONE:
        return false;
    }
    return true;
}

void Phase::Impl::UpdatePlaying() {
    switch (m_stage->Update()) {
    case StageBase::EndMode::Running:
        break;
    case StageBase::EndMode::Exit:
        m_state = STATE_DONE;
        break;
    case StageBase::EndMode::Dark:
    case StageBase::EndMode::Normal:
    case StageBase::EndMode::Hero:
    case StageBase::EndMode::Clear: {
        SaveData *save = SaveData::Instance();
        if (static_cast<u32>(save->m_current.game.progress.hardModeClearedStageCount) < 23) {
            m_stage.reset();
            Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
            m_stage = boost::shared_ptr<StageBase::Base>(new StageManager(
                StageInfoTable::Instance()
                    ->GetRecord(
                        s_hardModeStages[save->m_current.game.progress.hardModeClearedStageCount])
                    ->stageNumber,
                false));
        } else {
            m_stage.reset();
            m_stage = boost::shared_ptr<StageBase::Base>(new StageStaffroll(4, 1));
            m_state = STATE_STAFFROLL;
            save->m_current.game.progress.hardModeClearedStageCount = 0;
        }
        break;
    }
    }
}

void Phase::Impl::UpdateStaffroll() {
    if (m_stage->Update() == StageBase::EndMode::Staffroll) {
        m_saveMessage = boost::shared_ptr<TMessageDisp>(new TMessageDisp("Save", true));
        Sonicteam::System::Singleton<
            SaveMessageManager, Sonicteam::System::CreateStatic<SaveMessageManager> >::Instance()
            ->SetMessageDisp(m_saveMessage);
        m_saveTask = new SaveCycle::CycleTask(
            RenderLevelManager::Instance()->GetLevel(RenderLevel_Gindows), SaveCycle::MODE_SAVE);
        m_state = STATE_SAVE;
    }
}

void Phase::Impl::UpdateSave() {
    if (m_saveTask) {
        if (m_saveTask->IsCycleFinished()) {
            m_saveTask->Finish();
            m_saveTask = 0;
            Sonicteam::System::Singleton<SaveMessageManager, Sonicteam::System::CreateStatic<
                                                                 SaveMessageManager> >::Instance()
                ->ClearMessageDisp();
            m_state = STATE_DONE;
        }
    } else if (Sonicteam::System::Singleton<
                   SaveMessageManager,
                   Sonicteam::System::CreateStatic<SaveMessageManager> >::Instance()
                   ->IsHidden()) {
        m_state = STATE_DONE;
    }
}

void Phase::Impl::RequestExit() {
    m_stage->RequestExit();
}

Phase::Phase() : m_impl(new Impl()) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

void Phase::RequestExit() {
    m_impl->RequestExit();
}

} // namespace PlayHard
} // namespace StageSequence
