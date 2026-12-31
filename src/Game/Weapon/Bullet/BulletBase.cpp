/* Weapon::Bullet::BulletBase and Weapon::Bullet::BulletPosition
 * (USA (GUPE8P) 0x80052240..0x800524C4).
 * File name inferred from Weapon::Bullet::BulletBase (RTTI). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/Weapon/Bullet/BulletBase.h"
#include "Game/Weapon/Bullet/BulletManagerTask.h"
#include "Game/Common/CullingGroup.h"

namespace Weapon {
namespace Bullet {

BulletBase::BulletBase(const BulletBase &other) {
    BulletManagerSingleton::Instance()->Add(this);
    m_motion = other.m_motion;
    m_side = other.m_side;
    m_cullingGroup = other.m_cullingGroup;
    m_owner = other.m_owner;
    m_distance = 0.0f;
}

BulletBase::BulletBase(const BulletParam &params) : m_side(params.m_side), m_owner(params.m_owner) {
    BulletManagerSingleton::Instance()->Add(this);
    m_cullingGroup =
        (m_side == Side::Player) ? CULLING_GROUP_PLAYER_ATTACK : CULLING_GROUP_ENEMY_ATTACK;
    m_distance = 0.0f;
}

BulletBase::~BulletBase() {
    BulletManagerSingleton::Instance()->Remove(this);
}

} // namespace Bullet
} // namespace Weapon
