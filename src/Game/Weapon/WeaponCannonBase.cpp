/* Weapon::WeaponCannonBase (class name from RTTI, with Weapon::WeaponBase as its only base):
 * abstract base class of cannon weapons. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Weapon/WeaponCannonBase.h"
#include "Game/Weapon/Bullet/Bullet.h"
#include "Game/Weapon/Bullet/BulletHit.h"
#include "Game/Weapon/WeaponModel.h"
#include "Game/Weapon/WeaponUtility.h"

namespace Weapon {

WeaponCannonBase::WeaponCannonBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind,
                                   const WeaponModelDesc *desc)
    : WeaponBase(owner, kind, Type::Cannon) {
    if (desc) {
        m_model = new WeaponModel(owner, desc);
    } else {
        m_model = 0;
    }
}

WeaponCannonBase::~WeaponCannonBase() {
    if (m_model) {
        delete m_model;
    }
}

void WeaponCannonBase::SetTransform(const Vector3 *position, const Angle3 *rotation) {
    WeaponBase::SetTransform(position, rotation);
    if (m_model) {
        m_model->SetTransform(position, rotation);
    }
}

void WeaponCannonBase::Update(float dt) {
    m_firedCount = 0;
    if (m_model) {
        m_model->Update(dt);
    }
}

float WeaponCannonBase::Shoot() {
    Bullet::Create(m_kind, MakeBulletParam(this, m_model->GetFrameMatrix(0)));
    PlayShotEffects();
    m_firedCount += 1;
    return 0.5f;
}

Bullet::BulletHit WeaponCannonBase::EstimateHit() {
    return Bullet::EstimateHit(m_kind, MakeBulletParam(this, m_model->GetFrameMatrix(0)), 2.0f);
}

} // namespace Weapon
