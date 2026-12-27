#ifndef GAME_VEHICLETASK_H
#define GAME_VEHICLETASK_H

#include "Game/Task.h"
#include "Game/VehicleKind.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Vehicle {

class TVehicleBase;

/* Vehicle::VehicleTask (class name from RTTI, with Task as its only base): the task that runs a
 * vehicle. The layout comes from the constructor at 0x801B5DF8; only the constructor and the
 * methods that the SET_VEHICLE gadget and the BkWingLargeAI file call are declared (placeholder
 * names, behaviour inferred from their bodies). */
class VehicleTask : public Task {
  public:
    VehicleTask(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle);
    virtual ~VehicleTask();
    virtual void Update(float dt);

    /* Returns the vehicle's kind (name inferred). */
    Kind::Id GetKind();
    /* When m_vehicle holds a vehicle, sets bit 3 of the bit flags at its 0x70 (behaviour from its
     * body). */
    void fn_801B5CE8();
    /* Stores value in field_0x30. */
    void fn_801B5D1C(float value);
    /* Passes position and rotation to a virtual function of the vehicle. */
    void fn_801B5D24(const Vector3 *position, const UnkRotation3 *rotation);
    /* Returns the result of another virtual function of the vehicle. */
    bool fn_801B5AA4();
    /* Returns true unless the weak pointer at 0x80 of the vehicle has expired. */
    bool fn_801B5AD4();
    /* Returns a weak pointer to m_vehicle (USA (GUPE8P) 0x8018DF2C, behaviour from its body). */
    boost::weak_ptr<TVehicleBase> fn_8018DF2C() {
        return m_vehicle;
    }

    /* 0x28 */ boost::shared_ptr<TVehicleBase> m_vehicle; /* name inferred */
    /* 0x30 */ float field_0x30;
    /* 0x34 */ u32 field_0x34; /* not seen used; the creator allocates 0x38 bytes */
};
CHECK_SIZEOF(Vehicle::VehicleTask, 0x38);

} // namespace Vehicle

#endif
