/* StageSequence::PlayStory::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/Sequence/StageSequencePlayStory.h"
#include "Game/System/Singleton.h"
#include "Game/Stage/StageManager.h"
#include "Game/Stage/StageMovie.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/Stage/Sequence/StageSequencePlayHard.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Render.h"
#include "Game/SaveCycle/SaveMessageManager.h"
#include "Game/Event/EventMovieManager.h"
#include "Game/System/TMessageDisp.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"
#include "boost/shared_ptr.hpp"
#include "Game/Stage/StageRouteDisplay.h"
#include "boost/weak_ptr.hpp"
#include <cstdio>
#include <dolphin/types.h>
#include "layout_check.h"

namespace StageSequence {
namespace PlayStory {

struct Phase::Impl {
    /* Story sequence states stored in m_state (names inferred from Update and its helpers; the PS2
     * release SLUS-21261 accesses m_state as one byte at 0x5B8FCC, 0x5B8E3C, 0x5B8E78, 0x5B8BEC,
     * 0x5B891C, 0x5B87F0, 0x5B8190, 0x5B8218, and 0x5B7B6C). */
    enum State {
        STATE_QUEUE_EVENTS = 0,
        STATE_PRE_EVENTS = 1,
        STATE_ROUTE_DISPLAY = 2,
        STATE_PLAYING = 3,
        STATE_POST_EVENTS = 4,
        STATE_STAFFROLL = 5,
        STATE_SAVE = 6
    };

    Impl();
    ~Impl();
    bool Update();
    void QueueTransitionEvents();
    bool UpdatePreEvents();
    bool UpdateRouteDisplay();
    bool UpdatePlaying();
    void RequestExit();
    bool AdvanceStage(StageBase::EndMode::Id endMode);
    bool UpdatePostEvents();
    bool StartSave();
    void UpdateStaffroll();
    bool UpdateSave();
    int SelectStaffroll(int *outFirstTime);

    /* 0x00 */ State m_state;                              /* name inferred */
    /* 0x04 */ boost::shared_ptr<StageBase::Base> m_stage; /* name inferred */
    /* 0x0C */ s32 m_nextStageNumber;                      /* name inferred */
    /* 0x10 */ s32 m_prevStageNumber;                      /* name inferred */
    /* 0x14 */ SaveCycle::CycleTask *m_saveTask;           /* name inferred */
    /* 0x18 */ boost::shared_ptr<TMessageDisp> m_saveMsg;  /* name inferred */
    /* 0x20 */ bool m_skipNextFlag;                        /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayStory::Phase::Impl, 0x24);

Phase::Impl::Impl() : m_state(STATE_QUEUE_EVENTS), m_saveTask(0), m_skipNextFlag(false) {
    SaveData *save = SaveData::Instance();
    switch (g_stageSequenceArgs.m_storyStart) {
    case StageSequenceArgs::STORY_NEW: {
        m_nextStageNumber = 100;
        save->m_current.game.progress.clearedStageCount = 0;
        save->m_current.game.progress.route[0] = Stage::City1;
        m_prevStageNumber = -1;
        SaveData *resetSave = SaveData::Instance();
        resetSave->m_current.game.progress.lives = 5;
        for (int i = 0; i < sizeof(g_gameState.sequence.metCharacters) /
                                sizeof(g_gameState.sequence.metCharacters[0]);
             i++) {
            g_gameState.sequence.metCharacters[i] = 0;
        }
        break;
    }
    case StageSequenceArgs::STORY_CONTINUE: {
        StoryProgress *progress = &save->m_current.game.progress;
        m_nextStageNumber = StageInfoTable::Instance()
                                ->GetRecord(progress->route[progress->clearedStageCount])
                                ->stageNumber;
        m_prevStageNumber = StageInfoTable::Instance()
                                ->GetRecord(progress->route[progress->clearedStageCount - 1])
                                ->stageNumber;
        for (int i = 0; i < 0x14; i++) {
            g_gameState.sequence.metCharacters[i] = progress->metCharacters.Test(i);
        }
        break;
    }
    case StageSequenceArgs::STORY_LAST: {
        m_nextStageNumber = 700;
        m_prevStageNumber = -1;
        SaveData *resetSave = SaveData::Instance();
        resetSave->m_current.game.progress.lives = 5;
        for (int i = 0; i < sizeof(g_gameState.sequence.metCharacters) /
                                sizeof(g_gameState.sequence.metCharacters[0]);
             i++) {
            g_gameState.sequence.metCharacters[i] = 1;
        }
        break;
    }
    }
}

