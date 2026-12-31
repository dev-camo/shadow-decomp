#ifndef GAME_GADGET_COMMON_SETVEHICLE_H
#define GAME_GADGET_COMMON_SETVEHICLE_H

#include "Game/Gadget/Gadget.h"
#include "Game/System/TBlockManage.h"
#include "Game/Vehicle/VehicleTask.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "layout_check.h"

namespace SetVehicle {

/* SetVehicle::SetVehicleTask (class name from RTTI; the gadget's descriptor is "SET_VEHICLE"): the
 * gadget that places a vehicle of the kind its "Vehicle" parameter selects. Member names and the
 * names of the non-virtual methods are inferred from the code. */
class SetVehicleTask : public Gadget {
  public:
    SetVehicleTask(Task *parent, SetAdapter *owner);
    virtual ~SetVehicleTask();
    virtual void UpdateBody(float dt);
    virtual void ResetFromOwner(SetAdapter *owner);

    /* Creates the gadget under the Gadget root (name inferred). */
    static void Create(SetAdapter *owner);
    /* The descriptor's load hook; does nothing (name inferred). */
    static void Initialize();
    /* The descriptor's unload hook; does nothing (name inferred). */
    static void Finalize();

    /* Reads the position, rotation, vehicle kind and com id from the owner (name inferred). */
    void ReadOwner(SetAdapter *owner) {
        owner->GetPosition(&m_position);
        owner->GetRotation(&m_rotation);
        owner->GetParams(&m_vehicleKind, sizeof(m_vehicleKind));
        owner->GetComId(&m_comId);
    }
    /* Forgets the vehicle task when it has finished, or when the vehicle has a driver who can leave
     * with it; once there is no vehicle, tells the owner with SetAdapter::DeactivateUntilOutOfRange
     * (name and behaviour inferred). */
    void CheckVehicle() {
        if (m_vehicle) {
            if (!m_vehicle->IsAlive()) {
                m_vehicle = 0;
            } else if (m_vehicle->IsVehicleMobile() && m_vehicle->HasDriver()) {
                m_vehicle = 0;
            }

            if (!m_vehicle && m_owner) {
                m_owner->DeactivateUntilOutOfRange();
            }
        }
    }
    /* Marks the vehicle task finished and forgets it (name inferred). */
    void ReleaseVehicle();
    /* Creates the vehicle unless the com id check fails or a vehicle of the kind exists, gives it
     * the owner's range and sets m_vehicleCreated (name inferred). */
    void CreateVehicle();
    /* Returns false when the com id is set and its state is not 1; the vehicle is then released and
     * the owner told with SetAdapter::DeactivateUntilOutOfRange (name and behaviour inferred). */
    bool CheckComId();

    /* 0x30 */ Vehicle::VehicleTask *m_vehicle;
    /* 0x34 */ s32 m_vehicleKind; /* the "Vehicle" parameter */
    /* 0x38 */ Vector3 m_position;
    /* 0x44 */ Angle3 m_rotation;
    /* The blocks at m_position; the vehicle is not created while one of them is still loading. */
    /* 0x50 */ boost::shared_ptr<TBlockManage::forBlockCheck> m_blockCheck;
    /* Set once a vehicle of an available kind has been created, or when the constructor's com id
     * check fails; from then on UpdateBody only watches the vehicle (inferred). */
    /* 0x58 */ u8 m_vehicleCreated;
    /* 0x59 */ u8 m_comId;
    /* 0x5C */ u32 field_0x5C; /* never accessed; Create allocates 0x60 bytes */
};
CHECK_SIZEOF(SetVehicle::SetVehicleTask, 0x60);

} // namespace SetVehicle

#endif
