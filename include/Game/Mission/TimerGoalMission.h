#ifndef GAME_MISSION_TIMERGOALMISSION_H
#define GAME_MISSION_TIMERGOALMISSION_H

#include "Game/Mission/TimerMission.h"
#include "layout_check.h"

namespace Mission {

/* Mission::TimerGoalMission (class name from RTTI, with Mission::TimerMission as its base): the
 * mission of Kind::TimerGoal, a TimerMission that the goal ring completes
 * (MissionManager::CompleteGoalMission). It has no members of its own. The signatures are
 * inferred. */
class TimerGoalMission : public TimerMission {
  public:
    TimerGoalMission(int id, Type::Id type, float timeLimit);
    virtual ~TimerGoalMission();
    virtual int GetKind();
};
CHECK_SIZEOF(TimerGoalMission, 0x80);

} // namespace Mission

#endif
