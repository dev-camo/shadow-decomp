/* The bullet record of Weapon::Kind::VacuumPod, VacuumEgg01 and VacuumEgg02 in the table
 * lbl_8051D720: it has no functions, only a length of 60 metres at 0x10. The original file's name
 * is unknown; the record has its own start-up function in .ctors, right after the one of the
 * BulletSatelliteLaser file. */
#include "Game/MetersToUnits.h"
#include "Game/UnkParams_80051D10.h"

UnkFactory_8051DDC8 lbl_8054DB70 = {
    0, 0, 0, 0, MetersToUnits(60.0f),
};
