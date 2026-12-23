/* Mission::TimerGoalMission (class name from RTTI): a TimerMission whose fn_8016AF38 returns 5.
 * Definitions are in reverse address order (deferred inlining emits last-defined first). */
#include "Game/TimerGoalMission.h"

namespace Mission {

TimerGoalMission::TimerGoalMission(int id, int index, float time)
    : Mission(id, index), TimerMission(id, index, time) {}

TimerGoalMission::~TimerGoalMission() {}

int TimerGoalMission::fn_8016AF38() {
    return MISSION_KIND_TIMER_GOAL;
}

} // namespace Mission
