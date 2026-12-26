/* StageSequence::PlayFlashback::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequencePlayFlashback.h"
#include "Game/Singleton.h"
#include "Game/StageManager.h"
#include "Game/GameState.h"
#include "Game/UnkManager_80044254.h"
#include "Game/EventMovieManager.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkObject_800BB74C.h"
#include "Game/AudioManager.h"
#include "Game/fn_803560C8.h"
#include "boost/shared_ptr.hpp"
#include "Game/StageMovie.h"
#include "Game/StageSequenceManager.h"
#include <dolphin/types.h>
#include <cstdio>
#include "layout_check.h"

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
    if (m_stage.get() != 0 && m_stage->UnkSlot1() == 1) {
        if (fn_80044E10() == UnkManager_80044254::STATE_CLEAR && !m_isCancelling &&
            IsButtonSetTriggered(2, 4)) {
            AudioManager::Instance()->Play(0xE004, 0, 0);
            m_stage->UnkSlot2();
            m_isCancelling = true;
        }
        return true;
    }

    if (!m_isCancelling) {
        m_stage.reset();
        FlashbackEntry *entry = g_stageSequenceArgs.m_flashbackQueue.Front();
        if (entry != 0) {
            if (entry->stageId == 0) {
                char filename[32];
                sprintf(filename, "E%04d.sfd", entry->eventId);
                m_stage = boost::shared_ptr<StageBase::Base>(new StageMovie(filename));
                g_stageSequenceArgs.m_flashbackQueue.Pop();
            } else {
                Fill<u8>(g_gameState.displayFlags.isShown, 0, 3);
                m_stage =
                    boost::shared_ptr<StageBase::Base>(new StageManager(entry->stageId, false));
            }
            return true;
        }
    }
    return false;
}

void Phase::Impl::RequestExit() {
    m_stage->UnkSlot2();
}

bool Phase::Impl::BuildQueue() {
    s32 branch = 0;
    s32 routePos = 1;
    s8 routeStages[8];
    s32 routeId = g_stageSequenceArgs.m_flashbackRouteId;
    fn_801E515C(UnkObject_800BB74C::Instance(), routeStages, routeId);
    g_stageSequenceArgs.m_flashbackQueue.Clear();

    s32 prevStage = -1;
    s32 curStage = 5;

    while (prevStage != -2) {
        EventMovieManager::Instance()->Clear();
        s32 savedBranch = UnkObject_800BB74C::Instance()->field_0x0.field_0x30.progress.field_0x68;
        UnkObject_800BB74C::Instance()->field_0x0.field_0x30.progress.field_0x68 = branch;
        EventMovieManager::Instance()->QueueStageMovies(prevStage, curStage);
        UnkObject_800BB74C::Instance()->field_0x0.field_0x30.progress.field_0x68 = savedBranch;

        EventMovieEntry ev;
        while (EventMovieManager::Instance()->GetNext(&ev, EVENT_MOVIE_ANY, true)) {
            FlashbackEntry item;
            item.eventId = ev.movie.eventId;
            item.stageId = ev.movie.stageId;
            g_stageSequenceArgs.m_flashbackQueue.Push(item);
        }

        prevStage = curStage;
        if (routePos >= 7) {
            break;
        }
        s32 nextStage = fn_801E5140(routePos, routeStages[routePos]);
        if (nextStage == -2) {
            break;
        }

        const UnkRecord_80176C3C *rec = UnkObject_800B74B4::Instance()->GetRecord(curStage);
        bool matched = false;
        if (branch != 0) {
            switch (branch) {
            case 3:
                curStage = rec->field_0x1C[0][0];
                break;
            case 4:
                curStage = rec->field_0x1C[1][0];
                break;
            case 5:
                curStage = rec->field_0x1C[2][0];
                break;
            }
            branch = 0;
            routePos++;
        } else {
            if (nextStage == 39) {
                if (routeStages[6] == 4) {
                    branch = 3;
                } else if (routeStages[6] == 5) {
                    branch = 5;
                }
                curStage = nextStage;
                matched = true;
                routePos++;
            } else {
                for (int i = 0; i < 3; ++i) {
                    if (rec->field_0x1C[i][1] != -1 && rec->field_0x1C[i][0] == nextStage) {
                        curStage = nextStage;
                        matched = true;
                        routePos++;
                    }
                }
            }
            if (!matched) {
                curStage = rec->field_0x1C[0][0];
                const UnkRecord_80176C3C *bossRec =
                    UnkObject_800B74B4::Instance()->GetRecord(curStage);
                for (int i = 0; i < 3; ++i) {
                    if (bossRec->field_0x1C[i][0] == nextStage) {
                        switch (i) {
                        case 0:
                            branch = 3;
                            break;
                        case 1:
                            branch = 4;
                            break;
                        case 2:
                            branch = 5;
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
