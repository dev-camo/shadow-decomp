/* Mission::GoalMission (class name from RTTI): a mission whose fn_8016AF38 returns 1 and that
 * otherwise keeps Mission's behaviour. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/GoalMission.h"

namespace Mission {

GoalMission::GoalMission(int id, int index) : Mission(id, index) {}

GoalMission::~GoalMission() {}

int GoalMission::fn_8016AF38() {
    return MISSION_KIND_GOAL;
}

} // namespace Mission
