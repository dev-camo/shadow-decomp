#ifndef GAME_BULLET_H
#define GAME_BULLET_H

#include "Game/Callback.h"
#include "Game/WeaponKind.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
namespace Weapon {
namespace Bullet {
class BulletHit;
class BulletPosition;
/* Defined in Game/LaserReflectEventArgs.h. */
struct LaserReflectEventArgs;
} // namespace Bullet
class LockonTarget;
class WeaponBase;
} // namespace Weapon

/* The function that gives a laser bullet its next motion after a hit, and the holder of one (names
 * inferred). The function type, a non-const reference argument included, is the one in the RTTI
 * string of the bound function that Game/PlayerShadowWeaponGun.cpp stores. The record lives only
 * for the call: the caller builds it in its stack frame (USA (GUPE8P) 0x80220D24), passes its
 * address to the call (0x80220D34) and destroys it once the returned motion is assigned
 * (0x80220D4C), so the function may read it during the call and must copy anything it keeps. */
typedef boost::function1<Weapon::Bullet::BulletPosition, Weapon::Bullet::LaserReflectEventArgs &>
    LaserReflectCallback;
typedef CallbackHolder<Weapon::Bullet::BulletPosition, Weapon::Bullet::LaserReflectEventArgs &>
    LaserReflectCallbackHolder;

namespace Weapon {
namespace Bullet {

/* Whose bullet it is (names inferred): BulletBase chooses by it which objects the bullet can hit.
 * The original has an enumeration here too: the value is a word in the GameCube releases (USA
 * (GUPE8P) 0x80051D50) and a single byte in the PS2 release (SLUS-21261, 0x310E40), as the
 * enumerations of the two compilers are. */
namespace Side {
enum Id {
    /* The player, and the vehicles and guns that the player uses. */
    Player = 0,
    /* Every other shooter. */
    Enemy = 1
};
} // namespace Side

/* What a weapon passes on to make a bullet: who shoots at what, where the bullet starts and which
 * way it flies (name inferred). The constructors only differ in what they take. That their vectors
 * are references is inferred from the temporary that BAGunShip.cpp passes. */
class BulletParam {
  public:
    /* The bullet starts at the translation of matrix and flies along its negative z axis (USA
     * (GUPE8P) 0x80051D10). */
    BulletParam(const boost::weak_ptr<CharInfo> &owner,
                const boost::shared_ptr<LockonTarget> &target, Side::Id side,
                const Matrix34 *matrix, const Vector3 *shooterVelocity);
    /* Without a target (USA (GUPE8P) 0x800693AC). */
    BulletParam(const boost::weak_ptr<CharInfo> &owner, Side::Id side, const Vector3 &position,
                const Vector3 &direction, const Vector3 &shooterVelocity);
    /* Without a target. The shooter's velocity comes from the owner, and is 0 when that is gone
     * (USA (GUPE8P) 0x80051FC8). */
    BulletParam(const boost::weak_ptr<CharInfo> &owner, Side::Id side, const Vector3 &position,
                const Vector3 &direction);
    /* USA (GUPE8P) 0x80069218. */
    BulletParam(const boost::weak_ptr<CharInfo> &owner,
                const boost::shared_ptr<LockonTarget> &target, Side::Id side,
                const Vector3 &position, const Vector3 &direction, const Vector3 &shooterVelocity);
    /* The copy constructor and destructor are implicit: the copy constructor's out-of-line copy
     * (USA (GUPE8P) 0x80221790) follows its first caller, the laser rifle's ShootAt (0x802216F0),
     * and the destructor's first kept copy is in Game/WeaponAntiAircraftRifle.cpp (0x8005C410). */

