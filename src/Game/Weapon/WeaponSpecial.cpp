/* The functions that run the special weapons' load and unload hooks (file name inferred from the
 * alphabetical link order of the North American Xbox release, see Weapon.cpp: the file stands
 * between WeaponRocketLauncher.cpp and WeaponSpecialHealCannon.cpp there, 0x26BBD0). Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Weapon/WeaponSpecial.h"

namespace WeaponSpecial {

void Initialize() {
    WeaponSpecialKatana::Initialize();
    WeaponSpecialSatelliteLaser::Initialize();
    WeaponSpecialVacuumEgg::Initialize();
    WeaponSpecialOmochaoGun::Initialize();
    WeaponSpecialHealCannon::Initialize();
    WeaponSpecialShadowRifle::Initialize();
}

void Finalize() {
    WeaponSpecialKatana::Finalize();
    WeaponSpecialSatelliteLaser::Finalize();
    WeaponSpecialVacuumEgg::Finalize();
    WeaponSpecialOmochaoGun::Finalize();
    WeaponSpecialHealCannon::Finalize();
    WeaponSpecialShadowRifle::Finalize();
}

} // namespace WeaponSpecial
