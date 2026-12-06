#ifndef GAME_VEHICLECHARACOLLIMOVE_H
#define GAME_VEHICLECHARACOLLIMOVE_H

#include "Game/Task.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Vehicle {

class TVehicleBase;

/* The 0xA4-byte object that Vehicle::CharaColliMove's constructor allocates and constructs with
 * the vehicle (0x80335588) and keeps at 0x28 (placeholder name). Its layout is not mapped. */
class UnkCharaColliMoveObject_80335588;

/* Vehicle::CharaColliMove (class name from RTTI, with Task as its only base): a task that the
 * vehicle type table's creation function (fn_801B48D4) creates for each new vehicle. The layout
 * comes from its constructor (0x80335398) and destructor (0x803352B0). Its update (0x8033528C)
 * calls fn_80335418 with the object at 0x28, without dt. */
class CharaColliMove : public Task {
  public:
    CharaColliMove(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle);
    virtual ~CharaColliMove();
    virtual void Update(float dt);

    /* 0x28 */ boost::scoped_ptr<UnkCharaColliMoveObject_80335588> field_0x28;
};
CHECK_SIZEOF(Vehicle::CharaColliMove, 0x30);

} // namespace Vehicle

#endif
