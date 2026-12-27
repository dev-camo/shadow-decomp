/* Weapon::WeaponBase (class name from RTTI): base class of character-carried weapons. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/WeaponBase.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/WeaponModel.h"
#include "Game/Weapon.h"

namespace Weapon {

WeaponBase::WeaponBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind, int type)
    : m_owner(owner), m_kind(kind), m_type(type), field_0x1C(0) {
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
        field_0x1C->fn_80063130();
    }
}

void WeaponBase::fn_8005CF38() {
    if (field_0x1C != 0) {
        field_0x1C->fn_80063154();
    }
}

float WeaponBase::fn_8005CF14() {
    return fn_80051AC8(m_kind);
}

Vector3 WeaponBase::fn_8005CEF8() {
    return Vector3(0.0f, -1.0f, -2.703125f);
}

float WeaponBase::GetShootReaction() {
    return Weapon::GetShootReaction(m_kind);
}

float WeaponBase::GetShootBrake() {
    return Weapon::GetShootBrake(m_kind);
}

void WeaponBase::Update(float dt) {}

} // namespace Weapon
