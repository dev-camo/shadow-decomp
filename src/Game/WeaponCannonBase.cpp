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
        field_0x1C = new WeaponModel(owner, desc);
    } else {
        field_0x1C = 0;
    }
}

WeaponCannonBase::~WeaponCannonBase() {
    if (field_0x1C != 0) {
        delete field_0x1C;
    }
}

void WeaponCannonBase::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponBase::fn_8005CFF0(position, rotation);
    if (field_0x1C != 0) {
        field_0x1C->SetTransform(position, rotation);
    }
}

void WeaponCannonBase::Update(float dt) {
    field_0x38 = 0;
    if (field_0x1C != 0) {
        field_0x1C->Update(dt);
    }
}

/* Requires a live field_0x1C model with usable frame-0 storage (WeaponModel::GetFrameMatrix is
 * called unchecked). */
float WeaponCannonBase::fn_8005E07C() {
    Bullet::Create(m_kind, MakeBulletParam(this, field_0x1C->GetFrameMatrix(0)));
    PlayShotEffects();
    field_0x38 += 1;
    return 0.5f;
}

/* Requires a live field_0x1C model with usable frame-0 storage (WeaponModel::GetFrameMatrix is
 * called unchecked). */
Bullet::BulletHit WeaponCannonBase::fn_8005E014() {
    return Bullet::EstimateHit(m_kind, MakeBulletParam(this, field_0x1C->GetFrameMatrix(0)), 2.0f);
}

} // namespace Weapon
