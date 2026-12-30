/* BulletSatelliteLaser::SatelliteLaser (class described in Game/BulletSatelliteLaser.h) and the
 * bullet descriptions of its two weapon kinds. File name inferred from the namespace. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/BulletSatelliteLaser.h"
#include "Game/CommonBomb.h"
#include "Game/CommonEffectId.h"
#include "Game/LockonTarget.h"
#include "Game/MetersToUnits.h"
#include "Game/Target.h"
#include "Game/VibrationRequest.h"
#include "Game/AudioManager.h"
#include "Game/SoundId.h"
#include "Game/WeaponEffect.h"
#include "Game/TaskManager.h"
#include "boost/shared_ptr.hpp"

namespace BulletSatelliteLaser {

SatelliteLaser::SatelliteLaser(const Weapon::Bullet::BulletParam &params, int kind)
    : Task(TaskManager::Instance()->GetTaskRoot(TaskRoot::Gadget)) {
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

    m_position = target->GetClosestPoint(&owner->m_position);

    m_effect = Weapon::CreateEffect(COMMON_EFFECT_SPCL_BL_LASER, owner);
    if (!m_effect.expired()) {
        boost::shared_ptr<Effect::System::EffectElement> effect = m_effect.lock();

        effect->SetBasePosition(m_position);
    }

    AudioManager::Instance()->Play(SE_SY39_HUGELASER1, &m_position, 0, SE_OPTION_POSITION);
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
    int hitFlags = COMMON_BOMB_HIT_GADGET;

    switch (m_side) {
    case Weapon::Bullet::Side::Player:
        hitFlags |= COMMON_BOMB_HIT_ENEMY;
        break;
    default:
        hitFlags |= COMMON_BOMB_HIT_PLAYER;
        break;
    }

    CommonBombType type;
    float damage;

    switch (m_kind) {
    case KIND_01:
        type = COMMON_BOMB_SMALL;
        damage = 10.0f;
        break;
    /* The original tests KIND_01 and KIND_02 before the default, so both labels exist. */
    case KIND_02:
    default:
        type = COMMON_BOMB_NORMAL;
        damage = 18.0f;
        break;
    }

    CreateCommonBomb(m_owner, &m_position, type, hitFlags, damage);
    AudioManager::Instance()->Play(SE_SY40_HUGELASER2, &m_position, 0, SE_OPTION_POSITION);
    Vibration::Start(7, Vibration::PAD_ALL);
}

static void CreateSatelliteLaser01Bullet(const Weapon::Bullet::BulletParam &params) {
    new SatelliteLaser(params, SatelliteLaser::KIND_01);
}

static void CreateSatelliteLaser02Bullet(const Weapon::Bullet::BulletParam &params) {
    new SatelliteLaser(params, SatelliteLaser::KIND_02);
}

} // namespace BulletSatelliteLaser

const Weapon::Bullet::Description g_satelliteLaser01BulletDescription = {
    0, 0, BulletSatelliteLaser::CreateSatelliteLaser01Bullet, 0, MetersToUnits(30.0f),
};
const Weapon::Bullet::Description g_satelliteLaser02BulletDescription = {
    0, 0, BulletSatelliteLaser::CreateSatelliteLaser02Bullet, 0, MetersToUnits(30.0f),
};
