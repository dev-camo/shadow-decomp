/* BulletSatelliteLaser::SatelliteLaser (class described in Game/BulletSatelliteLaser.h) and its two
 * bullet records. File name inferred from the namespace. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/BulletSatelliteLaser.h"
#include "Game/CommonBomb.h"
#include "Game/LockonTarget.h"
#include "Game/MetersToUnits.h"
#include "Game/Target.h"
#include "Game/fn_80169BB0.h"
#include "Game/AudioManager.h"
#include "Game/WeaponEffect.h"
#include "Game/TaskManager.h"
#include "boost/shared_ptr.hpp"

namespace BulletSatelliteLaser {

SatelliteLaser::SatelliteLaser(const Weapon::Bullet::BulletParam &params, int kind)
    : Task(TaskManager::Instance()->GetTaskRoot(11)) {
    m_name = "SatelliteLaser";
    m_owner = params.m_owner;
    m_side = params.m_side;
    m_kind = kind;
    m_timer = 1.0f;

    boost::shared_ptr<Target> target;

    if (params.m_target.get() != 0) {
        target = params.m_target->GetTarget().lock();
    }

    boost::shared_ptr<CharInfo> owner = m_owner.lock();

    if (owner.get() == 0 || target.get() == 0) {
        Finish();
        return;
    }

    m_position = target->fn_801E73EC(&owner->m_position);

    m_effect = Weapon::CreateEffect(0x28B, owner);
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();

        effect->SetBasePosition(m_position);
    }

    AudioManager::Instance()->Play(0xE027, &m_position, 0, SE_OPTION_POSITION);
}

SatelliteLaser::~SatelliteLaser() {}

void SatelliteLaser::Update(float dt) {
    m_timer -= dt;
    if (m_timer <= 0.0f) {
        Explode();
        Finish();
    }
}

void SatelliteLaser::Explode() {
    int mask = 4;

    switch (m_side) {
    case Weapon::Bullet::Side::Player:
        mask |= 2;
        break;
    default:
        mask |= 1;
        break;
    }

    int type;
    float value;

    switch (m_kind) {
    case 0:
        type = 0;
        value = 10.0f;
        break;
    /* The original tests 0 and 1 before the default, so both labels exist. */
    case 1:
    default:
        type = 1;
        value = 18.0f;
        break;
    }

    fn_801DD040(m_owner, &m_position, type, mask, value);
    AudioManager::Instance()->Play(0xE028, &m_position, 0, SE_OPTION_POSITION);
    fn_8034DF48(7, -2);
}

void SatelliteLaser::CreateKind0(const Weapon::Bullet::BulletParam *params) {
    new SatelliteLaser(*params, 0);
}

void SatelliteLaser::CreateKind1(const Weapon::Bullet::BulletParam *params) {
    new SatelliteLaser(*params, 1);
}

} // namespace BulletSatelliteLaser

/* The entries of Weapon::Kind::SatelliteLaser01 and SatelliteLaser02 in the table lbl_8051D720. */
UnkFactory_8051DDC8 g_bulletSatelliteLaserFactory0 = {
    0, 0, BulletSatelliteLaser::SatelliteLaser::CreateKind0, 0, MetersToUnits(30.0f),
};

UnkFactory_8051DDC8 g_bulletSatelliteLaserFactory1 = {
    0, 0, BulletSatelliteLaser::SatelliteLaser::CreateKind1, 0, MetersToUnits(30.0f),
};
