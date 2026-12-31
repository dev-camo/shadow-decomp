#ifndef GAME_WEAPON_WEAPONSPECIAL_H
#define GAME_WEAPON_WEAPONSPECIAL_H

/* The load and unload hooks of the six special weapons and the two functions that call them all
 * (file name: see WeaponSpecial.cpp). Each weapon's file defines its pair; that they are
 * Initialize and Finalize hooks is inferred from the calls they make, which match
 * Weapon::HeavyShot::Initialize and Finalize. WeaponSpecialSatelliteLaser is named from RTTI
 * (WeaponSpecialSatelliteLaser::SatelliteLaser); the other five classes live in unnamed namespaces,
 * so their hook namespaces follow the sister file by inference. */

namespace WeaponSpecial {

/* Calls the six Finalize hooks (behaviour from its body); FinalizeWeaponDataEnd calls it. */
void Finalize();
/* Calls the six Initialize hooks (behaviour from its body); InitializeWeaponDataStart calls it. */
void Initialize();

} // namespace WeaponSpecial

namespace WeaponSpecialHealCannon {
void Finalize(); /* does nothing */
void Initialize();
} // namespace WeaponSpecialHealCannon

namespace WeaponSpecialKatana {
void Finalize();
void Initialize();
} // namespace WeaponSpecialKatana

namespace WeaponSpecialOmochaoGun {
void Finalize(); /* does nothing */
void Initialize();
} // namespace WeaponSpecialOmochaoGun

namespace WeaponSpecialSatelliteLaser {
void Finalize();
void Initialize();
} // namespace WeaponSpecialSatelliteLaser

namespace WeaponSpecialShadowRifle {
void Finalize();
void Initialize();
} // namespace WeaponSpecialShadowRifle

namespace WeaponSpecialVacuumEgg {
void Finalize(); /* does nothing */
void Initialize();
} // namespace WeaponSpecialVacuumEgg

#endif
