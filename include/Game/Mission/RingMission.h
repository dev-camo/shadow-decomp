#ifndef GAME_MISSION_RINGMISSION_H
#define GAME_MISSION_RINGMISSION_H

#include "Game/Mission/CountMission.h"
#include "layout_check.h"

namespace Mission {

/* Mission::RingMission (class name from RTTI, with Mission::CountMission as its base): the mission
 * of Kind::Ring, a CountMission that counts the rings of player 0. It has no members of its own,
 * and it cannot fail by counting. The signatures are inferred. */
class RingMission : public CountMission {
  public:
    RingMission(int id, Type::Id type, int maxCount, int startCount);
    virtual ~RingMission();
    virtual int GetKind();
    /* Sets the count to the player's rings, unless StageStatus has no status for player 0. */
    virtual void OnUpdate(float dt);
};
CHECK_SIZEOF(RingMission, 0x9C);

} // namespace Mission

#endif
