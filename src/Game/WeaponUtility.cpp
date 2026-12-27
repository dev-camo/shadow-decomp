/* Bullet-parameter constructors for UnkParams_80051D10 and weapon shot parameter builders
 * (fn_800690D8-fn_80069540). File name inferred from the alphabetical link order of the North
 * American Xbox release (see Game/Weapon.cpp), where the file stands between WeaponTorch.cpp and
 * WeaponVacuumBase.cpp (0x2722F0), and from the namespace GadgetUtility of the RTTI strings.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/CharInfo.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/WeaponBase.h"

UnkParams_80051D10 fn_80069540(const Weapon::WeaponBase *weapon, Matrix34 *matrix) {
    Vector3 pos(GetTranslation(matrix));
    Vector3 dir(matrix->TransformDirection(Vector3(0.0f, 0.0f, 1.0f)));
    boost::shared_ptr<CharInfo> owner(weapon->GetOwner().lock());
    int side;
    if (owner.get() != 0 && owner->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        side = 0;
    } else {
        side = 1;
    }
    return UnkParams_80051D10(weapon->GetOwner(), side, pos, dir);
}

UnkParams_80051D10 fn_80069424(const Weapon::WeaponBase *weapon, Matrix34 *matrix,
                               const Vector3 &arg) {
    Vector3 pos(GetTranslation(matrix));
    Vector3 dir(matrix->TransformDirection(Vector3(0.0f, 0.0f, 1.0f)));
    boost::shared_ptr<CharInfo> owner(weapon->GetOwner().lock());
    int side;
    if (owner.get() != 0 && owner->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        side = 0;
    } else {
        side = 1;
    }
    return UnkParams_80051D10(weapon->GetOwner(), side, pos, dir, arg);
}

UnkParams_80051D10::UnkParams_80051D10(const boost::weak_ptr<CharInfo> &owner, int arg2,
                                       const Vector3 &position, const Vector3 &direction,
                                       const Vector3 &arg4)
    : m_owner(owner), m_target(), field_0x10(position), field_0x1C(direction), field_0x28(arg4),
      field_0x34(arg2) {}

UnkParams_80051D10 fn_80069298(const Weapon::WeaponBase *weapon, Matrix34 *matrix,
                               const Vector3 &arg, const Vector3 &target) {
    Vector3 pos(GetTranslation(matrix));
    Vector3 dir((target - pos).Normalized());
    boost::shared_ptr<CharInfo> owner(weapon->GetOwner().lock());
    int side;
    if (owner.get() != 0 && owner->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        side = 0;
    } else {
        side = 1;
    }
    return UnkParams_80051D10(weapon->GetOwner(), side, pos, dir, arg);
}

UnkParams_80051D10::UnkParams_80051D10(const boost::weak_ptr<CharInfo> &owner,
                                       const boost::shared_ptr<Weapon::LockonTarget> &target,
                                       int arg2, const Vector3 &position, const Vector3 &direction,
                                       const Vector3 &arg4)
    : m_owner(owner), m_target(target), field_0x10(position), field_0x1C(direction),
      field_0x28(arg4), field_0x34(arg2) {}

UnkParams_80051D10 fn_800690E4(const Weapon::WeaponBase *weapon, Matrix34 *matrix,
                               const boost::shared_ptr<Weapon::LockonTarget> &target) {
    Vector3 velocity;
    Vector3 pos(GetTranslation(matrix));
    Vector3 dir(matrix->TransformDirection(Vector3(0.0f, 0.0f, 1.0f)));
    boost::shared_ptr<CharInfo> owner(weapon->GetOwner().lock());
    int side;
    if (owner.get() != 0 && owner->GetCategory() == CharInfo::CATEGORY_PLAYER) {
        side = 0;
        velocity = owner->m_velocity;
    } else {
        side = 1;
        velocity.Clear();
    }
    return UnkParams_80051D10(weapon->GetOwner(), target, side, pos, dir, velocity);
}

void fn_800690E0(void) {}

int fn_800690D8(void) {
    return 0;
}
