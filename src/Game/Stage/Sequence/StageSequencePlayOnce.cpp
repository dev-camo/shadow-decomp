/* StageSequence::PlayOnce::Phase (file name inferred from the class name). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/Sequence/StageSequencePlayOnce.h"
#include "Game/Stage/StageManager.h"
#include "Game/Stage/StageSequenceManager.h"
#include "Game/GameState/GameState.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace StageSequence {
namespace PlayOnce {

struct Phase::Impl {
    Impl();
    ~Impl();
    bool Update();
    void RequestExit();

    /* 0x0 */ boost::shared_ptr<StageBase::Base> m_stage; /* name inferred */
};
CHECK_SIZEOF(StageSequence::PlayOnce::Phase::Impl, 0x8);

Phase::Impl::Impl()
    : m_stage(boost::shared_ptr<StageBase::Base>(
          new StageManager(g_stageSequenceArgs.m_onceStageNumber, false))) {
    Fill<u8>(g_gameState.displayFlags.isShown, 1, 3);
}

Phase::Impl::~Impl() {}

bool Phase::Impl::Update() {
    if (m_stage->Update() == StageBase::EndMode::Running) {
        return true;
    } else {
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

} // namespace PlayOnce
} // namespace StageSequence
