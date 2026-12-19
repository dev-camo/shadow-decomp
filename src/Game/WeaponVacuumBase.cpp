/* WeaponVacuumBase.cpp (file name inferred from the class Weapon::WeaponVacuumBase, whose methods
 * are the only code of the unit): the methods of the base class of the vacuum weapons. Method
 * names keep their placeholders. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/WeaponVacuumBase.h"
#include "Game/CharInfo.h"
#include "Game/Target.h"
#include "Game/TargetManageTask.h"
#include "Game/UnkWeaponModel_800631FC.h"
#include "Game/VacuumObject.h"
#include "Game/fn_8005AE20.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

/* The distance ahead of the weapon's model at which fn_80239A34 places the target of the object it
 * pulls in (name inferred). Initialised at startup through fn_8005AE20, which gives 300. */
static float s_pullDistance = fn_8005AE20(30.0f);

namespace Weapon {

/* fn_8005CFF0, Update, fn_80239A34 and fn_80239604 use the model at field_0x1C without a null
 * test: the subclass must have created it (WeaponBase's constructor clears it). */

WeaponVacuumBase::WeaponVacuumBase(const boost::weak_ptr<CharInfo> &owner, int weaponType)
    : WeaponBase(owner, weaponType, 4) {
    field_0x38.Clear();
    field_0x3C = 0;
    field_0x48 = 0;
    field_0x4C = 0;
    field_0x50 = 0;
    field_0x54 = 0;
}

void WeaponVacuumBase::fn_8005CFF0(const Fn8040Vector3 *position, const UnkRotation3 *rotation) {
    WeaponBase::fn_8005CFF0(position, rotation);
    fn_800632E8(field_0x1C, position, rotation);
}

void WeaponVacuumBase::Update(float dt) {
    fn_800632A0(field_0x1C, dt);
    field_0x48 = field_0x4C;
    field_0x4C = 0;
    field_0x50 = field_0x54;
    field_0x54 = 0;
}

void WeaponVacuumBase::fn_80239E94(int delta) {
    field_0x3C += delta;
}

int WeaponVacuumBase::fn_80239E8C() {
    return field_0x3C;
}

bool WeaponVacuumBase::fn_80239E5C() {
    return !field_0x40.expired();
}

bool WeaponVacuumBase::fn_80239DD4() {
    if (field_0x40.expired()) {
        return false;
    }

    boost::shared_ptr<VacuumObject> object = field_0x40.lock();
    return object->fn_802380B8()->Test(0);
}

int WeaponVacuumBase::fn_80239DCC() {
    return field_0x48;
}

void WeaponVacuumBase::fn_80239D8C(bool set) {
    if (set) {
        field_0x38.Set(2);
    } else {
        field_0x38.Reset(2);
    }
}

void WeaponVacuumBase::fn_80239CEC() {
    field_0x38.Set(0);

    boost::shared_ptr<CharInfo> owner = GetOwner().lock();
    if (owner && owner->field_0x5C != 1) {
        field_0x38.Set(1);
    }
}

void WeaponVacuumBase::fn_80239CAC() {
    field_0x38.Reset(0);
    field_0x38.Reset(1);
}

void WeaponVacuumBase::fn_80239C9C(int arg) {
    field_0x4C += arg;
}

void WeaponVacuumBase::fn_80239C8C(int arg) {
    field_0x54 += arg;
}

void WeaponVacuumBase::fn_80239C28(const boost::weak_ptr<VacuumObject> &object) {
    field_0x40 = object;
}

void WeaponVacuumBase::fn_80239A34(const Fn8040Vector3 *position) {
    if (!field_0x40.expired()) {
        boost::shared_ptr<VacuumObject> object = field_0x40.lock();
        Fn8040Matrix34 matrix(*fn_80063234(field_0x1C, 0));
        Fn8040Vector3 target = fn_8040B618(matrix, Fn8040Vector3(0.0f, 0.0f, s_pullDistance));

        fn_8040CFF8(&target, position);
        object->fn_80238184(&target);
    }
}

boost::weak_ptr<Target> WeaponVacuumBase::fn_80239604(float radius) {
    Fn8040Matrix34 *matrix = fn_80063234(field_0x1C, 0);
    Fn8040Vector3 position = fn_8040FB08(matrix);
    Fn8040Vector3 direction = fn_8040B618(*matrix, Fn8040Vector3(0.0f, 0.0f, 1.0f));

    /* Searches from one unit (fn_8005AE20) behind the model, along its z axis. */
    SubtractVector(&position, direction * fn_8005AE20(1.0f));

    boost::shared_ptr<TargetSearchList> searchList;
    searchList.reset(UnkTargetManagerSingleton_80060058::Instance()->CreateSearchList());
    /* The cone is 60 degrees wide on each side (cosine 0.5) while bit 1 of field_0x38 is set,
     * otherwise 30 degrees (cosine 0.866025). */
    if (field_0x38.Test(1)) {
        fn_801E8048(searchList.get(), 1);
        searchList->KeepInCone(position, direction, 0.5f);
    } else {
        searchList->KeepInCone(position, direction, 0.866025f);
    }
    searchList->KeepInRange(position, radius);
    searchList->KeepFlags(0x80);

    boost::shared_ptr<CharInfo> owner = GetOwner().lock();
    if (owner) {
        s32 team = owner->field_0x54;
        if (team != -1) {
            for (;;) {
                boost::weak_ptr<Target> target = searchList->FindNearest(position);
                if (!target.expired()) {
                    /* Skips the targets of the owner's own team (meaning of field_0x54 inferred). */
                    boost::shared_ptr<CharInfo> targetInfo = target.lock()->m_info.lock();
                    if (targetInfo && team == targetInfo->field_0x54) {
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
