#ifndef GAME_ENEMYWEAPON_H
#define GAME_ENEMYWEAPON_H

#include "Game/MaterialParam.h"
#include "Game/WeaponKind.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace Weapon {
class WeaponBase;
}

/* Original RTTI name, with no bases: the weapon an enemy carries. Its vtable (0x8053B218, USA) has
 * the destructor (0x801AB888) and one more slot (0x801AB4F4), which EggPawnBase calls with the
 * frame time; the vtable pointer sits at 0x64, after the members declared before the first virtual
 * function. The method names are placeholders. */
class EnemyWeapon {
  public:
    /* Copies owner, clears the rotation and the members at 0x30 and 0x34, creates the weapon of
     * weaponKind (fn_801AB754), then clears field_0x2C and sets m_materialParam.lightNum to 8.
     * weaponKind must be a valid weapon kind: fn_8005BBF4 indexes its table without a range
     * check. */
    EnemyWeapon(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id weaponKind);

    /* fn_801AA830 and fn_801AA868 call slot 0x18 and slot 0x14 of the weapon when there is one
     * (fn_8005CF38 and fn_8005CF64 in Weapon::WeaponBase). */
    void fn_801AA830();
    void fn_801AA868();
    /* When there is a weapon, passes the position, the rotation, offset, the weapon's m_kind and
     * -1 to SpawnScatteringWeapon, which drops the weapon's item there. */
    void fn_801AA8A0(const Vector3 &offset);
    /* Stores value as the alpha of m_materialParam, which fn_801AB754 passes to the weapon's
     * model. */
    void fn_801AA8E4(float value);
    /* When the weapon is a Weapon::WeaponVacuumBase, call its StopVacuum and StartVacuum. */
    void fn_801AA8EC();
    void fn_801AA9E8();
    /* Returns IsAttacking of the weapon when it is a Weapon::WeaponStickBase, otherwise false. */
    bool fn_801AAA54();
    /* When the weapon is a Weapon::WeaponStickBase, call its EndAttack and StartAttack. */
    void fn_801AAB68();
    void fn_801AABD4();
    /* Return whether there is a weapon of the type Vacuum and of the type Stick. */
    bool fn_801AAC40();
    bool fn_801AAC68();
    /* The shots of the laser, lock-on, cannon and gun weapons (fn_801AB3F0 picks one by type). Each
     * returns unless field_0x2C + 1 is below the frame counter g_gameState.clock.stageFrameCount,
     * so normally an attempt is accepted at most every other frame. An accepted attempt stores the
     * counter in field_0x2C before the weapon's cast is tested, so it counts even when the weapon
     * is not of that type and nothing is fired. The comparison is unsigned: when field_0x2C is
     * 0xFFFFFFFF the sum wraps to 0, so if the counter is also 0xFFFFFFFF a second call in the same
     * frame passes too. */
    void fn_801AAC90();
    void fn_801AADC0();
    void fn_801AB244();
    void fn_801AB310();
    /* Shoots with the weapon when there is one, by its type (Gun, Cannon, Lockon and Laser; the
     * others do nothing). */
    void fn_801AB3F0();
    /* Passes the position and the rotation to the weapon's fn_8005CFF0, then dt to its Update.
     * The weapon must exist. */
    void fn_801AB48C(float dt);
    /* Set the position to the matrix's translation and the rotation to the one that turns the
     * forward axis (0, 0, -1) and the up axis, (0, 1, 0) for fn_801AB590 and (0, -1, 0) for
     * fn_801AB650, as the matrix does. They do nothing for a null matrix. */
    void fn_801AB590(Matrix34 *matrix);
    void fn_801AB650(Matrix34 *matrix);
    /* Sets the position to the matrix's translation and the rotation to GetRotZXY's angles of the
     * matrix; nothing for a null matrix. */
    void fn_801AB710(Matrix34 *matrix);
    /* Releases the weapon, creates the one of weaponKind for the owner (fn_8005BBF4) and, when it
     * has a model, passes m_materialParam to that model (WeaponModel::SetMaterialParam). weaponKind
     * is not range checked (see the constructor). */
    void fn_801AB754(Weapon::Kind::Id weaponKind);

    /* 0x00 */ unsigned char field_0x0; /* EggPawnBase clears it before calling fn_801AB3F0 */
    /* 0x04 */ boost::weak_ptr<CharInfo> m_owner;              /* name inferred */
    /* 0x0C */ boost::shared_ptr<Weapon::WeaponBase> m_weapon; /* name inferred */
    /* 0x14 */ Vector3 m_position;                             /* name inferred */
    /* 0x20 */ UnkRotation3 m_rotation;                        /* name inferred */
    /* The frame counter's value at the last accepted shot attempt (see fn_801AAC90). */
    /* 0x2C */ u32 field_0x2C;
    /* 0x30 */ int field_0x30;   /* cleared by the constructor; not read in this file */
    /* 0x34 */ float field_0x34; /* cleared by the constructor; not read in this file */
    /* 0x38 */ MaterialParam m_materialParam; /* name inferred */

    /* Releases the weapon first when there is one (0x801AB888, USA). */
    virtual ~EnemyWeapon();
    /* With a vacuum weapon calls fn_801AB48C; with any other weapon does the same in
     * place. Does nothing without a weapon. */
    virtual void fn_801AB4F4(float dt);
};
CHECK_SIZEOF(EnemyWeapon, 0x68);

#endif
