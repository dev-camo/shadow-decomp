/* The parameters of the bullets that the weapons fire: the functions that build a BulletParam from
 * a weapon. File name inferred from the alphabetical link order of the North American Xbox release
 * (see Game/Weapon.cpp), where the file stands between WeaponTorch.cpp and WeaponVacuumBase.cpp
 * (0x2722F0), and from the namespace GadgetUtility of the RTTI strings. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/WeaponUtility.h"

#include "Game/CharInfo.h"
#include "Game/Bullet.h"
#include "Game/WeaponBase.h"

namespace Weapon {

Bullet::BulletParam MakeBulletParam(const WeaponBase *weapon, const Matrix34 *matrix) {
    Vector3 pos(GetTranslation(matrix));
    Vector3 dir(matrix->TransformDirection(Vector3(0.0f, 0.0f, 1.0f)));
    boost::shared_ptr<CharInfo> owner(weapon->GetOwner().lock());
    Bullet::Side::Id side;
    if (owner.get() != 0 && owner->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        side = Bullet::Side::Player;
    } else {
        side = Bullet::Side::Enemy;
    }
    return Bullet::BulletParam(weapon->GetOwner(), side, pos, dir);
}

Bullet::BulletParam MakeBulletParam(const WeaponBase *weapon, const Matrix34 *matrix,
                                    const Vector3 &shooterVelocity) {
    Vector3 pos(GetTranslation(matrix));
    Vector3 dir(matrix->TransformDirection(Vector3(0.0f, 0.0f, 1.0f)));
    boost::shared_ptr<CharInfo> owner(weapon->GetOwner().lock());
    Bullet::Side::Id side;
    if (owner.get() != 0 && owner->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        side = Bullet::Side::Player;
    } else {
        side = Bullet::Side::Enemy;
    }
    return Bullet::BulletParam(weapon->GetOwner(), side, pos, dir, shooterVelocity);
}

Bullet::BulletParam MakeBulletParam(const WeaponBase *weapon, const Matrix34 *matrix,
                                    const Vector3 &shooterVelocity, const Vector3 &target) {
    Vector3 pos(GetTranslation(matrix));
    Vector3 dir((target - pos).Normalized());
    boost::shared_ptr<CharInfo> owner(weapon->GetOwner().lock());
    Bullet::Side::Id side;
    if (owner.get() != 0 && owner->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        side = Bullet::Side::Player;
    } else {
        side = Bullet::Side::Enemy;
    }
    return Bullet::BulletParam(weapon->GetOwner(), side, pos, dir, shooterVelocity);
}

Bullet::BulletParam MakeBulletParam(const WeaponBase *weapon, const Matrix34 *matrix,
                                    const boost::shared_ptr<LockonTarget> &target) {
    Vector3 shooterVelocity;
    Vector3 pos(GetTranslation(matrix));
    Vector3 dir(matrix->TransformDirection(Vector3(0.0f, 0.0f, 1.0f)));
    boost::shared_ptr<CharInfo> owner(weapon->GetOwner().lock());
    Bullet::Side::Id side;
    if (owner.get() != 0 && owner->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        side = Bullet::Side::Player;
        shooterVelocity = owner->m_velocity;
    } else {
        side = Bullet::Side::Enemy;
        shooterVelocity.Clear();
    }
    return Bullet::BulletParam(weapon->GetOwner(), target, side, pos, dir, shooterVelocity);
}

void DeleteVariableGroup() {}

Sonicteam::Gindows::Utility::VariableEditor::VariableGroup *GetVariableGroup() {
    return 0;
}

} // namespace Weapon
