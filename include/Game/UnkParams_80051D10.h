#ifndef GAME_UNKPARAMS_80051D10_H
#define GAME_UNKPARAMS_80051D10_H

#include "Game/fn_8040_vector_types.h"
#include "boost/function.hpp"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;
namespace Weapon {
namespace Bullet {
class BulletPosition;
/* Defined in Game/LaserReflectEventArgs.h. */
struct LaserReflectEventArgs;
} // namespace Bullet
class LockonTarget;
class WeaponBase;
} // namespace Weapon

/* A 12-byte holder of one boost::function1 (placeholder names; the original type is unknown). The
 * function maps a laser hit to the bullet's next motion: the laser bullet's code at USA (GUPE8P)
 * 0x80220E88 calls it with the record that 0x80220F14 builds when it is set, and takes the
 * default Weapon::Bullet::BulletPosition when it is empty. That the function is a member and not
 * a base follows from the holder's destructor (0x80051DBC), which destroys it with the member flag
 * -1, and from its assignment (0x80221160), which only forwards to boost::function1's. The
 * function type, a non-const reference argument included, is the one in the RTTI string of the
 * bound function that Game/PlayerShadowWeaponGun.cpp stores in it.
 * The record lives only for the call: the caller builds it in its stack frame (0x80220D24),
 * passes its address to 0x80220E88 (0x80220D34) and destroys it once the returned motion is
 * assigned (0x80220D4C), so the function may read it during the call, and anything it keeps must
 * be copied.
 * The special members are implicit; their copies are at 0x80051EB4 (default constructor),
 * 0x80051DBC (destructor), 0x80221160 (assignment) and 0x80221808 (copy constructor). */
struct UnkMotionCallback_80051EB4 {
    /* Whether the function is set (names inferred). The original has two levels here: the laser
     * bullet calls the copy at USA (GUPE8P) 0x80220F64, which only calls the one at 0x80220F84,
     * which tests the function's manager. */
    bool IsSet() const {
        return HasFunction();
    }
    bool HasFunction() const {
        return !function.empty();
    }
    /* Returns the function's result for hit, or a default-constructed motion when the function is
     * empty (name inferred; USA (GUPE8P) 0x80220E88). Defined in BulletLaser.cpp, its only user,
     * because Weapon::Bullet::BulletPosition is not complete here. The non-const receiver is
     * inferred from the result pointer copy preceding the function manager load. */
    Weapon::Bullet::BulletPosition Call(Weapon::Bullet::LaserReflectEventArgs &hit);
    /* Sets the function (inferred; the out-of-line copy at USA (GUPE8P) 0x8023CE0C only calls
     * boost::function1's assignment and returns the holder). */
    UnkMotionCallback_80051EB4 &
    operator=(const boost::function1<Weapon::Bullet::BulletPosition,
                                     Weapon::Bullet::LaserReflectEventArgs &> &f) {
        function = f;
        return *this;
    }

    boost::function1<Weapon::Bullet::BulletPosition, Weapon::Bullet::LaserReflectEventArgs &>
        function;
};
CHECK_SIZEOF(UnkMotionCallback_80051EB4, 0xC);

/* The 0x44-byte block that the constructors at 0x80051D10 and 0x800693AC build (placeholder name;
 * the original class is unknown). The first copies the owner and the lock-on target, stores the
 * translation of the matrix at 0x10, the matrix's rotation applied to a constant vector at 0x1C, a
 * copy of arg4 at 0x28 and arg2 at 0x34; the second copies the owner, leaves the lock-on target
 * empty, copies position, direction and arg4 to 0x10, 0x1C and 0x28 and stores arg2 at 0x34
 * (behaviour inferred). The destructor is at 0x8005C410. Taking the vectors of the second
 * constructor by reference is inferred from the temporary the BA GUNSHIP gadget passes. */
class UnkParams_80051D10 {
  public:
    UnkParams_80051D10(const boost::weak_ptr<CharInfo> &owner,
                       const boost::shared_ptr<Weapon::LockonTarget> &target, int arg2,
                       const Fn8040Matrix34 *matrix, const Fn8040Vector3 *arg4);
    UnkParams_80051D10(const boost::weak_ptr<CharInfo> &owner, int arg2,
                       const Fn8040Vector3 &position, const Fn8040Vector3 &direction,
                       const Fn8040Vector3 &arg4);
    /* The constructor at 0x80051FC8: copies the owner, leaves the lock-on target empty, copies
     * position and direction to 0x10 and 0x1C and stores arg2 at 0x34; when the owner still
     * locks, it copies the locked character info's field_0x18 to 0x28, and otherwise sets 0x28
     * to the clear value (fn_8040CE60) (behaviour from its body; the reference parameters are
     * inferred). */
    UnkParams_80051D10(const boost::weak_ptr<CharInfo> &owner, int arg2,
                       const Fn8040Vector3 &position, const Fn8040Vector3 &direction);
    /* The constructor at 0x80069218: as the one at 0x800693AC, but it also copies target to 0x8
     * (behaviour from its body; the reference parameters are inferred). */
    UnkParams_80051D10(const boost::weak_ptr<CharInfo> &owner,
                       const boost::shared_ptr<Weapon::LockonTarget> &target, int arg2,
                       const Fn8040Vector3 &position, const Fn8040Vector3 &direction,
                       const Fn8040Vector3 &arg4);
    /* The copy constructor and destructor are implicit: the copy constructor's out-of-line copy
     * (USA (GUPE8P) 0x80221790) follows its first caller, the laser rifle's ShootAt (0x802216F0),
     * and the destructor's first kept copy is in Game/WeaponAntiAircraftRifle.cpp (0x8005C410). */

