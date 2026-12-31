/* Mission::TimerCountMission (class name from RTTI): a CountMission with a time limit. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Mission/TimerCountMission.h"

namespace Mission {

TimerCountMission::TimerCountMission(int id, Type::Id type, int maxCount, float timeLimit)
    : Mission(id, type), CountMission(id, type, maxCount, 0, 0, 0),
      TimerMission(id, type, timeLimit) {}

TimerCountMission::~TimerCountMission() {}

void TimerCountMission::OnSave() {
    CountMission::OnSave();
    TimerMission::OnSave();
}

void TimerCountMission::OnContinue() {
    CountMission::OnContinue();
    TimerMission::OnContinue();
}

void TimerCountMission::OnRestart() {
    CountMission::OnRestart();
    TimerMission::OnRestart();
}

int TimerCountMission::GetKind() {
    return Kind::TimerCount;
}

void TimerCountMission::OnUpdate(float dt) {
    TimerMission::OnUpdate(dt);
}

int TimerCountMission::GetCount(int counter) {
    return CountMission::GetCount(counter);
}

int TimerCountMission::GetMaxCount() {
    return CountMission::GetMaxCount();
}

int TimerCountMission::GetFailureCount() {
    return CountMission::GetFailureCount();
}

void TimerCountMission::AddCount(int value, int counter) {
    CountMission::AddCount(value, counter);
}

void TimerCountMission::SetCount(int value, int counter) {
    CountMission::SetCount(value, counter);
}

} // namespace Mission
