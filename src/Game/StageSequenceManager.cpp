/* StageSequence::Manager (file name inferred from the class name). Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/StageSequenceManager.h"
#include "Game/StageSequenceMovieTest.h"
#include "Game/StageSequencePlay2POnce.h"
#include "Game/StageSequencePlay2PThree.h"
#include "Game/StageSequencePlayEvent.h"
#include "Game/StageSequencePlayFlashback.h"
#include "Game/StageSequencePlayHard.h"
#include "Game/StageSequencePlayOnce.h"
#include "Game/StageSequencePlayStory.h"
#include "Game/GameState.h"
#include "Game/UnkObject_801E59B8.h"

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
    if (m_phase.get() != 0 && m_phase->Update()) {
        return 0;
    }
    return 1;
}

bool Manager::Finalize() {
    s_nextMode = MODE_NONE;
    UnkObject_801E59B8::Instance()->SelectStartMode();
    return true;
}

void Manager::RequestExit() {
    if (m_phase.get() != 0) {
        m_phase->RequestExit();
    }
}

} // namespace StageSequence
