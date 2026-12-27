/* The table of the bullets and the functions that create bullets from it, BulletHit's constructor
 * and two of BulletParam's. File name inferred from the alphabetical link order of the North
 * American Xbox release (see Game/Weapon.cpp), where the files of the bullets follow those of the
 * weapons and this one comes first (0x2746F0). Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/CharInfo.h"
/* Nothing here uses TargetManageTask.h. The file's .sbss is the instance pointer of its manager
 * class (USA (GUPE8P) 0x805EE200), so the original file includes the class (see
 * Game/Singleton.h). */
#include "Game/TargetManageTask.h"
#include "Game/Bullet.h"
#include "Game/BulletHit.h"
#include "Game/fn_8040_vector_types.h"

namespace Weapon {
namespace Bullet {

static const Description *s_bulletTable[Kind::Count] = {
    0,
    &g_handGunBulletDescription,
    &g_subMachineGunBulletDescription,
    &g_autoRifleBulletDescription,
    &g_antiAircraftRifleBulletDescription,
    &g_vulcanBulletDescription,
    0,
    &g_eggGunBulletDescription,
    &g_lightShotBulletDescription,
    &g_flashShotBulletDescription,
    &g_ringShotBulletDescription,
    &g_heavyShotBulletDescription,
    &g_grenadeBulletDescription,
    &g_bazookaBulletDescription,
    &g_tankCannonBulletDescription,
    &g_blackBarrelBulletDescription,
    &g_bigBarrelBulletDescription,
    &g_eggBazookaBulletDescription,
    &g_antiTankMissileBulletDescription,
    &g_rocketLauncher4BulletDescription,
    &g_rocketLauncher8BulletDescription,
    &g_wormShooterBulletDescription,
    &g_wideWormShooterBulletDescription,
    &g_bigWormShooterBulletDescription,
    &g_vacuumBulletDescription,
    &g_laserRifleBulletDescription,
    &g_splitterBulletDescription,
    &g_reflectorBulletDescription,
    &g_gunBatteryBulletDescription,
    &g_bkBatteryBulletDescription,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    0,
    &g_katana01BulletDescription,
    &g_katana02BulletDescription,
    &g_satelliteLaser01BulletDescription,
    &g_satelliteLaser02BulletDescription,
    &g_vacuumBulletDescription,
    &g_vacuumBulletDescription,
    &g_omochaoGun01BulletDescription,
    &g_omochaoGun02BulletDescription,
    &g_healCannon01BulletDescription,
    &g_healCannon02BulletDescription,
    &g_shadowRifleBulletDescription,
    0,
    0,
    0,
    0,
};

BulletParam::BulletParam(const boost::weak_ptr<CharInfo> &owner, Side::Id side,
                         const Vector3 &position, const Vector3 &direction)
    : m_owner(owner), m_target(), m_position(position), m_direction(direction), m_side(side) {
    boost::shared_ptr<CharInfo> locked = m_owner.lock();
    if (locked.get() != 0) {
        m_shooterVelocity = locked->m_velocity;
    } else {
        m_shooterVelocity.Clear();
    }
}

BulletParam::BulletParam(const boost::weak_ptr<CharInfo> &owner,
                         const boost::shared_ptr<LockonTarget> &target, Side::Id side,
                         const Matrix34 *matrix, const Vector3 *shooterVelocity)
    : m_owner(owner), m_target(target), m_shooterVelocity(*shooterVelocity), m_side(side) {
    m_position = GetTranslation(matrix);
    m_direction = matrix->TransformDirection(Vector3(0.0f, 0.0f, -1.0f));
}

void Initialize(Kind::Id kind) {
    const Description *description = s_bulletTable[kind];
    if (description != 0 && description->initialize != 0) {
        description->initialize();
    }
}

void Finalize(Kind::Id kind) {
    const Description *description = s_bulletTable[kind];
    if (description != 0 && description->finalize != 0) {
        description->finalize();
    }
}

void Create(Kind::Id kind, const BulletParam &params) {
    const Description *description = s_bulletTable[kind];
    if (description != 0 && description->create != 0) {
        description->create(params);
    }
}

BulletHit::BulletHit(bool isHit)
    : m_position(g_zeroVector), m_normal(g_zeroVector), m_movement(g_zeroVector), m_charInfo(),
      m_rangeAttr(0), m_rangeKind(0), m_isHit(isHit), m_isSurface(false) {
    //! @bug The original leaves this word unset. Homing::Update copies it even on a miss.
#ifndef SHADOW_MATCHING
    m_attackResult = 0;
#endif
}

BulletHit EstimateHit(Kind::Id kind, const BulletParam &params, float time) {
    const Description *description = s_bulletTable[kind];
    if (description != 0 && description->estimateHit != 0) {
        return description->estimateHit(params, time);
    }
    return BulletHit(false);
}

float GetRange(Kind::Id kind) {
    const Description *description = s_bulletTable[kind];
    if (description != 0) {
        return description->range;
    }
    return 0.0f;
}

} // namespace Bullet
} // namespace Weapon
