/* Weapon::Bullet::BulletBase and Weapon::Bullet::BulletPosition
 * (USA (GUPE8P) 0x80052240..0x800524C4).
 * File name inferred from Weapon::Bullet::BulletBase (RTTI). Definitions are in reverse address
 * order (deferred inlining emits functions last-defined first). */
#include "Game/BulletBase.h"
#include "Game/BulletManagerTask.h"

namespace Weapon {
namespace Bullet {

BulletBase::BulletBase(const BulletBase &other) {
    fn_80058B80(UnkManagerSingleton_800522A8::Instance(), this);
    m_motion = other.m_motion;
    field_0x28 = other.field_0x28;
    field_0x34 = other.field_0x34;
    m_owner = other.m_owner;
    m_distance = 0.0f;
}

} // namespace Bullet
} // namespace Weapon

Weapon::Bullet::BulletPosition::BulletPosition() {
    rotation.x = 0.0f;
    rotation.y = 0.0f;
    rotation.z = 0.0f;
}

namespace Weapon {
namespace Bullet {

BulletBase::BulletBase(const UnkParams_80051D10 &params)
    : field_0x28(params.field_0x34), m_owner(params.m_owner) {
    fn_80058B80(UnkManagerSingleton_800522A8::Instance(), this);
    field_0x34 = (field_0x28 == 0) ? 3 : 6;
    m_distance = 0.0f;
}

BulletBase::~BulletBase() {
    fn_80058B5C(UnkManagerSingleton_800522A8::Instance(), this);
}

} // namespace Bullet
} // namespace Weapon