Phase::Impl::~Impl() {
    Sonicteam::System::Singleton<SaveMessageManager,
                                 Sonicteam::System::CreateStatic<SaveMessageManager> >::Instance()
        ->ClearMessageDisp();
}

bool Phase::Impl::Update() {
    switch (m_state) {
    case STATE_QUEUE_EVENTS:
        QueueTransitionEvents();
        m_state = STATE_PRE_EVENTS;
        return true;
    case STATE_PRE_EVENTS:
        return UpdatePreEvents();
    case STATE_ROUTE_DISPLAY:
        return UpdateRouteDisplay();
    case STATE_PLAYING:
        return UpdatePlaying();
    case STATE_POST_EVENTS:
        return UpdatePostEvents();
    case STATE_STAFFROLL:
        UpdateStaffroll();
        return true;
    case STATE_SAVE:
        return UpdateSave();
    default:
        return false;
    }
}

void Phase::Impl::QueueTransitionEvents() {
    EventMovieManager::Instance()->SetAllKinds(EVENT_MOVIE_PRE_STAGE);
    EventMovieManager::Instance()->QueueStageMovies(
        StageInfoTable::Instance()->FindStage(m_prevStageNumber),
        StageInfoTable::Instance()->FindStage(m_nextStageNumber));
}

bool Phase::Impl::UpdatePreEvents() {
    if (!m_stage) {
        EventMovieEntry entry;
        if (EventMovieManager::Instance()->GetNext(&entry, EVENT_MOVIE_PRE_STAGE, false) &&
            entry.movie.stageNumber != m_nextStageNumber) {
            if (entry.movie.stageNumber > 0) {
                m_stage = boost::shared_ptr<StageBase::Base>(
                    new StageManager(entry.movie.stageNumber, true));
            } else {
                char path[0x20];
                std::sprintf(path, "E%04d.sfd", entry.movie.eventId);
                m_stage = boost::shared_ptr<StageBase::Base>(new StageMovie(path));
                EventMovieManager::Instance()->GetNext(&entry, EVENT_MOVIE_PRE_STAGE, true);
            }
        } else {
            m_stage = boost::shared_ptr<StageBase::Base>(new StageRouteDisplay(m_nextStageNumber));
            m_state = STATE_ROUTE_DISPLAY;
        }
    } else {
        switch (m_stage->Update()) {
        case StageBase::EndMode::Running:
            break;
        case StageBase::EndMode::Abort:
            return false;
        default:
            m_stage.reset();
            break;
        }
    }
    return true;
}

bool Phase::Impl::UpdateRouteDisplay() {
    if (!m_stage) {
        Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
        m_stage = boost::shared_ptr<StageBase::Base>(new StageManager(m_nextStageNumber, false));
        m_state = STATE_PLAYING;
    } else if (m_stage->Update() != StageBase::EndMode::Running) {
        m_stage.reset();
    }
    return true;
}

bool Phase::Impl::UpdatePlaying() {
    StageBase::EndMode::Id endMode = m_stage->Update();
    switch (endMode) {
    case StageBase::EndMode::Running:
        return true;
    case StageBase::EndMode::Exit:
    case StageBase::EndMode::Movie:
        break;
    case StageBase::EndMode::Dark:
    case StageBase::EndMode::Normal:
    case StageBase::EndMode::Hero:
    case StageBase::EndMode::Clear:
        m_state = STATE_POST_EVENTS;
        return AdvanceStage(endMode);
    case StageBase::EndMode::Abort:
        return false;
    }
    return false;
}

