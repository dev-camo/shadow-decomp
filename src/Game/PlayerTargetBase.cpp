#include "Game/PlayerTargetBase.h"

#include "Game/AngleConversion.h"
#include "Game/MinMax.h"
#include "Game/Player.h"
#include "Game/PlayerBase.h"
#include "Game/TVehicleBase.h"
#include "Game/Target.h"
#include "Game/TargetManageTask.h"
#include "Game/UnkStartupFloat_800E2570.h"
#include <cmath>

/* Matching workaround: UnkStartupFloat_800E2570 stands in for the unknown runtime initializer
 * that places s_homingRange (150.0f) in .sbss and initializes it in __sinit_PlayerTargetBase_cpp.
 * Revisit if the original wrapper type is recovered. */
static float s_homingRange = UnkStartupFloat_800E2570(150.0f).value;
static const float s_maxLeanAngle = DegreesToRadians(40.0f);
static const float s_leanRate = DegreesToRadians(200.0f);
static float s_one = 1.0f;

namespace Player {

PlayerTargetBase::PlayerTargetBase(const boost::shared_ptr<PlayerBase> &owner) : m_owner(owner) {
    m_target = fn_801E7128(m_owner, 0x80000);
    field_0x14 = 0.0f;
}

PlayerTargetBase::~PlayerTargetBase() {}

void PlayerTargetBase::UnkSlot1() {
    if (m_target != 0) {
        if (!fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x45)) {
            Fn8040Vector3 pos;
            if (fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x10)) {
                boost::shared_ptr<Vehicle::TVehicleBase> vehicle(m_owner->field_0x258.lock());
                vehicle->GetPosition(&pos, 0);
            } else {
                pos = m_owner->m_position;
            }
            fn_800CCE38(m_target.get(), pos);
        }
        if (fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x27) ||
            fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x44)) {
            m_target->ClearFlags(1);
        } else {
            m_target->SetFlags(1);
        }
    }

    float targetAngle = 0.0f;
    if (fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x42) &&
        fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x1B)) {
        float speed = fn_8040CF50(m_owner->field_0xB8);
        targetAngle = s_maxLeanAngle * Min(speed, s_one);
        switch (fn_80093C60(m_owner, &m_owner->field_0xB8)) {
        case 1:
            targetAngle = -targetAngle;
            break;
        case 2:
            break;
        }
    }

    float step = s_leanRate * (*m_owner->field_0x60);
    field_0x14 = Clamp(targetAngle, field_0x14 - step, field_0x14 + step);
}

bool PlayerTargetBase::UnkSlot2() {
    return false;
}

bool PlayerTargetBase::UnkSlot3() {
    return false;
}

void PlayerTargetBase::UnkSlot4(const Fn8040Vector3 &arg0, float arg1) {
    (void)arg0;
    (void)arg1;
}

Fn8040Vector3 PlayerTargetBase::UnkSlot5() {
    return lbl_805E07A0;
}

Fn8040Vector3 PlayerTargetBase::UnkSlot6() {
    return lbl_805E07A0;
}

boost::weak_ptr<Target> PlayerTargetBase::UnkSlot7() {
    return boost::weak_ptr<Target>();
}

boost::weak_ptr<Target> PlayerTargetBase::UnkSlot8() {
    return boost::weak_ptr<Target>();
}

Fn8040Vector3 PlayerTargetBase::UnkSlot9(const Fn8040Vector3 &vector) {
    return fn_80079628(m_owner.get(), vector);
}

float PlayerTargetBase::fn_80206AD4() {
    return field_0x14;
}

boost::weak_ptr<Target> PlayerTargetBase::fn_80206814(const Fn8040Vector3 &direction) {
    boost::shared_ptr<TargetSearchList> list;
    list.reset(UnkTargetManagerSingleton_80060058::Instance()->CreateSearchList());
    list->KeepFlags(0x400);
    list->ExcludeTarget(m_target);
    if (!fn_8006CD78(m_owner->field_0xA8.field_0x0, 0x25)) {
        list->KeepInCone(m_owner->m_position, fn_80016284(fn_80079698(m_owner.get())), 0.0f);
    }

    if (fn_8040CF2C(direction) > 0.09f) {
        list->KeepInCone(m_owner->m_position, fn_8040CEE8(direction), 0.0f);
        list->KeepInRange(m_owner->m_position, s_homingRange);
        list->KeepFacing(m_owner->m_position);
        boost::weak_ptr<Target> fallback(list->FindNearest(m_owner->m_position));
        float cos45 = std::cos(DegreesToRadians(45.0f));
        list->KeepInCone(m_owner->m_position, fn_8040CEE8(direction), cos45);
        boost::weak_ptr<Target> result(list->FindNearest(m_owner->m_position));
        if (result.expired()) {
            result = fallback;
        }
        return result;
    } else {
        float cos90 = std::cos(DegreesToRadians(90.0f));
        list->KeepInCone(m_owner->m_position, fn_800796DC(m_owner.get()), cos90);
        list->KeepInRange(m_owner->m_position, s_homingRange);
        list->KeepFacing(m_owner->m_position);
        boost::weak_ptr<Target> result(list->FindNearest(m_owner->m_position));
        return result;
    }
}

boost::weak_ptr<Target> PlayerTargetBase::fn_802065D8(const Fn8040Vector3 &position,
                                                      const Fn8040Vector3 &direction, u32 mask,
                                                      float coneLimit) {
    boost::shared_ptr<TargetSearchList> list;
    list.reset(UnkTargetManagerSingleton_80060058::Instance()->CreateSearchList());
    list->KeepFlags(mask);
    list->ExcludeTarget(m_target);
    list->KeepInCone(position, direction, coneLimit);
    list->KeepFacing(m_owner->m_position);
    boost::weak_ptr<Target> result(list->FindNearest(position));
    return result;
}

boost::weak_ptr<Target> PlayerTargetBase::fn_80206574() {
    return m_target;
}

} // namespace Player
