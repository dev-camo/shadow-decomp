/* Weapon::WeaponCannonBase (class name from RTTI, with Weapon::WeaponBase as its only base):
 * abstract base class of cannon weapons. File name inferred from the class. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/WeaponCannonBase.h"
#include "Game/UnkParams_80051D10.h"
#include "Game/UnkResult_80051B58.h"
#include "Game/WeaponModel.h"

namespace Weapon {

WeaponCannonBase::WeaponCannonBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind,
                                   const UnkWeaponModelDesc_8006465C *desc)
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
        field_0x1C->fn_800632E8(position, rotation);
    }
}

void WeaponCannonBase::Update(float dt) {
    field_0x38 = 0;
    if (field_0x1C != 0) {
        field_0x1C->fn_800632A0(dt);
    }
}

/* Requires a live field_0x1C model with usable frame-0 storage (WeaponModel::GetFrameMatrix is
 * called unchecked). */
float WeaponCannonBase::fn_8005E07C() {
    fn_80051C34(m_kind, fn_80069540(this, field_0x1C->GetFrameMatrix(0)));
    PlayShotEffects();
    field_0x38 += 1;
    return 0.5f;
}

/* Requires a live field_0x1C model with usable frame-0 storage (WeaponModel::GetFrameMatrix is
 * called unchecked). */
UnkResult_80051B58 WeaponCannonBase::fn_8005E014() {
    return fn_80051AF0(m_kind, fn_80069540(this, field_0x1C->GetFrameMatrix(0)), 2.0f);
}

} // namespace Weapon
