#ifndef GAME_WEAPON_WEAPON_H
#define GAME_WEAPON_WEAPON_H

#include "Game/Weapon/WeaponKind.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

/* The weapon table: the description of each weapon kind, which the weapon's own file defines, and
 * whether the kind is available. The functions index the table without a range check and require a
 * kind below Weapon::Kind::Count.
 *
 * The names are inferred. Their form is that of the vehicles' table, one of whose functions the
 * North American Xbox release names: Vehicle::GetName (0x470C70). */
namespace Weapon {

class Item;
class WeaponBase;

/* The description of a weapon kind. */
struct Description {
    /* 0x00 */ const char *name;
    /* Creates the weapon that a character carries. Null for GunBattery and BKBattery, whose
     * vehicles shoot without a weapon object. */
    /* 0x04 */ WeaponBase *(*createWeapon)(const boost::weak_ptr<CharInfo> &owner);
    /* Creates the weapon as an object of the stage. Null for the two batteries as well. */
    /* 0x08 */ Item *(*createItem)();
    /* Plays the sound and the effects of a shot at matrix, for the enemies, bosses and vehicles
     * that shoot without a weapon object. Null for most kinds; the North American Xbox release then
     * prints that there is no ShootEffect (0x473714). */
    /* 0x0C */ void (*shootEffect)(const Matrix34 *matrix);
    /* The size of the cylinder that is the collision of a weapon lying in the stage. */
    /* 0x10 */ float collisionRadius;
    /* 0x14 */ float collisionHalfLength;
    /* 0x18 */ int ammo;     /* what the player gets with the weapon */
    /* 0x1C */ int handPair; /* the player's hands with the weapon (PlayerMotion::SelectHandPair) */
    /* 0x20 */ int pickupSound; /* only the low 16 bits are read */
    /* How far the arm with the weapon turns to the side, in parts of 90 degrees. */
    /* 0x24 */ float gripAngleRatio;
    /* The factor of a shot's recoil. The variable editor of the E3 2005 prototype (G9SJ8P) labels
     * it "ShootReaction" (texts at 0x8040AEE0 and 0x8040B148) for three weapons (0x80081670,
     * 0x80081D80 and 0x80081F90). */
    /* 0x28 */ float shootReaction;
    /* 0x2C */ float shootBrake; /* the part of the player's speed that a shot takes away */
};
CHECK_SIZEOF(Weapon::Description, 0x30);

/* The hooks of the gadgets WeaponDataStart and WeaponDataEnd call these two. InitializeTable only
 * asks for the weapons' group in the variable editor, which creates it where the game has an editor
 * (GetVariableGroup, WeaponUtility.h); FinalizeTable deletes it and makes every kind
 * unavailable. */
void InitializeTable();
void FinalizeTable();

/* Makes the kind available. Each weapon's load hook calls it. */
void SetAvailable(Kind::Id kind);
bool IsAvailable(Kind::Id kind);

/* Creates the weapon that owner carries and stores a weak pointer to it in the weapon itself. The
 * result is empty when the kind is not available or has no createWeapon. */
boost::shared_ptr<WeaponBase> CreateWeapon(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind);
/* Creates the weapon as an object of the stage, with ammo as its ammunition (-1 for the default
 * amount). The result is empty when the kind is not available or has no createItem. */
boost::shared_ptr<Item> CreateItem(Kind::Id kind, int ammo);

/* These read the kind's description. Without one the name is "", the sound 0xFFFF (none) and every
 * other value 0. */
const char *GetName(Kind::Id kind);
int GetDefaultAmmo(Kind::Id kind);
int GetHandPair(Kind::Id kind);
unsigned short GetPickupSound(Kind::Id kind);
float GetGripAngleRatio(Kind::Id kind);
float GetShootReaction(Kind::Id kind);
float GetShootBrake(Kind::Id kind);
/* x is the radius and y half the length. */
Vector2 GetCollisionSize(Kind::Id kind);
/* Passes matrix to the description's shootEffect when it has one. The reference is inferred:
 * BatteryArmy passes ToMatrix34's result straight to it (USA (GUPE8P) 0x800E9034-0x800E9040), and a
 * named matrix in between adds a copy that the original does not have. */
void PlayShootEffect(Kind::Id kind, const Matrix34 &matrix);

/* These read the kind's entry in the table: the vibration of the player's pad at a shot (presetType
 * of Vibration::Start), -1 for none, and whether a vehicle picks the weapon up when it touches
 * it. */
int GetVibrationKind(Kind::Id kind);
bool CanPickUpInVehicle(Kind::Id kind);

} // namespace Weapon

