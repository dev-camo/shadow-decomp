#ifndef GAME_VEHICLECHARACOLLIMOVE_H
#define GAME_VEHICLECHARACOLLIMOVE_H

#include "Game/Task.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace Vehicle {

class TVehicleBase;

/* The 0xA4-byte object that Vehicle::CharaColliMove's constructor allocates and constructs with
 * the vehicle (0x80335588) and keeps at 0x28 (placeholder name). Its layout is not mapped. */
class UnkCharaColliMoveObject_80335588;

/* The record at 0x74 of the object at 0x28 (placeholder name): a flag byte at 0x0, a weak pointer
 * to a character info at 0x4 and one to a CharaColliBase at 0xC (constructor 0x803334A4,
 * destructor 0x80333448). Its layout is not mapped further. */
class UnkCharaColliMoveRecord_803334A4;

/* The type of the value at 0x8 of the object at 0x28, which fn_80335264 assigns with the
 * assignment at 0x80094738 (placeholder name; destructor 0x8007FC44). Its layout is not mapped. */
class UnkCharaColliMoveValue_80094738;

/* Vehicle::CharaColliMove (class name from RTTI, with Task as its only base): a task that the
 * vehicle type table's creation function (fn_801B48D4) creates for each new vehicle. The layout
 * comes from its constructor (0x80335398) and destructor (0x803352B0). Its update (0x8033528C)
 * calls fn_80335418 with the object at 0x28, without dt. */
class CharaColliMove : public Task {
  public:
    CharaColliMove(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle);
    virtual ~CharaColliMove();
    virtual void Update(float dt);

    /* Returns a copy of the vector at 0x98 of the object at 0x28 (0x80334DA8). */
    Fn8040Vector3 fn_80334DA8();
    /* Returns the record at 0x74 of the object at 0x28 (0x80334DD0). */
    UnkCharaColliMoveRecord_803334A4 *fn_80334DD0();
    /* Passes a default-constructed record to fn_80334E24 (0x80334DDC). */
    void fn_80334DDC();
    /* Compares the character info that the record refers to with the one that the weak pointer
     * at 0x78 of the object at 0x28 refers to and, when they are the same, passes the record to
     * fn_803331B0 of the record at 0x74 (0x80334E24; behaviour from the start of its body only). */
    void fn_80334E24(const UnkCharaColliMoveRecord_803334A4 &record);
    /* Assigns value to the value at 0x8 of the object at 0x28 (0x80335264). */
    void fn_80335264(const UnkCharaColliMoveValue_80094738 &value);

    /* 0x28 */ boost::scoped_ptr<UnkCharaColliMoveObject_80335588> field_0x28;
};
CHECK_SIZEOF(Vehicle::CharaColliMove, 0x30);

} // namespace Vehicle

#endif
