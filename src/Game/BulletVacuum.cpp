/* The bullet record of Weapon::Kind::VacuumPod, VacuumEgg01 and VacuumEgg02 in the table
 * lbl_8051D720: it has no functions, only a length of 60 metres at 0x10. The file has its own
 * start-up function in .ctors, right after the one of BulletSatelliteLaser.cpp. File name inferred
 * from the three weapons and from the alphabetical link order of the North American Xbox release
 * (see Game/Weapon.cpp): there the record (0x5253E4) is the last piece of data of the bullets'
 * files, behind BulletUtility.cpp's. */
#include "Game/MetersToUnits.h"
#include "Game/Bullet.h"

UnkFactory_8051DDC8 lbl_8054DB70 = {
    0, 0, 0, 0, MetersToUnits(60.0f),
};
