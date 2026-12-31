#ifndef GAME_MISSION_GOALMISSION_H
#define GAME_MISSION_GOALMISSION_H

#include "Game/Mission/Mission.h"
#include "layout_check.h"

namespace Mission {

/* Mission::GoalMission (class name from RTTI, with Mission::Mission as its non-virtual base): the
 * mission of Kind::Goal, which the goal ring completes (MissionManager::CompleteGoalMission). It
 * has no members of its own. The signatures are inferred. */
class GoalMission : public Mission {
  public:
    GoalMission(int id, Type::Id type);
    virtual ~GoalMission();
    virtual int GetKind();
};
CHECK_SIZEOF(GoalMission, 0x40);

} // namespace Mission

#endif