void Phase::Impl::RequestExit() {
    m_stage->RequestExit();
}

bool Phase::Impl::AdvanceStage(StageBase::EndMode::Id endMode) {
    SaveData *save = SaveData::Instance();
    dynamic_cast<StageManager *>(m_stage.get());
    Stage::Id stage = g_gameState.currentStage.stage;
    const StageInfo *record = StageInfoTable::Instance()->GetRecord(stage);
    if ((record->flags & StageInfo::FLAG_BOSS) != 0) {
        endMode = StageBase::EndMode::Clear;
    }
    Stage::Id nextStage;
    switch (endMode) {
    case StageBase::EndMode::Dark:
        nextStage = record->missions[Mission::Type::Dark].nextStage;
        break;
    case StageBase::EndMode::Normal:
        nextStage = record->missions[Mission::Type::Normal].nextStage;
        break;
    case StageBase::EndMode::Hero:
        nextStage = record->missions[Mission::Type::Hero].nextStage;
        break;
    case StageBase::EndMode::Clear:
        if (g_stageSequenceArgs.m_storyStart != StageSequenceArgs::STORY_LAST) {
            Mission::Type::Id mission;
            switch (save->m_current.game.progress.lastEndMode) {
            case StageBase::EndMode::Dark:
                mission = Mission::Type::Dark;
                break;
            case StageBase::EndMode::Normal:
                mission = Mission::Type::Normal;
                break;
            case StageBase::EndMode::Hero:
                mission = Mission::Type::Hero;
                break;
            default:
                mission = Mission::Type::Normal;
                break;
            }
            nextStage = record->missions[mission].nextStage;
        } else {
            nextStage = record->missions[Mission::Type::Hero].nextStage;
        }
        break;
    }
    m_stage.reset();
    m_prevStageNumber = m_nextStageNumber;
    if (nextStage == Stage::End) {
        m_nextStageNumber = -1;
    } else {
        m_nextStageNumber = StageInfoTable::Instance()->GetRecord(nextStage)->stageNumber;
    }
    return true;
}

bool Phase::Impl::UpdatePostEvents() {
    if (!m_stage) {
        if (m_skipNextFlag) {
            EventMovieManager::Instance()->SetAllKinds(EVENT_MOVIE_POST_STAGE);
        }
        EventMovieEntry entry;
        if (EventMovieManager::Instance()->GetNext(&entry, EVENT_MOVIE_POST_STAGE, false)) {
            EventMovieManager::Instance()->SetAllKinds(EVENT_MOVIE_PRE_STAGE);
            if (entry.movie.stageNumber > 0) {
                m_stage = boost::shared_ptr<StageBase::Base>(
                    new StageManager(entry.movie.stageNumber, true));
            } else {
                char path[0x20];
                std::sprintf(path, "E%04d.sfd", entry.movie.eventId);
                m_stage = boost::shared_ptr<StageBase::Base>(new StageMovie(path));
                EventMovieManager::Instance()->GetNext(&entry, EVENT_MOVIE_PRE_STAGE, true);
                if (entry.movie.eventId == 0x2009) {
                    m_skipNextFlag = true;
                }
            }
        } else {
            m_stage.reset();
            if (m_nextStageNumber < 0) {
                int firstTime;
                int kind = SelectStaffroll(&firstTime);
                m_stage = boost::shared_ptr<StageBase::Base>(new StageStaffroll(kind, firstTime));
                m_state = STATE_STAFFROLL;
            } else {
                m_state = STATE_QUEUE_EVENTS;
            }
        }
    } else {
        switch (m_stage->Update()) {
        case StageBase::EndMode::Running:
            break;
        case StageBase::EndMode::Abort:
            return false;
        default:
            m_stage.reset();
            break;
        }
    }
    return true;
}

