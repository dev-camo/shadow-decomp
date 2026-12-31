#ifndef GAME_VEHICLE_VEHICLE_H
#define GAME_VEHICLE_VEHICLE_H

#include "Game/Vehicle/VehicleKind.h"
#include "Game/Vehicle/VehicleTask.h"
#include "layout_check.h"

namespace Vehicle {

class TVehicleBase;

/* The name and factory for one kind of vehicle (type and member names inferred). */
struct Description {
    /* 0x0 */ const char *name;
    /* 0x4 */ TVehicleBase *(*create)(Kind::Id kind);
};
CHECK_SIZEOF(Vehicle::Description, 0x8);

/* Returns the name in the description, or an empty string for a kind without one. The North
 * American Xbox release names the function and its parameter in the Japanese diagnostic
 * "Vehicle::GetName() kind is out of range" (translated, 0x23DEF0, USA (GUPE8P) 0x801B4B34). */
const char *GetName(Kind::Id kind);

/* VehicleDataStart calls InitializeTable. Each vehicle type calls SetAvailable when it requests its
 * resources. VehicleDataEnd calls FinalizeTable to clear all the flags. Kind arguments index the
 * table directly and must be in the range Kind::None through Kind::GunLiftLocal. The function names
 * below are inferred. */
void InitializeTable();
void FinalizeTable();
void SetAvailable(Kind::Id kind);
bool IsAvailable(Kind::Id kind);

/* Creates a vehicle and two tasks under the Vehicle root. Failure to allocate CharaColliMove still
 * allows the VehicleTask to be created. Returns null if the kind is unavailable, the description or
 * factory is absent, or allocation of the VehicleTask fails. */
VehicleTask *CreateVehicle(Kind::Id kind);

} // namespace Vehicle

/* Descriptions in table order (names inferred). The four car kinds keep their descriptions with
 * their gadget descriptors in TVehicleCar.cpp. */
extern const Vehicle::Description g_walkerDescription;
extern const Vehicle::Description g_walkerCannonDescription;
extern const Vehicle::Description g_airSaucerDescription;
extern const Vehicle::Description g_airWingDescription;
extern const Vehicle::Description g_airBoltDescription;
extern const Vehicle::Description g_batteryArmyDescription;
extern const Vehicle::Description g_batteryBlackKillerDescription;
extern const Vehicle::Description g_gunLiftExpressDescription;
extern const Vehicle::Description g_gunLiftLocalDescription;

#endif