    /* 0x00 */ boost::weak_ptr<CharInfo> m_owner;
    /* 0x08 */ boost::shared_ptr<Weapon::LockonTarget> m_target;
    /* 0x10 */ Fn8040Vector3 field_0x10;
    /* 0x1C */ Fn8040Vector3 field_0x1C;
    /* 0x28 */ Fn8040Vector3 field_0x28;
    /* 0x34 */ int field_0x34;
    /* BkWormBase's stack frame at 0x80192608 leaves 0x44 bytes for the block (the other users'
     * code is the same with 0x44 and 0x48). */
    /* 0x38 */ UnkMotionCallback_80051EB4 field_0x38;
};
CHECK_SIZEOF(UnkParams_80051D10, 0x44);

/* The object that the callback at 0xC of UnkFactory_8051DDC8 returns (placeholder name; the
 * original class is unknown). UnkResult_80051B58(false) constructs it when there is no callback. */
class UnkResult_80051B58;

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
    /* 0x08 */ void (*create)(const UnkParams_80051D10 *params);
    /* Called by fn_80051AF0 with the parameters and a float; its result is returned by value. The
     * reference spelling is inferred: EmbeddedBazooka::Bazooka passes a temporary built at the
     * call (USA (GUPE8P) 0x80350110). */
    /* 0x0C */ UnkResult_80051B58 (*field_0xC)(const UnkParams_80051D10 &params, float arg);
    /* 0x10 */ float field_0x10;
};
CHECK_SIZEOF(UnkFactory_8051DDC8, 0x14);

/* Bullet factory records referenced by the dispatch table in Game/fn_80051AC8.cpp.
 * Gun and cannon factory names are inferred; remaining records keep placeholder names. */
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
extern UnkFactory_8051DDC8 lbl_80546018;
extern UnkFactory_8051DDC8 lbl_8054602C;
extern UnkFactory_8051DDC8 lbl_80546040;
extern UnkFactory_8051DDC8 lbl_80546054;
extern UnkFactory_8051DDC8 lbl_80546068;
extern UnkFactory_8051DDC8 lbl_8054DB28;
extern UnkFactory_8051DDC8 lbl_8054DB3C;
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
 * from its body; the BA GUNSHIP gadget passes 0x1D for its shots; requires 0 <= kind < 72). The
 * bytes show only an address: Weapon::HeavyShot builds the block that fn_80069424 or fn_80069298
 * returns at r1+0x8, passes that address and destroys the block right after the call (USA (GUPE8P)
 * 0x802F1A50-0x802F1A68). The const reference spelling is inferred; a pointer to a named or bound
 * temporary gives the same code. */
void fn_80051C34(int kind, const UnkParams_80051D10 &params);
/* Call the function at 0x4 (fn_80051C80) or at 0x0 (fn_80051CC8) of the same record for kind when
 * the pointer and that function are set (behaviour from their bodies; requires 0 <= kind < 72).
 * Weapon::HeavyShot's unload and load hooks pass 0xB. */
void fn_80051C80(int kind);
void fn_80051CC8(int kind);
/* Build the parameters for a bullet of weapon from the position of matrix with the second
 * constructor above, arg as arg4 and arg2 0 when the weapon's owner locks and its field_0x5C is 1,
 * otherwise 1 (behaviour from their bodies). Both require a non-null live weapon and a valid
 * non-null matrix (both dereference matrix and call weapon->GetOwner() without null checks). The
 * direction is matrix applied to a constant vector (fn_8040B618) for fn_80069424, and the
 * normalised difference target - position for fn_80069298. The by-value return, the pointer, const
 * and reference spellings and the parameter names are inferred.
 * Weapon::ChaosSpear::ChaosSpear::fn_8005C0CC computes arg2 with the same rule in its own body, so
 * the three may share an unidentified inline helper. */
UnkParams_80051D10 fn_80069424(const Weapon::WeaponBase *weapon, Fn8040Matrix34 *matrix,
                               const Fn8040Vector3 &arg);
UnkParams_80051D10 fn_80069298(const Weapon::WeaponBase *weapon, Fn8040Matrix34 *matrix,
                               const Fn8040Vector3 &arg, const Fn8040Vector3 &target);
/* Returns field_0x10 of the UnkFactory_8051DDC8 record for kind, or 0.0f if unset (USA (GUPE8P)
 * 0x80051AC8; requires 0 <= kind < 72). */
float fn_80051AC8(int kind);
/* Calls field_0xC of the UnkFactory_8051DDC8 record for kind with params and arg, or returns
 * UnkResult_80051B58(false) if unset (USA (GUPE8P) 0x80051AF0; requires 0 <= kind < 72). */
UnkResult_80051B58 fn_80051AF0(int kind, const UnkParams_80051D10 &params, float arg);
/* Returns 0 (USA 0x800690D8) and no-op (USA 0x800690E0). */
int fn_800690D8(void);
void fn_800690E0(void);
/* Builds bullet parameters for a lock-on weapon from matrix and target (USA 0x800690E4); requires
 * a non-null live weapon and a valid non-null matrix (both are dereferenced unconditionally). */
UnkParams_80051D10 fn_800690E4(const Weapon::WeaponBase *weapon, Fn8040Matrix34 *matrix,
                               const boost::shared_ptr<Weapon::LockonTarget> &target);
/* As fn_80069424 without arg: the same position, direction and arg2, passed to the constructor at
 * 0x80051FC8 (the third above), which fills 0x28 itself (behaviour from its body; the by-value
 * return and the pointer and const spellings are inferred, as for fn_80069424). Requires a
 * non-null live weapon and a valid non-null matrix (both are dereferenced unconditionally). */
UnkParams_80051D10 fn_80069540(const Weapon::WeaponBase *weapon, Fn8040Matrix34 *matrix);
}

#endif
