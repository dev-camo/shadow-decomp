/* Player::WeaponBase (class described in PlayerWeaponBase.h). File name inferred from the
 * namespace and class, as Player::Watch is in PlayerWatch.cpp. Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerWeaponBase.h"

namespace Player {

WeaponBase::WeaponBase(Task *parent, const boost::shared_ptr<PlayerBase> &owner)
    : Task(parent), m_owner(owner) {
    m_owner->m_weapon = this;
}

WeaponBase::~WeaponBase() {
    m_owner->m_weapon = 0;
}

} // namespace Player
