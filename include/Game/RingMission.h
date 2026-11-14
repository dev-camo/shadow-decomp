#ifndef GAME_RINGMISSION_H
#define GAME_RINGMISSION_H

#include "Game/CountMission.h"
#include "layout_check.h"

namespace Mission {

/* Mission::RingMission (class name from RTTI, with Mission::CountMission as its base): 0x9C bytes
 * with its Mission part, no members of its own (the mission factory allocates 0x9C bytes for one).
 * Its vtable (USA 0x8052B990) replaces the destructor and fn_8016AF38, which returns 7, and adds a
 * slot for its fn_8016AA98. Only the interface that the mission factory uses is declared here. */
class RingMission : public CountMission {
  public:
    /* fn_8016EDE0: passes id, index, arg2, 0, arg3 and 0 to the CountMission constructor (the
     * parameter types are inferred). */
    RingMission(int id, int index, int arg2, int arg3);
    virtual ~RingMission();
    virtual int fn_8016AF38();
    virtual void fn_8016AA98();
};
CHECK_SIZEOF(RingMission, 0x9C);

} // namespace Mission

#endif
