/* The bullet description of the weapon kinds VacuumPod, VacuumEgg01 and VacuumEgg02. They shoot
 * nothing, so it has only a range. The file has its own start-up function in .ctors, right after
 * the one of BulletSatelliteLaser.cpp. File name inferred from the three weapons and from the
 * alphabetical link order of the North American Xbox release (see Weapon.cpp): there the
 * description (0x5253E4) is the last piece of data of the bullets' files, behind
 * BulletUtility.cpp's. */
#include "Game/Math/MetersToUnits.h"
#include "Game/Weapon/Bullet/Bullet.h"

const Weapon::Bullet::Description g_vacuumBulletDescription = {0, 0, 0, 0, MetersToUnits(60.0f)};
