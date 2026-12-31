/* Mission::GoalMission (class name from RTTI): the mission that the goal ring completes. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Mission/GoalMission.h"

namespace Mission {

GoalMission::GoalMission(int id, Type::Id type) : Mission(id, type) {}

GoalMission::~GoalMission() {}

int GoalMission::GetKind() {
    return Kind::Goal;
}

} // namespace Mission
