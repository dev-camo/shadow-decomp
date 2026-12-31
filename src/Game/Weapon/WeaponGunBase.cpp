/* Weapon::WeaponGunBase (class name from RTTI, with Weapon::WeaponBase as its only base):
 * abstract base class of gun weapons. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Weapon/WeaponGunBase.h"

namespace Weapon {

WeaponGunBase::WeaponGunBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind)
    : WeaponBase(owner, kind, Type::Gun), m_firedCount(0) {}

WeaponGunBase::~WeaponGunBase() {}

void WeaponGunBase::Update(float dt) {
    (void)dt;
    m_firedCount = 0;
}

void WeaponGunBase::AddFiredCount(int count) {
    m_firedCount += count;
}

} // namespace Weapon
