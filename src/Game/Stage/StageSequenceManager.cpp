/* StageSequence::Manager (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/Stage/StageSequenceManager.h"
#include "Game/Stage/Sequence/StageSequenceMovieTest.h"
#include "Game/Stage/Sequence/StageSequencePlay2POnce.h"
#include "Game/Stage/Sequence/StageSequencePlay2PThree.h"
#include "Game/Stage/Sequence/StageSequencePlayEvent.h"
#include "Game/Stage/Sequence/StageSequencePlayFlashback.h"
#include "Game/Stage/Sequence/StageSequencePlayHard.h"
#include "Game/Stage/Sequence/StageSequencePlayOnce.h"
#include "Game/Stage/Sequence/StageSequencePlayStory.h"
#include "Game/GameState/GameState.h"
#include "Game/Common/SystemModeManager.h"

StageSequenceArgs g_stageSequenceArgs;

namespace StageSequence {

Manager::Mode Manager::s_nextMode = MODE_NONE;
Manager::Mode Manager::s_currentMode = MODE_NONE;

Manager::Manager() : m_currentMode(MODE_NONE), m_phase() {}

Manager::~Manager() {}

void Manager::SetNextMode(Mode mode) {
    s_nextMode = mode;
}

Manager::Mode Manager::GetCurrentMode() {
    return s_currentMode;
}

bool Manager::Initialize() {
    switch (s_nextMode) {
    case MODE_NONE:
        m_phase.reset();
        break;
    case MODE_ONCE:
        m_phase.reset();
        m_currentMode = s_nextMode;
        s_currentMode = m_currentMode;
        g_gameState.sequence.mode = m_currentMode;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayOnce::Phase());
        break;
    case MODE_STORY:
        m_phase.reset();
        m_currentMode = s_nextMode;
        s_currentMode = m_currentMode;
        g_gameState.sequence.mode = m_currentMode;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayStory::Phase());
        break;
    case MODE_EVENT:
        m_phase.reset();
        m_currentMode = s_nextMode;
        s_currentMode = m_currentMode;
        g_gameState.sequence.mode = m_currentMode;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayEvent::Phase());
        break;
    case MODE_2P_ONCE:
        m_phase.reset();
        m_currentMode = s_nextMode;
        s_currentMode = m_currentMode;
        g_gameState.sequence.mode = m_currentMode;
        m_phase = boost::shared_ptr<StageSequenceBase>(new Play2POnce::Phase());
        break;
    case MODE_2P_THREE:
        m_phase.reset();
        m_currentMode = s_nextMode;
        s_currentMode = m_currentMode;
        g_gameState.sequence.mode = m_currentMode;
        m_phase = boost::shared_ptr<StageSequenceBase>(new Play2PThree::Phase());
        break;
    case MODE_MOVIE_TEST:
        m_phase.reset();
        m_currentMode = s_nextMode;
        s_currentMode = m_currentMode;
        g_gameState.sequence.mode = m_currentMode;
        m_phase = boost::shared_ptr<StageSequenceBase>(new MovieTest::Phase());
        break;
    case MODE_HARD:
        m_phase.reset();
        m_currentMode = s_nextMode;
        s_currentMode = m_currentMode;
        g_gameState.sequence.mode = m_currentMode;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayHard::Phase());
        break;
    case MODE_FLASHBACK:
        m_phase.reset();
        m_currentMode = s_nextMode;
        s_currentMode = m_currentMode;
        g_gameState.sequence.mode = m_currentMode;
        m_phase = boost::shared_ptr<StageSequenceBase>(new PlayFlashback::Phase());
        break;
    }
    return true;
}

int Manager::Update() {
    if (m_phase && m_phase->Update()) {
        return 0;
    }
    return 1;
}

bool Manager::Finalize() {
    s_nextMode = MODE_NONE;
    SystemModeManager::Instance()->SelectStartMode();
    return true;
}

void Manager::RequestExit() {
    if (m_phase) {
        m_phase->RequestExit();
    }
}

} // namespace StageSequence
