#ifndef GAME_VEHICLECHARACOLLIMOVE_H
#define GAME_VEHICLECHARACOLLIMOVE_H

#include "Game/CharaColliMoveArgs.h"
#include "Game/CharaColliMoveRecord.h"
#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Vehicle {

class TVehicleBase;

/* Vehicle::CharaColliMove (class name from RTTI, with Task as its only base): a task that the
 * vehicle kind table's creation function (fn_801B48D4) creates for each new vehicle. It tracks the
 * moving collision surface the vehicle rides and applies its frame-to-frame transform to the
 * vehicle through a replaceable callback, like Player::CharaColliMove does for the player. */
class CharaColliMove : public Task {
  public:
    class Impl;

    CharaColliMove(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle);
    virtual ~CharaColliMove();
    virtual void Update(float dt);

    /* Returns a copy of the cached riding velocity (USA (GUPE8P) 0x80334DA8; method names below
     * inferred from bodies and callers). */
    Vector3 GetVelocity() const;
    /* Returns the active collision-move record (USA (GUPE8P) 0x80334DD0). */
    CharaColliMoveRecord *GetRecord();
    /* Passes a default-constructed record to SetRecord (USA (GUPE8P) 0x80334DDC). */
    void ClearRecord();
    /* Makes record the active collision-move record, sending LeaveCommand / RideCommand when the
     * ridden CharInfo changes (USA (GUPE8P) 0x80334E24). */
    void SetRecord(const CharaColliMoveRecord &record);
    /* Restores the default move callback (USA (GUPE8P) 0x803350C4). */
    void ResetCallback();
    /* Replaces the move callback (USA (GUPE8P) 0x80335264). */
    void SetCallback(const CharaColliMoveCallback &callback);

    /* 0x28 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(Vehicle::CharaColliMove, 0x30);

} // namespace Vehicle

#endif
