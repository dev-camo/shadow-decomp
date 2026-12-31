#ifndef GAME_VEHICLE_VEHICLETASK_H
#define GAME_VEHICLE_VEHICLETASK_H

#include "Game/System/Task.h"
#include "Game/Vehicle/VehicleKind.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

namespace Vehicle {

class TVehicleBase;

/* Vehicle::VehicleTask (class name from RTTI, with Task as its only base): the task that runs a
 * vehicle. SetVehicle and the enemies that bring a vehicle create it with Vehicle::CreateVehicle.
 * The names of its functions and members are inferred. Defined in TVehicleBase.cpp. */
class VehicleTask : public Task {
  public:
    VehicleTask(Task *parent, const boost::shared_ptr<TVehicleBase> &vehicle);
    virtual ~VehicleTask();
    virtual void Update(float dt);

    Kind::Id GetKind();
    /* Lets the task remove the vehicle as soon as it has no driver and no camera is within
     * m_removalRange, although nobody has driven it yet (FLAG_REMOVE_OUT_OF_RANGE). */
    void RemoveWhenOutOfRange();
    void SetRemovalRange(float range);
    /* SetTransform and IsMobile of the vehicle. */
    void SetTransform(const Vector3 *position, const Angle3 *rotation);
    bool IsVehicleMobile();
    bool HasDriver();
    boost::weak_ptr<TVehicleBase> GetVehicle() {
        return m_vehicle;
    }

    /* 0x28 */ boost::shared_ptr<TVehicleBase> m_vehicle;
    /* -1 at first; the vehicle is removed only when the range is positive. */
    /* 0x30 */ float m_removalRange;
    /* 0x34 */ u32 field_0x34; /* not seen used; the creator allocates 0x38 bytes */
};
CHECK_SIZEOF(Vehicle::VehicleTask, 0x38);

} // namespace Vehicle

#endif
