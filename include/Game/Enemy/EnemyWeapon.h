#ifndef GAME_ENEMY_ENEMYWEAPON_H
#define GAME_ENEMY_ENEMYWEAPON_H

#include "Game/System/MaterialParam.h"
#include "Game/Weapon/WeaponKind.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include "layout_check.h"

class CharInfo;

namespace Weapon {
class WeaponBase;
}

/* EnemyWeapon is the RTTI name. The method and field names are inferred.
 * The enemy holds this object and shares the underlying WeaponBase. */
class EnemyWeapon {
  public:
    /* Neither this constructor nor SetWeapon checks the index passed to Weapon::CreateWeapon. */
    EnemyWeapon(const boost::weak_ptr<CharInfo> &owner, Weapon::Kind::Id weaponKind);

    void Hide();
    void Show();
    void SetAlpha(float alpha);
    /* Spawn an item with its grip at the current pose. The enemy still owns the weapon. */
    void Drop(const Vector3 &velocity);

    bool IsVacuum() const;
    void StartVacuum();
    void StopVacuum();

    bool IsStick() const;
    bool IsStickAttacking() const;
    void StartStickAttack();
    void EndStickAttack();

    /* Only guns, cannons, lock-on weapons and lasers respond to Shoot. */
    void Shoot();
    void ShootGun();
    void ShootCannon();
    void ShootLockon();
    void ShootLaser();

    /* The mount uses the node's -Z direction. The two poses take +Y and -Y as up,
     * respectively. SetPoseFromMatrix extracts the angles directly with GetRotZXY.
     * All three leave the current pose alone when the matrix is null. */
    void SetMountPose(const Matrix34 *matrix);
    void SetInvertedMountPose(const Matrix34 *matrix);
    void SetPoseFromMatrix(const Matrix34 *matrix);

    /* Requires a weapon. Update handles the other types directly. */
    void UpdateVacuum(float dt);
    /* Release the previous reference first. The new model borrows m_materialParam. */
    void SetWeapon(Weapon::Kind::Id weaponKind);

    /* All seven callers write this flag before Shoot. The E3 2005 build (G9SJ8P, 0x80202528)
     * uses it to aim a gun at the player if available. The retail gun ignores it.
     * The type and name are inferred. */
    /* 0x00 */ bool m_aimAtPlayer;
    /* 0x04 */ boost::weak_ptr<CharInfo> m_owner;
    /* 0x0C */ boost::shared_ptr<Weapon::WeaponBase> m_weapon;
    /* 0x14 */ Vector3 m_position;
    /* 0x20 */ Angle3 m_rotation;
    /* An attempt counts even when the cast fails and nothing fires. */
    /* 0x2C */ u32 m_lastShotAttemptFrame;
    /* The constructor clears both fields. No use is known. */
    /* 0x30 */ int field_0x30;
    /* 0x34 */ float field_0x34;
    /* 0x38 */ MaterialParam m_materialParam;

    /* The vtable pointer follows the data at 0x64. The two slots in USA (GUPE8P)
     * at 0x8053B220 and 0x8053B224 point to 0x801AB888 and 0x801AB4F4. */
    virtual ~EnemyWeapon();
    virtual void Update(float dt);

  private:
    /* Leave a stage frame between attempts. The unsigned sum wraps at 0xFFFFFFFF,
     * so a second shot can pass on that same frame. This helper is inferred.
     * Writing the test directly in all four methods gives the same code. */
    bool CanShootOnFrame(u32 frame) const {
        return m_lastShotAttemptFrame + 1 < frame;
    }
};
CHECK_SIZEOF_GC(EnemyWeapon, 0x68);
CHECK_SIZEOF_PS2(EnemyWeapon, 0x80);

#endif
