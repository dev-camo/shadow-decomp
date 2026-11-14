#ifndef GAME_GOALMISSION_H
#define GAME_GOALMISSION_H

#include "Game/Mission.h"
#include "layout_check.h"

namespace Mission {

/* Mission::GoalMission (class name from RTTI, with Mission::Mission as its non-virtual base): 0x40
 * bytes, no members of its own (the mission factory allocates 0x40 bytes for one). Its vtable
 * (USA 0x8053E444) replaces only the destructor and fn_8016AF38, which returns 1. Only the
 * interface that the mission factory uses is declared here. */
class GoalMission : public Mission {
  public:
    /* fn_801F3950 (the parameter types are inferred, as for Mission). */
    GoalMission(int id, int index);
    virtual ~GoalMission();
    virtual int fn_8016AF38();
};
CHECK_SIZEOF(GoalMission, 0x40);

} // namespace Mission

#endif
