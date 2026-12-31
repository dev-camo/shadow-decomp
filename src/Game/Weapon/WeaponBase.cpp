/* Weapon::WeaponBase (class name from RTTI): base class of character-carried weapons. File name
 * inferred from the class. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Weapon/WeaponBase.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/Weapon.h"

namespace Weapon {

WeaponBase::WeaponBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind, int type)
    : m_owner(owner), m_kind(kind), m_type(type), m_model(0) {}

WeaponBase::~WeaponBase() {}

void WeaponBase::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    m_position = *position;
    m_rotation = *rotation;
}

void WeaponBase::GetTransform(Vector3 *position, Angle3 *rotation) const {
    if (position) {
        *position = m_position;
    }
    if (rotation) {
        *rotation = m_rotation;
    }
}

void WeaponBase::Show() {
    if (m_model) {
        m_model->Show();
    }
}

void WeaponBase::Hide() {
    if (m_model) {
        m_model->Hide();
    }
}

float WeaponBase::GetRange() {
    return Bullet::GetRange(m_kind);
}

Vector3 WeaponBase::GetGripOffset() {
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
