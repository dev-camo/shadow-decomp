#ifndef GAME_VEHICLE_VEHICLECHARACOLLIMOVE_H
#define GAME_VEHICLE_VEHICLECHARACOLLIMOVE_H

#include "Game/Collision/CharaColliMoveArgs.h"
#include "Game/Collision/CharaColliMoveRecord.h"
#include "Game/System/Task.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Vehicle {

class TVehicleBase;

/* Vehicle::CreateVehicle creates this task alongside the vehicle task. It tracks the moving surface
 * under the vehicle and applies its movement through a replaceable callback, as
 * Player::CharaColliMove does for the player. The class name and Task base come from RTTI. */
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