bool Phase::Impl::StartSave() {
    bool started = false;
    SaveData *save = SaveData::Instance();
    if (save) {
        if (g_stageSequenceArgs.m_storyStart != StageSequenceArgs::STORY_LAST) {
            int routeId = SaveData::Instance()->FindRoute();
            if (routeId < 0) {
                routeId = 0;
            }
            save->m_current.game.clearedRoutes.Set(routeId);
            save->m_current.game.progress.clearedStageCount = 0;
            s8 branches[SaveData::ROUTE_STEP_COUNT];
            SaveData::Instance()->GetRoute(branches, routeId);
            save->m_current.game.reachedEndings.Set(branches[SaveData::ROUTE_STEP_ENDING]);
        } else {
            save->m_current.game.reachedEndings.Set(SaveData::ENDING_LAST_STORY);
        }
        if (save->m_current.game.reachedEndings.Count() >= SaveData::ENDING_COUNT) {
            save->m_current.game.isLastStoryUnlocked = true;
        }
        started = true;
        m_saveMsg = boost::shared_ptr<TMessageDisp>(new TMessageDisp("Save", true));
        Sonicteam::System::Singleton<
            SaveMessageManager, Sonicteam::System::CreateStatic<SaveMessageManager> >::Instance()
            ->SetMessageDisp(boost::weak_ptr<TMessageDisp>(m_saveMsg));
        m_saveTask = new SaveCycle::CycleTask(
            RenderLevelManager::Instance()->GetLevel(RenderLevel_Gindows), SaveCycle::MODE_SAVE);
    }
    return started;
}

void Phase::Impl::UpdateStaffroll() {
    if (m_stage->Update() == StageBase::EndMode::Staffroll) {
        StartSave();
        m_state = STATE_SAVE;
    }
}

bool Phase::Impl::UpdateSave() {
    if (m_saveTask) {
        if (m_saveTask->IsCycleFinished()) {
            m_saveTask->Finish();
            m_saveTask = 0;
        }
    } else if (Sonicteam::System::Singleton<
                   SaveMessageManager,
                   Sonicteam::System::CreateStatic<SaveMessageManager> >::Instance()
                   ->IsHidden()) {
        return false;
    }
    return true;
}

int Phase::Impl::SelectStaffroll(int *outFirstTime) {
    if (g_stageSequenceArgs.m_storyStart != StageSequenceArgs::STORY_LAST) {
        SaveData *save = SaveData::Instance();
        int routeId = save->FindRoute();
        s8 branches[SaveData::ROUTE_STEP_COUNT];
        save->GetRoute(branches, routeId);
        s32 ending = branches[SaveData::ROUTE_STEP_ENDING];
        *outFirstTime = !save->m_current.game.reachedEndings.Set(ending).m_bits;
        switch (ending) {
        case 0:
        case 1:
        case 2:
        case 3:
            return 0;
        case 4:
        case 5:
            return 3;
        case 6:
        case 7:
            return 2;
        case 8:
        case 9:
            return 1;
        default:
            return 0;
        }
    }
    //! @bug STORY_LAST returns 4 without writing *outFirstTime (USA (GUPE8P) 0x802D0F94,
    //! Japan (GUPJ8P) 0x802D14F8, PAL (GUPP8P) 0x802D14EC), leaving UpdatePostEvents's local
    //! firstTime uninitialized when passed to StageStaffroll (StaffRollTask::m_noSkip).
    //! Portable builds write 0 before returning 4.
#ifndef SHADOW_MATCHING
    *outFirstTime = 0;
#endif
    return 4;
}

Phase::Phase() : m_impl(new Impl()) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

void Phase::RequestExit() {
    m_impl->RequestExit();
}

} // namespace PlayStory
} // namespace StageSequence
