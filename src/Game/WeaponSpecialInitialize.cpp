/* The functions that run the special weapons' load and unload hooks (file name inferred: the file
 * sits between WeaponSpecialHealCannon.cpp and WeaponSpecialKatana.cpp). Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/WeaponSpecialInitialize.h"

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
