#ifndef GAME_VEHICLE_VEHICLEKIND_H
#define GAME_VEHICLE_VEHICLEKIND_H

namespace Vehicle {
/* SET_VEHICLE selects NormalCar through GunLiftLocal. None has no factory. The names follow the
 * vehicle table (Vehicle::GetName). On GameCube the kind takes a word. The PS2 release (SLUS-21261)
 * stores it with sb at 0x3E9204 and reads it with lb at 0x3E85E8, which suggests an enum. Kind and
 * Id are inferred as in WeaponKind.h. */
namespace Kind {
enum Id {
    None = 0,
    NormalCar = 1,
    OpenCar = 2,
    ArmedCar = 3,
    Bike = 4,
    Walker = 5,
    WalkerCannon = 6,
    AirSaucer = 7,
    AirWing = 8,
    AirBolt = 9,
    BatteryArmy = 10,
    BatteryBlackKiller = 11,
    GunLiftExpress = 12,
    GunLiftLocal = 13,
    Count
};

} // namespace Kind
} // namespace Vehicle

#endif
