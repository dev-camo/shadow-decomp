/* Mission::TimerMission (class name from RTTI, file name inferred): a mission that fails when the
 * time is up. Definitions are in reverse address order (deferred inlining emits last-defined
 * first). */
#include "Game/Mission/TimerMission.h"
#include "Game/GameState/GameState.h"
#include "Game/Math/NearZero.h"

namespace Mission {

TimerMission::TimerMission(int id, Type::Id type, float timeLimit)
    : Mission(id, type), m_timeLimit(timeLimit), m_timerMessages(id, type, timeLimit) {}

TimerMission::~TimerMission() {}

void TimerMission::OnUpdate(float dt) {
    float remainingTime = g_gameState.clock.remainingTime;
    m_timerMessages.Update(remainingTime);
    if (IsNearZero(remainingTime)) {
        Fail();
    }
}

void TimerMission::OnSave() {
    m_timerMessages.Save();
}

void TimerMission::OnContinue() {
    m_timerMessages.Restore();
}

void TimerMission::OnRestart() {
    m_timerMessages.Reset();
}

int TimerMission::GetKind() {
    return Kind::Timer;
}

} // namespace Mission
