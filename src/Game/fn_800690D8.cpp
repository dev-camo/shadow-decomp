/* Bullet-parameter constructors for UnkParams_80051D10 and weapon shot parameter builders
 * (fn_800690D8-fn_80069540). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/CharInfo.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/WeaponBase.h"

UnkParams_80051D10 fn_80069540(const Weapon::WeaponBase *weapon, Fn8040Matrix34 *matrix) {
    Fn8040Vector3 pos(fn_8040FB08(matrix));
    Fn8040Vector3 dir(fn_8040B618(*matrix, Fn8040Vector3(0.0f, 0.0f, 1.0f)));
    boost::shared_ptr<CharInfo> owner(weapon->GetOwner().lock());
    int side;
    if (owner.get() != 0 && owner->field_0x5C == 1) {
        side = 0;
    } else {
        side = 1;
    }
    return UnkParams_80051D10(weapon->GetOwner(), side, pos, dir);
}

UnkParams_80051D10 fn_80069424(const Weapon::WeaponBase *weapon, Fn8040Matrix34 *matrix,
                               const Fn8040Vector3 &arg) {
    Fn8040Vector3 pos(fn_8040FB08(matrix));
    Fn8040Vector3 dir(fn_8040B618(*matrix, Fn8040Vector3(0.0f, 0.0f, 1.0f)));
    boost::shared_ptr<CharInfo> owner(weapon->GetOwner().lock());
    int side;
    if (owner.get() != 0 && owner->field_0x5C == 1) {
        side = 0;
    } else {
        side = 1;
    }
    return UnkParams_80051D10(weapon->GetOwner(), side, pos, dir, arg);
}

UnkParams_80051D10::UnkParams_80051D10(const boost::weak_ptr<CharInfo> &owner, int arg2,
                                       const Fn8040Vector3 &position,
                                       const Fn8040Vector3 &direction, const Fn8040Vector3 &arg4)
    : m_owner(owner), m_target(), field_0x10(position), field_0x1C(direction), field_0x28(arg4),
      field_0x34(arg2) {
    fn_80051EB4(field_0x38);
}

UnkParams_80051D10 fn_80069298(const Weapon::WeaponBase *weapon, Fn8040Matrix34 *matrix,
                               const Fn8040Vector3 &arg, const Fn8040Vector3 &target) {
    Fn8040Vector3 pos(fn_8040FB08(matrix));
    Fn8040Vector3 dir(fn_8040CEE8(target - pos));
    boost::shared_ptr<CharInfo> owner(weapon->GetOwner().lock());
    int side;
    if (owner.get() != 0 && owner->field_0x5C == 1) {
        side = 0;
    } else {
        side = 1;
    }
    return UnkParams_80051D10(weapon->GetOwner(), side, pos, dir, arg);
}

UnkParams_80051D10::UnkParams_80051D10(const boost::weak_ptr<CharInfo> &owner,
                                       const boost::shared_ptr<Weapon::LockonTarget> &target,
                                       int arg2, const Fn8040Vector3 &position,
                                       const Fn8040Vector3 &direction, const Fn8040Vector3 &arg4)
    : m_owner(owner), m_target(target), field_0x10(position), field_0x1C(direction),
      field_0x28(arg4), field_0x34(arg2) {
    fn_80051EB4(field_0x38);
}

UnkParams_80051D10 fn_800690E4(const Weapon::WeaponBase *weapon, Fn8040Matrix34 *matrix,
                               const boost::shared_ptr<Weapon::LockonTarget> &target) {
    Fn8040Vector3 velocity;
    Fn8040Vector3 pos(fn_8040FB08(matrix));
    Fn8040Vector3 dir(fn_8040B618(*matrix, Fn8040Vector3(0.0f, 0.0f, 1.0f)));
    boost::shared_ptr<CharInfo> owner(weapon->GetOwner().lock());
    int side;
    if (owner.get() != 0 && owner->field_0x5C == 1) {
        side = 0;
        velocity = owner->field_0x18;
    } else {
        side = 1;
        fn_8040CE60(&velocity);
    }
    return UnkParams_80051D10(weapon->GetOwner(), target, side, pos, dir, velocity);
}

void fn_800690E0(void) {}

int fn_800690D8(void) {
    return 0;
}
