/* StageSequence::Play2POnce::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/Sequence/StageSequencePlay2POnce.h"
#include "Game/Stage/StageManager.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/GameState/GameState.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace StageSequence {
namespace Play2POnce {

struct Phase::Impl {
    Impl();
    ~Impl();
    bool Update();
    void RequestExit();

    /* 0x0 */ boost::shared_ptr<StageBase::Base> m_stage; /* name inferred */
};
CHECK_SIZEOF(StageSequence::Play2POnce::Phase::Impl, 0x8);

Phase::Impl::Impl() {
    m_stage = boost::shared_ptr<StageBase::Base>(
        new StageManager(g_stageSequenceArgs.m_battleOnceStageNumber, false));
    Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
    g_gameState.sequence.roundCount = 1;
    g_gameState.sequence.playedRoundCount = 0;
    g_gameState.sequence.secondPlayerWins = 0;
    g_gameState.sequence.firstPlayerWins = 0;
    g_gameState.roundWinner = -2;
}

Phase::Impl::~Impl() {}

bool Phase::Impl::Update() {
    switch (m_stage->Update()) {
    case StageBase::EndMode::Exit:
        return false;
    case StageBase::EndMode::Dark:
    case StageBase::EndMode::Normal:
    case StageBase::EndMode::Hero:
    case StageBase::EndMode::Clear:
        m_stage.reset();
        m_stage = boost::shared_ptr<StageBase::Base>(
            new StageManager(g_stageSequenceArgs.m_battleOnceStageNumber, false));
        g_gameState.sequence.roundCount = 1;
        g_gameState.sequence.playedRoundCount = 0;
        g_gameState.sequence.secondPlayerWins = 0;
        g_gameState.sequence.firstPlayerWins = 0;
        g_gameState.roundWinner = -2;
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

Phase::Phase() : m_impl(new Impl()) {}

Phase::~Phase() {}

bool Phase::Update() {
    return m_impl->Update();
}

void Phase::RequestExit() {
    m_impl->RequestExit();
}

} // namespace Play2POnce
} // namespace StageSequence
