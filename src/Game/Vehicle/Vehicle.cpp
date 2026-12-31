/* Vehicle registration and creation (Vehicle.h). The file name is inferred from the namespace
 * of Vehicle::GetName and the link order in the North American Xbox release. The table functions
 * (GetName at 0x23DEF0) precede VehicleAttack.cpp (0x23E170). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */

#include "Game/Vehicle/Vehicle.h"
#include "Game/Vehicle/VehicleTask.h"
#include "Game/Vehicle/TVehicleBase.h"
#include "Game/Vehicle/TVehicleCar.h"
#include "Game/Common/TaskManager.h"
#include "Game/Vehicle/VehicleCharaColliMove.h"
#include "Game/Vehicle/VehicleResource.h"

/* One vehicle kind and its availability in the current stage (names inferred). */
struct VehicleKindEntry {
    /* 0x0 */ const Vehicle::Description *description;
    /* 0x4 */ bool available;
};
CHECK_SIZEOF(VehicleKindEntry, 0x8);

/* Indexed by vehicle kind. Kind::None has no description. */
static VehicleKindEntry s_vehicleKinds[Vehicle::Kind::Count] = {
    {0, false},
    {&g_vehicleCarKindInfo[0].m_vehicle, false},
    {&g_vehicleCarKindInfo[1].m_vehicle, false},
    {&g_vehicleCarKindInfo[2].m_vehicle, false},
    {&g_vehicleCarKindInfo[3].m_vehicle, false},
    {&g_walkerDescription, false},
    {&g_walkerCannonDescription, false},
    {&g_airSaucerDescription, false},
    {&g_airWingDescription, false},
    {&g_airBoltDescription, false},
    {&g_batteryArmyDescription, false},
    {&g_batteryBlackKillerDescription, false},
    {&g_gunLiftExpressDescription, false},
    {&g_gunLiftLocalDescription, false},
};

namespace Vehicle {

bool IsAvailable(Kind::Id kind) {
    return s_vehicleKinds[kind].available;
}

const char *GetName(Kind::Id kind) {
    const Description *description = s_vehicleKinds[kind].description;

    if (description) {
        return description->name;
    }
    return "";
}

VehicleTask *CreateVehicle(Kind::Id kind) {
    const Description *description = s_vehicleKinds[kind].description;

    if (s_vehicleKinds[kind].available && description && description->create) {
        Task *parent = TaskManager::Instance()->GetTaskRoot(TaskRoot::Vehicle);
        TVehicleBase *created = description->create(kind);
        boost::shared_ptr<TVehicleBase> vehicle = boost::shared_ptr<TVehicleBase>(created);

        new CharaColliMove(parent, vehicle);
        return new VehicleTask(parent, vehicle);
    }
    return 0;
}

void InitializeTable() {
    fn_801C0AD4();
}

void FinalizeTable() {
    fn_801C0ADC();

    for (int i = 0; i < Kind::Count; i++) {
        s_vehicleKinds[i].available = false;
    }
}

void SetAvailable(Kind::Id kind) {
    s_vehicleKinds[kind].available = true;
}

} // namespace Vehicle
