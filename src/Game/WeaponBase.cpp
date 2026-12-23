/* Weapon::WeaponBase (class name from RTTI): base class of character-carried weapons. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/WeaponBase.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/WeaponItem.h"

namespace Weapon {

WeaponBase::WeaponBase(const boost::weak_ptr<CharInfo> &owner, int arg1, int arg2)
    : m_owner(owner), field_0x14(static_cast<WeaponType>(arg1)), field_0x18(arg2), field_0x1C(0) {
    field_0x2C = 0.0f;
    field_0x30 = 0.0f;
    field_0x34 = 0.0f;
}

WeaponBase::~WeaponBase() {}

void WeaponBase::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    m_position = *position;
    field_0x2C = rotation->x;
    field_0x30 = rotation->y;
    field_0x34 = rotation->z;
}

void WeaponBase::fn_8005CF90(Vector3 *position, UnkRotation3 *rotation) const {
    if (position != 0) {
        *position = m_position;
    }
    if (rotation != 0) {
        rotation->x = field_0x2C;
        rotation->y = field_0x30;
        rotation->z = field_0x34;
    }
}

void WeaponBase::fn_8005CF64() {
    if (field_0x1C != 0) {
        fn_80063130(field_0x1C);
    }
}

void WeaponBase::fn_8005CF38() {
    if (field_0x1C != 0) {
        fn_80063154(field_0x1C);
    }
}

float WeaponBase::fn_8005CF14() {
    return fn_80051AC8(field_0x14);
}

Vector3 WeaponBase::fn_8005CEF8() {
    return Vector3(0.0f, -1.0f, -2.703125f);
}

float WeaponBase::fn_8005CED4() {
    return fn_8005B904(field_0x14);
}

float WeaponBase::fn_8005CEB0() {
    return fn_8005B8DC(field_0x14);
}

void WeaponBase::Update(float dt) {}

} // namespace Weapon
