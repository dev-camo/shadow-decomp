/* SetVehicle::SetVehicleTask (class name from RTTI; the gadget's descriptor is "SET_VEHICLE"): a
 * gadget that creates a vehicle of the kind its "Vehicle" parameter selects at its position, unless
 * its com id is set and the state of that com id is not 1, and finishes once the vehicle is gone
 * (behaviour inferred). File name inferred from the class's namespace. Method names marked
 * "(name inferred)" are not original. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include <cstring>
#include "Game/SetVehicle.h"
#include "Game/GadgetParamCursor.h"
#include "Game/GadgetTypeInfo.h"
#include "Game/SwitchManager.h"
#include "Game/TaskManager.h"
#include "Game/Vehicle.h"
#include "Game/VehicleTask.h"

using Vehicle::VehicleTask;

namespace SetVehicle {

SetVehicleTask::SetVehicleTask(Task *parent, SetAdapter *owner)
    : Gadget(parent, owner), m_vehicle(0), m_vehicleCreated(0) {
    m_name = "SetVehicle";
    ReadOwner(owner);
    m_blockCheck = TBlockManage::CreateBlockCheck(&m_position);

    if (!CheckComId()) {
        m_vehicleCreated = 1;
    }
}

SetVehicleTask::~SetVehicleTask() {
    ReleaseVehicle();
}

void SetVehicleTask::UpdateBody(float dt) {
    if (m_vehicleCreated == 0) {
        if (m_blockCheck.get() == 0 || !TBlockManage::IsCheckLoading(m_blockCheck)) {
            CreateVehicle();
            if (m_vehicle != 0) {
                m_vehicle->SetTransform(&m_position, &m_rotation);
            }
        }
    } else {
        CheckVehicle();
        if (m_vehicle == 0) {
            Finish();
        }
    }
}

void SetVehicleTask::ResetFromOwner(SetAdapter *owner) {
    ReadOwner(owner);
    CreateVehicle();
    if (m_vehicle != 0) {
        m_vehicle->SetTransform(&m_position, &m_rotation);
    }
    CheckVehicle();
}

bool SetVehicleTask::CheckComId() {
    u8 comId = m_comId;

    if (comId != 0 && SwitchManager::Instance()->GetState(comId) != 1) {
        ReleaseVehicle();
        if (m_owner != 0) {
            m_owner->DeactivateUntilOutOfRange();
        }
        return false;
    }

    return true;
}

void SetVehicleTask::CreateVehicle() {
    if (!CheckComId()) {
        return;
    }

    if (m_vehicle != 0) {
        if (m_vehicle->GetKind() == m_vehicleKind) {
            return;
        }
        ReleaseVehicle();
    }

    Vehicle::Kind::Id kind = static_cast<Vehicle::Kind::Id>(m_vehicleKind);

    if (Vehicle::IsAvailable(kind)) {
        m_vehicle = Vehicle::CreateVehicle(kind);
        if (m_vehicle != 0) {
            m_vehicle->SetRemovalRange(m_owner->GetRangeWithMargin());
        }
        m_vehicleCreated = 1;
    }
}

void SetVehicleTask::ReleaseVehicle() {
    if (m_vehicle != 0) {
        m_vehicle->Finish();
        m_vehicle = 0;
    }
}

} // namespace SetVehicle

void SetVehicle::SetVehicleTask::Initialize() {}

void SetVehicle::SetVehicleTask::Finalize() {}

void SetVehicle::SetVehicleTask::Create(SetAdapter *owner) {
    new SetVehicleTask(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget), owner);
}

/* The label callback of the "Vehicle" parameter (name inferred): the name of the vehicle kind the
 * value selects, or "Not Available" when that name is empty. */
static const char *GetParamLabel(GadgetParamCursor *cursor) {
    static const char *s_notAvailable = "Not Available";

    if (cursor->m_index == 0) {
        const char *name = Vehicle::GetName(static_cast<Vehicle::Kind::Id>(cursor->m_value));

        if (strcmp(name, "") == 0) {
            return s_notAvailable;
        }
        return name;
    }

    return 0;
}

static GadgetParamInfo s_paramInfo[] = {
    {PARAM_SINT32, "Vehicle", 1, 1, 13, 0.0f, 0.0f, 0.0f, GetParamLabel, 0},
    {PARAM_END},
};

GadgetTypeInfo g_setVehicleGadgetTypeInfo = {
    "SET_VEHICLE",
    SetVehicle::SetVehicleTask::Initialize,
    SetVehicle::SetVehicleTask::Finalize,
    SetVehicle::SetVehicleTask::Create,
    0,
    0,
    0x4F,
    1,
    0,
    10,
    s_paramInfo,
};
