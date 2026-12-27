/* Weapon::WeaponCannonBase (class name from RTTI, with Weapon::WeaponBase as its only base):
 * abstract base class of cannon weapons. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/WeaponCannonBase.h"
#include "Game/Bullet.h"
#include "Game/BulletHit.h"
#include "Game/WeaponModel.h"
#include "Game/WeaponUtility.h"

namespace Weapon {

WeaponCannonBase::WeaponCannonBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind,
                                   const WeaponModelDesc *desc)
    : WeaponBase(owner, kind, Type::Cannon) {
    if (desc != 0) {
        m_model = new WeaponModel(owner, desc);
    } else {
        m_model = 0;
    }
}

WeaponCannonBase::~WeaponCannonBase() {
    if (m_model != 0) {
        delete m_model;
    }
}

void WeaponCannonBase::SetTransform(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponBase::SetTransform(position, rotation);
    if (m_model != 0) {
        m_model->SetTransform(position, rotation);
    }
}

void WeaponCannonBase::Update(float dt) {
    field_0x38 = 0;
    if (m_model != 0) {
        m_model->Update(dt);
    }
}

float WeaponCannonBase::fn_8005E07C() {
    Bullet::Create(m_kind, MakeBulletParam(this, m_model->GetFrameMatrix(0)));
    PlayShotEffects();
    field_0x38 += 1;
    return 0.5f;
}

Bullet::BulletHit WeaponCannonBase::fn_8005E014() {
    return Bullet::EstimateHit(m_kind, MakeBulletParam(this, m_model->GetFrameMatrix(0)), 2.0f);
}

} // namespace Weapon