    /* 0x00 */ boost::weak_ptr<CharInfo> m_owner;
    /* 0x08 */ boost::shared_ptr<LockonTarget> m_target;
    /* 0x10 */ Vector3 m_position;
    /* 0x1C */ Vector3 m_direction;       /* of any length */
    /* 0x28 */ Vector3 m_shooterVelocity; /* its part along m_direction makes the bullet faster */
    /* 0x34 */ Side::Id m_side;
    /* Gives a laser its new motion after a hit; the other bullets do not read it. BkWormBase's
     * stack frame at 0x80192608 leaves 0x44 bytes for the whole object (the other users' code is
     * the same with 0x44 and 0x48). */
    /* 0x38 */ LaserReflectCallbackHolder m_reflectCallback;
};
CHECK_SIZEOF(BulletParam, 0x44);

/* The bullet table: the description of the bullet that each weapon kind shoots. The functions index
 * the table without a range check and require a kind below Weapon::Kind::Count. The kind None, the
 * unused kinds 6 and 46, the weapons to strike with and the last four kinds have no description:
 * for them Initialize, Finalize and Create do nothing, EstimateHit reports no hit and GetRange
 * returns 0. The names are inferred; they follow those of the weapon table (Game/Weapon.h). */

/* The description of a weapon's bullet. Any of its functions can be null. */
struct Description {
    /* The load and unload hooks of the weapon call these two. */
    /* 0x00 */ void (*initialize)();
    /* 0x04 */ void (*finalize)();
    /* Creates the bullet. Nobody keeps the pointer: the bullet manager updates the bullet until it
     * deletes itself. The satellite lasers are tasks instead. */
    /* 0x08 */ void (*create)(const BulletParam &params);
    /* Follows the path of a bullet for at most time seconds without creating one, and returns what
     * it would hit. Only the kinds of Weapon::Bullet::Cannon and the two batteries have it. */
    /* 0x0C */ BulletHit (*estimateHit)(const BulletParam &params, float time);
    /* How far away the weapon's target can be. Most bullets also end there. */
    /* 0x10 */ float range;
};
CHECK_SIZEOF(Description, 0x14);

void Initialize(Kind::Id kind);
void Finalize(Kind::Id kind);
/* Shoots. That params is a reference, here and in the description, is inferred: the weapons pass
 * the parameters that they have built for the call (USA (GUPE8P) 0x802F1A50 and 0x80350110). */
void Create(Kind::Id kind, const BulletParam &params);
/* Without an estimateHit in the description the result is BulletHit(false), no hit. */
BulletHit EstimateHit(Kind::Id kind, const BulletParam &params, float time);
float GetRange(Kind::Id kind);

} // namespace Bullet
} // namespace Weapon

