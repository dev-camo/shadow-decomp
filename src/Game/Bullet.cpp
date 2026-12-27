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

/* The bullets' factories by the kind of the weapon (USA (GUPE8P) 0x8051D720..0x8051D840). */
const UnkFactory_8051DDC8 *lbl_8051D720[Weapon::Kind::Count] = {
    0,
    &g_bulletGunFactory0,
    &g_bulletGunFactory1,
    &g_bulletGunFactory2,
    &g_bulletGunFactory3,
    &g_bulletGunFactory4,
    0,
    &g_bulletGunFactory5,
    &g_bulletGunFactory6,
    &g_bulletGunFactory7,
    &lbl_8051DEB0,
    &g_bulletGunFactory8,
    &g_bulletCannonFactory0,
    &g_bulletCannonFactory1,
    &g_bulletCannonFactory2,
    &g_bulletCannonFactory3,
    &g_bulletCannonFactory4,
    &g_bulletCannonFactory5,
    &lbl_8051DD14,
    &lbl_8051DD28,
    &lbl_8051DD3C,
    &lbl_8051DD50,
    &lbl_8051DD64,
    &lbl_8051DD78,
    &lbl_8054DB70,
    &g_bulletLaserFactory0,
    &g_bulletLaserFactory1,
    &g_bulletLaserFactory2,
    &g_bulletGunFactory9,
    &g_bulletGunFactory10,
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
    &g_bulletGunFactory11,
    &g_bulletGunFactory12,
    &g_bulletSatelliteLaserFactory0,
    &g_bulletSatelliteLaserFactory1,
    &lbl_8054DB70,
    &lbl_8054DB70,
    &g_bulletLaserFactory3,
    &g_bulletLaserFactory4,
    &g_bulletCannonFactory6,
    &g_bulletCannonFactory7,
    &g_bulletGunFactory13,
    0,
    0,
    0,
    0,
};

Weapon::Bullet::BulletParam::BulletParam(const boost::weak_ptr<CharInfo> &owner, Side::Id side,
                                         const Vector3 &position, const Vector3 &direction)
    : m_owner(owner), m_target(), m_position(position), m_direction(direction), m_side(side) {
    boost::shared_ptr<CharInfo> locked = m_owner.lock();
    if (locked.get() != 0) {
        m_shooterVelocity = locked->m_velocity;
    } else {
        m_shooterVelocity.Clear();
    }
}

Weapon::Bullet::BulletParam::BulletParam(const boost::weak_ptr<CharInfo> &owner,
                                         const boost::shared_ptr<Weapon::LockonTarget> &target,
                                         Side::Id side, const Matrix34 *matrix,
                                         const Vector3 *shooterVelocity)
    : m_owner(owner), m_target(target), m_shooterVelocity(*shooterVelocity), m_side(side) {
    m_position = GetTranslation(matrix);
    m_direction = matrix->TransformDirection(Vector3(0.0f, 0.0f, -1.0f));
}

extern "C" {

void fn_80051CC8(Weapon::Kind::Id kind) {
    const UnkFactory_8051DDC8 *entry = lbl_8051D720[kind];
    if (entry != 0 && entry->field_0x0 != 0) {
        entry->field_0x0();
    }
}

void fn_80051C80(Weapon::Kind::Id kind) {
    const UnkFactory_8051DDC8 *entry = lbl_8051D720[kind];
    if (entry != 0 && entry->field_0x4 != 0) {
        entry->field_0x4();
    }
}

void fn_80051C34(Weapon::Kind::Id kind, const Weapon::Bullet::BulletParam &params) {
    const UnkFactory_8051DDC8 *entry = lbl_8051D720[kind];
    if (entry != 0 && entry->create != 0) {
        entry->create(&params);
    }
}
}

Weapon::Bullet::BulletHit::BulletHit(bool isHit)
    : m_position(g_zeroVector), m_normal(g_zeroVector), m_movement(g_zeroVector), m_charInfo(),
      m_rangeAttr(0), m_rangeKind(0), m_isHit(isHit), m_isSurface(false) {
    //! @bug The original leaves this word unset. Homing::Update copies it even on a miss.
#ifndef SHADOW_MATCHING
    m_attackResult = 0;
#endif
}

extern "C" {

Weapon::Bullet::BulletHit fn_80051AF0(Weapon::Kind::Id kind,
                                      const Weapon::Bullet::BulletParam &params, float arg) {
    const UnkFactory_8051DDC8 *entry = lbl_8051D720[kind];
    if (entry != 0 && entry->field_0xC != 0) {
        return entry->field_0xC(params, arg);
    }
    return Weapon::Bullet::BulletHit(false);
}

float fn_80051AC8(Weapon::Kind::Id kind) {
    const UnkFactory_8051DDC8 *entry = lbl_8051D720[kind];
    if (entry != 0) {
        return entry->field_0x10;
    }
    return 0.0f;
}
}
