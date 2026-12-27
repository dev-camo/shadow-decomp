/* WeaponVacuumBase.cpp (file name inferred from the class Weapon::WeaponVacuumBase, whose methods
 * are the only code of the unit): the methods of the base class of the vacuum weapons. Method and
 * member names (other than m_vacuumingObjectCount) are inferred from their bodies and callers.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/WeaponVacuumBase.h"
#include "Game/CharInfo.h"
#include "Game/MetersToUnits.h"
#include "Game/Target.h"
#include "Game/TargetManageTask.h"
#include "Game/WeaponModel.h"
#include "Game/VacuumObject.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* Forward launch speed (30 m/s) along the muzzle +Z axis in WeaponVacuumBase::Shoot (name
 * inferred). */
static const float s_shootSpeed = MetersToUnits(30.0f);

namespace Weapon {

/* fn_8005CFF0, Update, Shoot and FindVacuumTarget use the model at field_0x1C without a null test:
 * the subclass must have created it (WeaponBase's constructor clears it). */

WeaponVacuumBase::WeaponVacuumBase(const boost::weak_ptr<CharInfo> &owner, Kind::Id kind)
    : WeaponBase(owner, kind, Type::Vacuum) {
    m_flags.Clear();
    m_vacuumingObjectCount = 0;
    m_usedAmmo = 0;
    m_pendingUsedAmmo = 0;
    field_0x50 = 0;
    field_0x54 = 0;
}

void WeaponVacuumBase::fn_8005CFF0(const Vector3 *position, const UnkRotation3 *rotation) {
    WeaponBase::fn_8005CFF0(position, rotation);
    field_0x1C->fn_800632E8(position, rotation);
}

void WeaponVacuumBase::Update(float dt) {
    field_0x1C->fn_800632A0(dt);
    m_usedAmmo = m_pendingUsedAmmo;
    m_pendingUsedAmmo = 0;
    field_0x50 = field_0x54;
    field_0x54 = 0;
}

void WeaponVacuumBase::AddVacuumingObjectCount(int delta) {
    m_vacuumingObjectCount += delta;
}

int WeaponVacuumBase::GetVacuumingObjectCount() {
    return m_vacuumingObjectCount;
}

bool WeaponVacuumBase::HasHeldObject() {
    return !m_heldObject.expired();
}

bool WeaponVacuumBase::IsHeldObjectArrived() {
    if (m_heldObject.expired()) {
        return false;
    }

    boost::shared_ptr<VacuumObject> object = m_heldObject.lock();
    return object->GetFlags()->Test(0);
}

int WeaponVacuumBase::GetUsedAmmo() {
    return m_usedAmmo;
}

void WeaponVacuumBase::SetUnlimitedAmmo(bool set) {
    if (set) {
        m_flags.Set(2);
    } else {
        m_flags.Reset(2);
    }
}

void WeaponVacuumBase::StartVacuum() {
    m_flags.Set(0);

    boost::shared_ptr<CharInfo> owner = GetOwner().lock();
    if (owner && owner->GetCategory() != CharInfo::CATEGORY_PLAYER) {
        m_flags.Set(1);
    }
}

void WeaponVacuumBase::StopVacuum() {
    m_flags.Reset(0);
    m_flags.Reset(1);
}

void WeaponVacuumBase::OnStartVacuumObject(int count) {
    m_pendingUsedAmmo += count;
}

void WeaponVacuumBase::OnEndVacuumObject(int count) {
    field_0x54 += count;
}

void WeaponVacuumBase::SetHeldObject(const boost::weak_ptr<VacuumObject> &object) {
    m_heldObject = object;
}

void WeaponVacuumBase::Shoot(const Vector3 *velocity) {
    if (!m_heldObject.expired()) {
        boost::shared_ptr<VacuumObject> object = m_heldObject.lock();
        Matrix34 matrix(*field_0x1C->GetFrameMatrix(0));
        Vector3 launchVelocity = matrix.TransformDirection(Vector3(0.0f, 0.0f, s_shootSpeed));

        launchVelocity += *velocity;
        object->Shoot(&launchVelocity);
    }
}

boost::weak_ptr<Target> WeaponVacuumBase::FindVacuumTarget(float radius) {
    Matrix34 *matrix = field_0x1C->GetFrameMatrix(0);
    Vector3 position = GetTranslation(matrix);
    Vector3 direction = matrix->TransformDirection(Vector3(0.0f, 0.0f, 1.0f));

    /* Searches from one metre behind the model, along its z axis. */
    position -= direction * MetersToUnits(1.0f);

    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(UnkTargetManager_80060058::Instance()->CreateSearchList());
    /* The cone is 60 degrees wide on each side (cosine 0.5) while bit 1 of m_flags is set,
     * otherwise 30 degrees (cosine 0.866025). */
    if (m_flags.Test(1)) {
        searchList->KeepCategory(CharInfo::CATEGORY_PLAYER);
        searchList->KeepInCone(position, direction, 0.5f);
    } else {
        searchList->KeepInCone(position, direction, 0.866025f);
    }
    searchList->KeepInRange(position, radius);
    searchList->KeepFlags(Target::Status::Vacuum);

    boost::shared_ptr<CharInfo> owner = GetOwner().lock();
    if (owner) {
        int userID = owner->GetUserID();
        if (userID != -1) {
            for (;;) {
                boost::weak_ptr<Target> target = searchList->FindNearest(position);
                if (!target.expired()) {
                    /* Skips what belongs to the owner's own user. */
                    boost::shared_ptr<CharInfo> targetInfo = target.lock()->m_info.lock();
                    if (targetInfo && userID == targetInfo->GetUserID()) {
                        searchList->ExcludeTarget(target);
                    } else {
                        return target;
                    }
                } else {
                    return target;
                }
            }
        }
    }
    return searchList->FindNearest(position);
}

} // namespace Weapon