/* The descriptions, in the order of the kinds. */
extern Weapon::Description g_handGunDescription;
extern Weapon::Description g_subMachineGunDescription;
extern Weapon::Description g_autoRifleDescription;
extern Weapon::Description g_antiAircraftRifleDescription;
extern Weapon::Description g_vulcanDescription;
extern Weapon::Description g_eggGunDescription;
extern Weapon::Description g_lightShotDescription;
extern Weapon::Description g_flashShotDescription;
extern Weapon::Description g_ringShotDescription;
extern Weapon::Description g_heavyShotDescription;
extern Weapon::Description g_grenadeDescription;
extern Weapon::Description g_bazookaDescription;
extern Weapon::Description g_tankCannonDescription;
extern Weapon::Description g_blackBarrelDescription;
extern Weapon::Description g_bigBarrelDescription;
extern Weapon::Description g_eggBazookaDescription;
extern Weapon::Description g_antiTankMissileDescription;
extern Weapon::Description g_rocketLauncher4Description;
extern Weapon::Description g_rocketLauncher8Description;
extern Weapon::Description g_wormShooterDescription;
extern Weapon::Description g_wideWormShooterDescription;
extern Weapon::Description g_bigWormShooterDescription;
extern Weapon::Description g_vacuumPodDescription;
extern Weapon::Description g_laserRifleDescription;
extern Weapon::Description g_splitterDescription;
extern Weapon::Description g_reflectorDescription;
extern Weapon::Description g_gunBatteryDescription;
extern Weapon::Description g_bkBatteryDescription;
extern Weapon::Description g_SurvivalKnifeDescription;
extern Weapon::Description g_blackSwordDescription;
extern Weapon::Description g_darkHammerDescription;
extern Weapon::Description g_EggSpearDescription;
extern Weapon::Description g_Stick0100Description;
extern Weapon::Description g_Stick0200Description;
extern Weapon::Description g_Stick0201Description;
extern Weapon::Description g_Stick0202Description;
extern Weapon::Description g_Torch0300Description;
extern Weapon::Description g_Stick0301Description;
extern Weapon::Description g_Stick0302Description;
extern Weapon::Description g_Stick0400Description;
extern Weapon::Description g_Stick0401Description;
extern Weapon::Description g_Stick0402Description;
extern Weapon::Description g_Stick0403Description;
extern Weapon::Description g_Stick0404Description;
extern Weapon::Description g_Stick0501Description;
extern Weapon::Description g_Stick0502Description;
extern Weapon::Description g_Stick0503Description;
extern Weapon::Description g_Stick0504Description;
extern Weapon::Description g_Stick0600Description;
extern Weapon::Description g_Stick0601Description;
extern Weapon::Description g_Stick0602Description;
extern Weapon::Description g_Stick0603Description;
extern Weapon::Description g_Stick0604Description;
extern Weapon::Description g_Stick0700Description;
extern Weapon::Description g_katana01Description;
extern Weapon::Description g_katana02Description;
extern Weapon::Description g_satelliteLaser01Description;
extern Weapon::Description g_satelliteLaser02Description;
extern Weapon::Description g_vacuumEgg01Description;
extern Weapon::Description g_vacuumEgg02Description;
extern Weapon::Description g_omochaoGun01Description;
extern Weapon::Description g_omochaoGun02Description;
extern Weapon::Description g_healCannon01Description;
extern Weapon::Description g_healCannon02Description;
extern Weapon::Description g_shadowRifleDescription;

#endif
