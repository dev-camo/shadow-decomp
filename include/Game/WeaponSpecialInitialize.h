#ifndef GAME_WEAPONSPECIALINITIALIZE_H
#define GAME_WEAPONSPECIALINITIALIZE_H

/* The load and unload hooks of the six special weapons and the two functions that call them all
 * (file name inferred: the file stands between WeaponSpecialHealCannon.cpp and
 * WeaponSpecialKatana.cpp in the alphabetical link order). Each weapon's file defines its pair;
 * that they are Initialize and Finalize hooks is inferred from the calls they make, which match
 * Weapon::HeavyShot::Initialize and Finalize. WeaponSpecialSatelliteLaser is named from RTTI
 * (WeaponSpecialSatelliteLaser::SatelliteLaser); the other five classes live in unnamed
 * namespaces, so their hook namespaces follow the sister file by inference. */

namespace WeaponSpecial {

/* Calls the six Finalize hooks (behaviour from its body); fn_8005E26C calls it. */
void Finalize();
/* Calls the six Initialize hooks (behaviour from its body); fn_8005E300 calls it. */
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
