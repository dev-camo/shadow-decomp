/* The vehicle kind table: one entry per vehicle kind with the kind's record and a flag byte that
 * fn_801B4850 sets (BatteryArmy and BatteryBlackKiller call it for kinds 10 and 11, GunLift's
 * set-object hook for 12 and 13), and the function that creates a vehicle of a kind. Original file
 * name unknown; the function and table names are placeholders or inferred from behaviour.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/VehicleTask.h"
#include "Game/TVehicleBase.h"
#include "Game/TVehicleCar.h"
#include "Game/TaskManager.h"
#include "Game/VehicleCharaColliMove.h"
#include "Game/VehicleResource.h"

/* An entry of the vehicle kind table (placeholder name). */
struct VehicleKindEntry {
    /* 0x0 */ Vehicle::VehicleKindInfo *info;
    /* fn_801B4850 sets it, fn_801B486C clears it, and fn_801B48D4 creates nothing while it is
     * clear (name inferred). */
    /* 0x4 */ bool enabled;
};
CHECK_SIZEOF(VehicleKindEntry, 0x8);

/* Indexed by vehicle kind; kind 0 has no record (name inferred). */
static VehicleKindEntry s_vehicleKinds[] = {
    {0, false},
    {&g_vehicleCarKindInfo[0].m_vehicle, false},
    {&g_vehicleCarKindInfo[1].m_vehicle, false},
    {&g_vehicleCarKindInfo[2].m_vehicle, false},
    {&g_vehicleCarKindInfo[3].m_vehicle, false},
    {&g_walkerKindInfo, false},
    {&g_walkerCannonKindInfo, false},
    {&g_airSaucerKindInfo, false},
    {&g_airWingKindInfo, false},
    {&g_airBoltKindInfo, false},
    {&lbl_805E52AC, false},
    {&lbl_805E52E4, false},
    {&lbl_805ED118, false},
    {&lbl_805ED120, false},
};

bool fn_801B4B5C(int kind) {
    return s_vehicleKinds[kind].enabled;
}

namespace Vehicle {

const char *GetName(int kind) {
    VehicleKindInfo *info = s_vehicleKinds[kind].info;

    if (info != 0) {
        return info->name;
    }
    return "";
}

} // namespace Vehicle

Vehicle::VehicleTask *fn_801B48D4(int kind) {
    Vehicle::VehicleKindInfo *info = s_vehicleKinds[kind].info;

    if (s_vehicleKinds[kind].enabled && info != 0 && info->create != 0) {
        Task *parent = TaskManager::Instance()->GetTaskRoot(12);
        Vehicle::TVehicleBase *created = info->create(kind);
        boost::shared_ptr<Vehicle::TVehicleBase> vehicle =
            boost::shared_ptr<Vehicle::TVehicleBase>(created);

        new Vehicle::CharaColliMove(parent, vehicle);
        return new Vehicle::VehicleTask(parent, vehicle);
    }
    return 0;
}

void fn_801B48B4(void) {
    fn_801C0AD4();
}

void fn_801B486C(void) {
    fn_801C0ADC();

    for (int i = 0; i < sizeof(s_vehicleKinds) / sizeof(s_vehicleKinds[0]); i++) {
        s_vehicleKinds[i].enabled = false;
    }
}

void fn_801B4850(int kind) {
    s_vehicleKinds[kind].enabled = true;
}
