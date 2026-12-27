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

} // namespace Bullet
} // namespace Weapon

/* A 0x14-byte record of the table that fn_80051C34 indexes, whose function at 0x8 creates an object
 * from the parameters (placeholder names; behaviour inferred from fn_80056B8C, the function
 * lbl_8051DDC8 holds, which allocates a 0x6C-byte object; lbl_8051DDDC holds fn_80056B3C). These
 * two records hold null at 0x0, 0x4 and 0xC; other records in the same table hold functions there,
 * which fn_80051CC8, fn_80051C80 and fn_80051AF0 call when they are set. */
struct UnkFactory_8051DDC8 {
    /* fn_80051CC8 calls it without setting arguments; the known callees take none. */
    /* 0x00 */ void (*field_0x0)();
    /* fn_80051C80 calls it without setting arguments; the known callees take none. */
    /* 0x04 */ void (*field_0x4)();
    /* 0x08 */ void (*create)(const Weapon::Bullet::BulletParam *params);
    /* Called by fn_80051AF0 with the parameters and a float; its result is returned by value. The
     * reference spelling is inferred: EmbeddedBazooka::Bazooka passes a temporary built at the
     * call (USA (GUPE8P) 0x80350110). */
    /* 0x0C */ Weapon::Bullet::BulletHit (*field_0xC)(const Weapon::Bullet::BulletParam &params,
                                                      float arg);
    /* 0x10 */ float field_0x10;
};
CHECK_SIZEOF(UnkFactory_8051DDC8, 0x14);

/* Bullet factory records referenced by the dispatch table in Game/Bullet.cpp. Gun, cannon, laser
 * and satellite laser factory names are inferred; remaining records keep placeholder names. */
extern const UnkFactory_8051DDC8 g_bulletGunFactory0;
extern const UnkFactory_8051DDC8 g_bulletGunFactory1;
extern const UnkFactory_8051DDC8 g_bulletGunFactory2;
extern const UnkFactory_8051DDC8 g_bulletGunFactory3;
extern const UnkFactory_8051DDC8 g_bulletGunFactory4;
extern const UnkFactory_8051DDC8 g_bulletGunFactory5;
extern const UnkFactory_8051DDC8 g_bulletGunFactory6;
extern const UnkFactory_8051DDC8 g_bulletGunFactory7;
extern const UnkFactory_8051DDC8 g_bulletGunFactory8;
extern const UnkFactory_8051DDC8 g_bulletGunFactory9;
extern const UnkFactory_8051DDC8 g_bulletGunFactory10;
extern const UnkFactory_8051DDC8 g_bulletGunFactory11;
extern const UnkFactory_8051DDC8 g_bulletGunFactory12;
extern const UnkFactory_8051DDC8 g_bulletGunFactory13;

extern const UnkFactory_8051DDC8 g_bulletCannonFactory0;
extern const UnkFactory_8051DDC8 g_bulletCannonFactory1;
extern const UnkFactory_8051DDC8 g_bulletCannonFactory2;
extern const UnkFactory_8051DDC8 g_bulletCannonFactory3;
extern const UnkFactory_8051DDC8 g_bulletCannonFactory4;
extern const UnkFactory_8051DDC8 g_bulletCannonFactory5;
extern const UnkFactory_8051DDC8 g_bulletCannonFactory6;
extern const UnkFactory_8051DDC8 g_bulletCannonFactory7;

extern const UnkFactory_8051DDC8 lbl_8051DD14;
extern const UnkFactory_8051DDC8 lbl_8051DD28;
extern const UnkFactory_8051DDC8 lbl_8051DD3C;
extern const UnkFactory_8051DDC8 lbl_8051DD50;
extern const UnkFactory_8051DDC8 lbl_8051DD64;
extern const UnkFactory_8051DDC8 lbl_8051DD78;

extern UnkFactory_8051DDC8 lbl_8051DEB0;
extern UnkFactory_8051DDC8 g_bulletLaserFactory0;
extern UnkFactory_8051DDC8 g_bulletLaserFactory1;
extern UnkFactory_8051DDC8 g_bulletLaserFactory2;
extern UnkFactory_8051DDC8 g_bulletLaserFactory3;
extern UnkFactory_8051DDC8 g_bulletLaserFactory4;
extern UnkFactory_8051DDC8 g_bulletSatelliteLaserFactory0;
extern UnkFactory_8051DDC8 g_bulletSatelliteLaserFactory1;
extern UnkFactory_8051DDC8 lbl_8054DB70;

/* The Weapon::AirBolt::AirBolt shots go through lbl_8051DD8C, the ArkCannon gadget's shots
 * through lbl_8051DDC8, and the EggLastMech boss's through lbl_8051DDDC. */
extern const UnkFactory_8051DDC8 lbl_8051DD8C;
/* EggShadowAndroid's shots (USA (GUPE8P) 0x8029CC48). */
extern const UnkFactory_8051DDC8 lbl_8051DDA0;
/* GunBigfoot's missiles (USA (GUPE8P) 0x802875D8). */
extern const UnkFactory_8051DDC8 lbl_8051DDB4;
extern const UnkFactory_8051DDC8 lbl_8051DDC8;
extern const UnkFactory_8051DDC8 lbl_8051DDDC;

extern "C" {
/* Passes params to the function at 0x8 of the 0x14-byte record that the pointer at index kind of
 * the table lbl_8051D720 addresses, when the pointer and that function are set (behaviour inferred
 * from its body; the BA GUNSHIP gadget passes Weapon::Kind::BKBattery for its shots; requires a
 * kind below Weapon::Kind::Count). The bytes show only an address: Weapon::HeavyShot builds the
 * parameters that fn_80069424 or fn_80069298 returns at r1+0x8, passes that address and destroys
 * them right after the call (USA (GUPE8P) 0x802F1A50-0x802F1A68). The const reference spelling is
 * inferred; a pointer to a named or bound temporary gives the same code. */
void fn_80051C34(Weapon::Kind::Id kind, const Weapon::Bullet::BulletParam &params);
/* Call the function at 0x4 (fn_80051C80) or at 0x0 (fn_80051CC8) of the same record for kind when
 * the pointer and that function are set (behaviour from their bodies; requires a kind below
 * Weapon::Kind::Count). Weapon::HeavyShot's unload and load hooks pass Weapon::Kind::HeavyShot. */
void fn_80051C80(Weapon::Kind::Id kind);
void fn_80051CC8(Weapon::Kind::Id kind);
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
/* Returns field_0x10 of the UnkFactory_8051DDC8 record for kind, or 0.0f if unset (USA (GUPE8P)
 * 0x80051AC8; requires 0 <= kind < 72). */
float fn_80051AC8(Weapon::Kind::Id kind);
/* Calls field_0xC of the UnkFactory_8051DDC8 record for kind with params and arg, or returns
 * BulletHit(false) if unset (USA (GUPE8P) 0x80051AF0; requires 0 <= kind < 72). Callers include
 * Game/BulletHit.h. */
Weapon::Bullet::BulletHit fn_80051AF0(Weapon::Kind::Id kind,
                                      const Weapon::Bullet::BulletParam &params, float arg);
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
