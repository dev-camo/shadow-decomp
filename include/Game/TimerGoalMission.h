#ifndef GAME_TIMERGOALMISSION_H
#define GAME_TIMERGOALMISSION_H

#include "Game/TimerMission.h"
#include "layout_check.h"

namespace Mission {

/* Mission::TimerGoalMission (class name from RTTI, with Mission::TimerMission as its base): 0x80
 * bytes with its Mission part, no members of its own (the mission factory allocates 0x80 bytes for
 * one). Its vtable (USA 0x80557D20) replaces only the destructor and fn_8016AF38, which returns 5.
 * Only the interface that the mission factory uses is declared here. */
class TimerGoalMission : public TimerMission {
  public:
    /* fn_802C8B94: passes its arguments to the TimerMission constructor (the parameter types of
     * id and index are inferred, as for Mission). */
    TimerGoalMission(int id, int index, float time);
    virtual ~TimerGoalMission();
    virtual int fn_8016AF38();
};
CHECK_SIZEOF(TimerGoalMission, 0x80);

} // namespace Mission

#endif
