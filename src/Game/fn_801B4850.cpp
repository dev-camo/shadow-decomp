/* The vehicle type table: one entry per vehicle type with the type's record and a flag byte that
 * fn_801B4850 sets (BatteryArmy and BatteryBlackKiller call it for types 10 and 11, GunLift's
 * set-object hook for 12 and 13), and the function that creates a vehicle of a type. Original file
 * name unknown; the function and table names are placeholders or inferred from behaviour.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/VehicleTask.h"
#include "Game/TVehicleBase.h"
#include "Game/TVehicleCar.h"
#include "Game/TaskManager.h"
#include "Game/VehicleCharaColliMove.h"
#include "Game/VehicleResource.h"

/* An entry of the vehicle type table (placeholder name). */
struct VehicleTypeEntry {
    /* 0x0 */ Vehicle::VehicleTypeInfo *info;
    /* fn_801B4850 sets it, fn_801B486C clears it, and fn_801B48D4 creates nothing while it is
     * clear (name inferred). */
    /* 0x4 */ bool enabled;
};
CHECK_SIZEOF(VehicleTypeEntry, 0x8);

/* Indexed by vehicle type; type 0 has no record (name inferred). */
static VehicleTypeEntry s_vehicleTypes[] = {
    {0, false},
    {&lbl_8053B948[0].m_vehicle, false},
    {&lbl_8053B948[1].m_vehicle, false},
    {&lbl_8053B948[2].m_vehicle, false},
    {&lbl_8053B948[3].m_vehicle, false},
    {&lbl_805E83D8, false},
    {&lbl_805E83E4, false},
    {&lbl_805E8440, false},
    {&lbl_805E8464, false},
    {&lbl_805EC0E4, false},
    {&lbl_805E52AC, false},
    {&lbl_805E52E4, false},
    {&lbl_805ED118, false},
    {&lbl_805ED120, false},
};

bool fn_801B4B5C(int type) {
    return s_vehicleTypes[type].enabled;
}

namespace Vehicle {

const char *GetName(int kind) {
    VehicleTypeInfo *info = s_vehicleTypes[kind].info;

    if (info != 0) {
        return info->name;
    }
    return "";
}

} // namespace Vehicle

Vehicle::VehicleTask *fn_801B48D4(int type) {
    Vehicle::VehicleTypeInfo *info = s_vehicleTypes[type].info;

    if (s_vehicleTypes[type].enabled && info != 0 && info->create != 0) {
        Task *parent = TaskManager::Instance()->GetTaskRoot(12);
        Vehicle::TVehicleBase *created = info->create(type);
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

    for (int i = 0; i < sizeof(s_vehicleTypes) / sizeof(s_vehicleTypes[0]); i++) {
        s_vehicleTypes[i].enabled = false;
    }
}

void fn_801B4850(int type) {
    s_vehicleTypes[type].enabled = true;
}
