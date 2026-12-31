/* Mission::TimerGoalMission (class name from RTTI, file name inferred): the mission that the goal
 * ring completes when it is reached in time. Definitions are in reverse address order (deferred
 * inlining emits last-defined first). */
#include "Game/Mission/TimerGoalMission.h"

namespace Mission {

TimerGoalMission::TimerGoalMission(int id, Type::Id type, float timeLimit)
    : Mission(id, type), TimerMission(id, type, timeLimit) {}

TimerGoalMission::~TimerGoalMission() {}

int TimerGoalMission::GetKind() {
    return Kind::TimerGoal;
}

} // namespace Mission