/* The descriptions, in the order of the kinds. The VacuumPod and the two VacuumEggs share one. */
extern const Weapon::Bullet::Description g_handGunBulletDescription;
extern const Weapon::Bullet::Description g_subMachineGunBulletDescription;
extern const Weapon::Bullet::Description g_autoRifleBulletDescription;
extern const Weapon::Bullet::Description g_antiAircraftRifleBulletDescription;
extern const Weapon::Bullet::Description g_vulcanBulletDescription;
extern const Weapon::Bullet::Description g_eggGunBulletDescription;
extern const Weapon::Bullet::Description g_lightShotBulletDescription;
extern const Weapon::Bullet::Description g_flashShotBulletDescription;
extern const Weapon::Bullet::Description g_ringShotBulletDescription;
extern const Weapon::Bullet::Description g_heavyShotBulletDescription;
extern const Weapon::Bullet::Description g_grenadeBulletDescription;
extern const Weapon::Bullet::Description g_bazookaBulletDescription;
extern const Weapon::Bullet::Description g_tankCannonBulletDescription;
extern const Weapon::Bullet::Description g_blackBarrelBulletDescription;
extern const Weapon::Bullet::Description g_bigBarrelBulletDescription;
extern const Weapon::Bullet::Description g_eggBazookaBulletDescription;
extern const Weapon::Bullet::Description g_antiTankMissileBulletDescription;
extern const Weapon::Bullet::Description g_rocketLauncher4BulletDescription;
extern const Weapon::Bullet::Description g_rocketLauncher8BulletDescription;
extern const Weapon::Bullet::Description g_wormShooterBulletDescription;
extern const Weapon::Bullet::Description g_wideWormShooterBulletDescription;
extern const Weapon::Bullet::Description g_bigWormShooterBulletDescription;
extern const Weapon::Bullet::Description g_vacuumBulletDescription;
extern const Weapon::Bullet::Description g_laserRifleBulletDescription;
extern const Weapon::Bullet::Description g_splitterBulletDescription;
extern const Weapon::Bullet::Description g_reflectorBulletDescription;
extern const Weapon::Bullet::Description g_gunBatteryBulletDescription;
extern const Weapon::Bullet::Description g_bkBatteryBulletDescription;
extern const Weapon::Bullet::Description g_katana01BulletDescription;
extern const Weapon::Bullet::Description g_katana02BulletDescription;
extern const Weapon::Bullet::Description g_satelliteLaser01BulletDescription;
extern const Weapon::Bullet::Description g_satelliteLaser02BulletDescription;
extern const Weapon::Bullet::Description g_omochaoGun01BulletDescription;
extern const Weapon::Bullet::Description g_omochaoGun02BulletDescription;
extern const Weapon::Bullet::Description g_healCannon01BulletDescription;
extern const Weapon::Bullet::Description g_healCannon02BulletDescription;
extern const Weapon::Bullet::Description g_shadowRifleBulletDescription;
/* These five are not in the table: the only class that shoots them uses them directly. */
extern const Weapon::Bullet::Description g_airBoltBulletDescription;
extern const Weapon::Bullet::Description g_eggShadowAndroidBulletDescription;
extern const Weapon::Bullet::Description g_gunBigfootBulletDescription;
extern const Weapon::Bullet::Description g_arkCannonBulletDescription;
extern const Weapon::Bullet::Description g_eggLastMechBulletDescription;

extern "C" {
/* Build the parameters of a bullet that the weapon fires from the position of matrix. The side is
 * Side::Player when the weapon's owner still exists and is a player (by its category), otherwise
 * Side::Enemy. The direction is the z axis of matrix for fn_80069424 and points to target for
 * fn_80069298 (behaviour from their bodies). Both require a non-null live weapon and a valid
 * non-null matrix, which nothing tests. The by-value return, the pointer, const and reference
 * spellings and the parameter names are inferred. Weapon::ChaosSpear::ChaosSpear::fn_8005C0CC
 * chooses the side in the same way in its own body, so the three may share an unidentified inline
 * helper. */
Weapon::Bullet::BulletParam fn_80069424(const Weapon::WeaponBase *weapon, Matrix34 *matrix,
                                        const Vector3 &shooterVelocity);
Weapon::Bullet::BulletParam fn_80069298(const Weapon::WeaponBase *weapon, Matrix34 *matrix,
                                        const Vector3 &shooterVelocity, const Vector3 &target);
/* Returns 0 (USA 0x800690D8) and no-op (USA 0x800690E0). */
int fn_800690D8(void);
void fn_800690E0(void);
/* As fn_80069424, for a weapon that locks on: the bullet gets target, and the shooter's velocity is
 * that of the weapon's owner when it is a player and 0 otherwise (USA (GUPE8P) 0x800690E4).
 * Requires a non-null live weapon and a valid non-null matrix. */
Weapon::Bullet::BulletParam fn_800690E4(const Weapon::WeaponBase *weapon, Matrix34 *matrix,
                                        const boost::shared_ptr<Weapon::LockonTarget> &target);
/* As fn_80069424, but the shooter's velocity is that of the weapon's owner, or 0 when that is gone
 * (behaviour from its body; the by-value return and the pointer and const spellings are inferred,
 * as for fn_80069424). Requires a non-null live weapon and a valid non-null matrix. */
Weapon::Bullet::BulletParam fn_80069540(const Weapon::WeaponBase *weapon, Matrix34 *matrix);
}

#endif
