/* StageSequence::PlayFlashback::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/Sequence/StageSequencePlayFlashback.h"
#include "Game/System/Singleton.h"
#include "Game/Stage/StageManager.h"
#include "Game/GameState/GameState.h"
#include "Game/System/Fade.h"
#include "Game/Event/EventMovieManager.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"
#include "Game/Sound/AudioManager.h"
#include "Game/Sound/SoundId.h"
#include "Game/Peripheral/PadButtonSet.h"
#include "boost/shared_ptr.hpp"
#include "Game/Stage/StageMovie.h"
#include "Game/Stage/StageSequenceManager.h"
#include <dolphin/types.h>
#include <cstdio>
#include "layout_check.h"

using SonicteamUSA::System::Fade::FadeManager;

namespace StageSequence {
namespace PlayFlashback {

struct Phase::Impl {
    Impl();
    ~Impl();
    bool Update();
    void RequestExit();
    bool BuildQueue();

    /* 0x00 */ boost::shared_ptr<StageBase::Base> m_stage; /* name inferred */
    /* 0x08 */ u8 field_0x08[0x8C - 0x08];
    /* 0x8C */ bool m_isCancelling; /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayFlashback::Phase::Impl, 0x90);

Phase::Impl::Impl() : m_isCancelling(false) {
    g_gameState.sequence.isFlashback = true;
    BuildQueue();
}

Phase::Impl::~Impl() {
    g_gameState.sequence.isFlashback = false;
}

bool Phase::Impl::Update() {
    if (m_stage && m_stage->Update() == StageBase::EndMode::Running) {
        if (GetFadeState() == FadeManager::STATE_CLEAR && !m_isCancelling &&
            IsButtonSetPressed(BUTTON_SET_CANCEL, 4)) {
            AudioManager::Instance()->Play(SE_SY04_CANCEL, 0, 0);
            m_stage->RequestExit();
            m_isCancelling = true;
        }
        return true;
    }

    if (!m_isCancelling) {
        m_stage.reset();
        FlashbackEntry *entry = g_stageSequenceArgs.m_flashbackQueue.Front();
        if (entry) {
            if (entry->stageNumber == 0) {
                char filename[32];
                sprintf(filename, "E%04d.sfd", entry->eventId);
                m_stage = boost::shared_ptr<StageBase::Base>(new StageMovie(filename));
                g_stageSequenceArgs.m_flashbackQueue.Pop();
            } else {
                Fill<u8>(g_gameState.displayFlags.isShown, 0, 3);
                m_stage =
                    boost::shared_ptr<StageBase::Base>(new StageManager(entry->stageNumber, false));
            }
            return true;
        }
    }
    return false;
}

void Phase::Impl::RequestExit() {
    m_stage->RequestExit();
}

bool Phase::Impl::BuildQueue() {
    StageBase::EndMode::Id endMode = StageBase::EndMode::None;
    s32 step = 1;
    s8 branches[SaveData::ROUTE_STEP_COUNT];
    s32 routeId = g_stageSequenceArgs.m_flashbackRouteId;
    SaveData::Instance()->GetRoute(branches, routeId);
    g_stageSequenceArgs.m_flashbackQueue.Clear();

    Stage::Id prevStage = Stage::None;
    Stage::Id curStage = Stage::City1;

    while (prevStage != Stage::End) {
        EventMovieManager::Instance()->Clear();
        StageBase::EndMode::Id savedEndMode =
            SaveData::Instance()->m_current.game.progress.lastEndMode;
        SaveData::Instance()->m_current.game.progress.lastEndMode = endMode;
        EventMovieManager::Instance()->QueueStageMovies(prevStage, curStage);
        SaveData::Instance()->m_current.game.progress.lastEndMode = savedEndMode;

        EventMovieEntry ev;
        while (EventMovieManager::Instance()->GetNext(&ev, EVENT_MOVIE_ANY, true)) {
            FlashbackEntry item;
            item.eventId = ev.movie.eventId;
            item.stageNumber = ev.movie.stageNumber;
            g_stageSequenceArgs.m_flashbackQueue.Push(item);
        }

        prevStage = curStage;
        if (step >= SaveData::ROUTE_STEP_COUNT) {
            break;
        }
        Stage::Id nextStage = SaveData::GetRouteStage(step, branches[step]);
        if (nextStage == Stage::End) {
            break;
        }

        const StageInfo *record = StageInfoTable::Instance()->GetRecord(curStage);
        bool matched = false;
        if (endMode != StageBase::EndMode::None) {
            switch (endMode) {
            case StageBase::EndMode::Dark:
                curStage = record->missions[Mission::Type::Dark].nextStage;
                break;
            case StageBase::EndMode::Normal:
                curStage = record->missions[Mission::Type::Normal].nextStage;
                break;
            case StageBase::EndMode::Hero:
                curStage = record->missions[Mission::Type::Hero].nextStage;
                break;
            }
            endMode = StageBase::EndMode::None;
            step++;
        } else {
            if (nextStage == Stage::BossEggmanRobbo_0614) {
                if (branches[SaveData::ROUTE_STEP_ENDING] == 4) {
                    endMode = StageBase::EndMode::Dark;
                } else if (branches[SaveData::ROUTE_STEP_ENDING] == 5) {
                    endMode = StageBase::EndMode::Hero;
                }
                curStage = nextStage;
                matched = true;
                step++;
            } else {
                for (int i = 0; i < 3; ++i) {
                    if (record->missions[i].missionId != -1 &&
                        record->missions[i].nextStage == nextStage) {
                        curStage = nextStage;
                        matched = true;
                        step++;
                    }
                }
            }
            if (matched == false) {
                curStage = record->missions[Mission::Type::Dark].nextStage;
                const StageInfo *bossRecord = StageInfoTable::Instance()->GetRecord(curStage);
                for (int i = 0; i < 3; ++i) {
                    if (bossRecord->missions[i].nextStage == nextStage) {
                        switch (i) {
                        case Mission::Type::Dark:
                            endMode = StageBase::EndMode::Dark;
                            break;
                        case Mission::Type::Normal:
                            endMode = StageBase::EndMode::Normal;
                            break;
                        case Mission::Type::Hero:
                            endMode = StageBase::EndMode::Hero;
                            break;
                        }
                    }
                }
            }
        }
    }

    return true;
}

Phase::Phase() : m_impl(new Impl()) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

void Phase::RequestExit() {
    m_impl->RequestExit();
}

} // namespace PlayFlashback
} // namespace StageSequence
