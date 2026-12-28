/* StageSequence::PlayStory::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequencePlayStory.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/StageMovie.h"
#include "Game/StageSequenceManager.h"
#include "Game/StageSequencePlayHard.h"
#include "Game/GameState.h"
#include "Game/Render.h"
#include "Game/SaveMessageManager.h"
#include "Game/EventMovieManager.h"
#include "Game/TMessageDisp.h"
#include "Game/StageInfoTable.h"
#include "Game/UnkObject_800BB74C.h"
#include "boost/shared_ptr.hpp"
#include "Game/StageRouteDisplay.h"
#include "boost/weak_ptr.hpp"
#include <cstdio>
#include <dolphin/types.h>
#include "layout_check.h"

namespace StageSequence {
namespace PlayStory {

struct Phase::Impl {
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

    /* 0x00 */ s32 m_state;                                /* name inferred; 0..6 */
    /* 0x04 */ boost::shared_ptr<StageBase::Base> m_stage; /* name inferred */
    /* 0x0C */ s32 m_nextStageNumber;                      /* name inferred */
    /* 0x10 */ s32 m_prevStageNumber;                      /* name inferred */
    /* 0x14 */ SaveCycle::CycleTask *m_saveTask;           /* name inferred */
    /* 0x18 */ boost::shared_ptr<TMessageDisp> m_saveMsg;  /* name inferred */
    /* 0x20 */ bool m_skipNextFlag;                        /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayStory::Phase::Impl, 0x24);

Phase::Impl::Impl() : m_state(0), m_saveTask(0), m_skipNextFlag(false) {
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    switch (g_stageSequenceArgs.m_storyStart) {
    case StageSequenceArgs::STORY_NEW: {
        m_nextStageNumber = 100;
        save->field_0x0.field_0x30.progress.field_0x0 = 0;
        save->field_0x0.field_0x30.progress.field_0x4[0] = Stage::City1;
        m_prevStageNumber = -1;
        UnkObject_800BB74C *resetSave = UnkObject_800BB74C::Instance();
        resetSave->field_0x0.field_0x30.progress.field_0x64 = 5;
        for (int i = 0; i < 0x14; i++) {
            g_gameState.sequence.metCharacters[i] = 0;
        }
        break;
    }
    case StageSequenceArgs::STORY_CONTINUE: {
        UnkProgress_801E5040 *story = &save->field_0x0.field_0x30.progress;
        m_nextStageNumber =
            StageInfoTable::Instance()->GetRecord(story->field_0x4[story->field_0x0])->stageNumber;
        m_prevStageNumber = StageInfoTable::Instance()
                                ->GetRecord(story->field_0x4[story->field_0x0 - 1])
                                ->stageNumber;
        for (int i = 0; i < 0x14; i++) {
            g_gameState.sequence.metCharacters[i] = story->field_0x74.Test(i);
        }
        break;
    }
    case StageSequenceArgs::STORY_LAST: {
        m_nextStageNumber = 700;
        m_prevStageNumber = -1;
        UnkObject_800BB74C *resetSave = UnkObject_800BB74C::Instance();
        resetSave->field_0x0.field_0x30.progress.field_0x64 = 5;
        for (int i = 0; i < 0x14; i++) {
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
    case 0:
        QueueTransitionEvents();
        m_state = 1;
        return true;
    case 1:
        return UpdatePreEvents();
    case 2:
        return UpdateRouteDisplay();
    case 3:
        return UpdatePlaying();
    case 4:
        return UpdatePostEvents();
    case 5:
        UpdateStaffroll();
        return true;
    case 6:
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
    if (m_stage.get() == 0) {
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
            m_state = 2;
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
    if (m_stage.get() == 0) {
        Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
        m_stage = boost::shared_ptr<StageBase::Base>(new StageManager(m_nextStageNumber, false));
        m_state = 3;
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
        m_state = 4;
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
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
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
            switch (save->field_0x0.field_0x30.progress.lastEndMode) {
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
    if (m_stage.get() == 0) {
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
                m_state = 5;
            } else {
                m_state = 0;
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
    UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
    if (save != 0) {
        if (g_stageSequenceArgs.m_storyStart != StageSequenceArgs::STORY_LAST) {
            int routeId = fn_801E5040(UnkObject_800BB74C::Instance());
            if (routeId < 0) {
                routeId = 0;
            }
            save->field_0x0.field_0x30.field_0x16A0.Set(routeId);
            save->field_0x0.field_0x30.progress.field_0x0 = 0;
            s8 routeStages[8];
            fn_801E515C(UnkObject_800BB74C::Instance(), routeStages, routeId);
            save->field_0x0.field_0x30.field_0x16E0.Set(routeStages[6]);
        } else {
            save->field_0x0.field_0x30.field_0x16E0.Set(10);
        }
        if (save->field_0x0.field_0x30.field_0x16E0.Count() >= 10) {
            save->field_0x0.field_0x30.field_0x1698 = 1;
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
        m_state = 6;
    }
}

bool Phase::Impl::UpdateSave() {
    if (m_saveTask != 0) {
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
        UnkObject_800BB74C *save = UnkObject_800BB74C::Instance();
        int routeId = fn_801E5040(save);
        s8 routeStages[8];
        fn_801E515C(save, routeStages, routeId);
        s32 ending = routeStages[6];
        *outFirstTime = (save->field_0x0.field_0x30.field_0x16E0.Set(ending).m_bits == 0);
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
