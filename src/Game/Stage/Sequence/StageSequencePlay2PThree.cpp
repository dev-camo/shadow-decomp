/* StageSequence::Play2PThree::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/Sequence/StageSequencePlay2PThree.h"
#include "Game/Stage/StageManager.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/Random.h"
#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace StageSequence {
namespace Play2PThree {

struct Phase::Impl {
    Impl();
    ~Impl();
    bool Update();
    void RequestExit();
    void StartSet();

    /* 0x00 */ boost::shared_ptr<StageBase::Base> m_stage; /* name inferred */
    /* 0x08 */ s32 m_round;                                /* name inferred */
    /* 0x0C */ s32 m_stageOrder[3];                        /* name inferred */
    /* 0x18 */ bool m_isFirstSet;                          /* name inferred */
};
CHECK_SIZEOF(StageSequence::Play2PThree::Phase::Impl, 0x1C);

Phase::Impl::Impl() {
    m_isFirstSet = true;
    StartSet();
}

Phase::Impl::~Impl() {}

bool Phase::Impl::Update() {
    switch (m_stage->Update()) {
    case StageBase::EndMode::Exit:
        return false;
    case StageBase::EndMode::Clear:
        StartSet();
        return true;
    case StageBase::EndMode::Dark:
    case StageBase::EndMode::Normal:
    case StageBase::EndMode::Hero:
        if (m_round < 3) {
            m_stage.reset();
            m_stage = boost::shared_ptr<StageBase::Base>(new StageManager(
                g_stageSequenceArgs.m_battleThreeStageNumbers[m_stageOrder[m_round]], false));
            Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
            m_round++;
        } else {
            StartSet();
        }
        return true;
    case StageBase::EndMode::Running:
        return true;
    default:
        return false;
    }
}

void Phase::Impl::RequestExit() {
    m_stage->RequestExit();
}

/* Shuffles the three 2P stages into m_stageOrder (excluding the previous set's last stage from slot
 * 0 when !m_isFirstSet) and starts round 0. Preserves the original unchecked upper edge:
 * RandomFloat() can round to 1.0f, in which case pick equals the eligible count and the scan exits
 * with chosen == 3, writing past available[3] (and reading past m_battleThreeStageNumbers[3] when i
 * is 0). */
void Phase::Impl::StartSet() {
    bool available[3];
    for (int i = 0; i < 3; ++i) {
        available[i] = true;
    }

    for (int i = 0; i < 3; ++i) {
        int pick;
        int chosen;
        int count;
        if (i == 0 && !m_isFirstSet) {
            pick = static_cast<int>(2.0f * RandomFloat());
            chosen = 0;
            count = 0;
            for (; chosen < 3; ++chosen) {
                if (available[chosen] &&
                    chosen != m_stageOrder[g_gameState.sequence.playedRoundCount - 1]) {
                    if (count == pick) {
                        break;
                    }
                    ++count;
                }
            }
        } else {
            pick = static_cast<int>(static_cast<float>(3 - i) * RandomFloat());
            chosen = 0;
            count = 0;
            for (; chosen < 3; ++chosen) {
                if (available[chosen]) {
                    if (count == pick) {
                        break;
                    }
                    ++count;
                }
            }
        }
        m_stageOrder[i] = chosen;
        available[chosen] = false;
    }

    m_stage.reset();
    m_stage = boost::shared_ptr<StageBase::Base>(
        new StageManager(g_stageSequenceArgs.m_battleThreeStageNumbers[m_stageOrder[0]], false));
    Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
    m_round = 1;
    g_gameState.sequence.roundCount = 3;
    g_gameState.sequence.playedRoundCount = 0;
    g_gameState.sequence.secondPlayerWins = 0;
    g_gameState.sequence.firstPlayerWins = 0;
    g_gameState.roundWinner = -2;
    m_isFirstSet = false;
}

Phase::Phase() : m_impl(new Impl()) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

void Phase::RequestExit() {
    m_impl->RequestExit();
}

} // namespace Play2PThree
} // namespace StageSequence
