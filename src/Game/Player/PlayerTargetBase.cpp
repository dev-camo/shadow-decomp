/* Player::PlayerTargetBase (class name from RTTI). File name inferred from the class. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Player/PlayerTargetBase.h"

#include "Game/Math/AngleConversion.h"
#include "Game/Math/MetersToUnits.h"
#include "Game/Math/MinMax.h"
#include "Game/Player/Player.h"
#include "Game/Player/PlayerBase.h"
#include "Game/Player/PlayerCalc.h"
#include "Game/Vehicle/TVehicleBase.h"
#include "Game/Common/Target.h"
#include "Game/Common/TargetManageTask.h"
#include <cmath>

/* The range of the search for homing targets (name inferred). */
static const float s_homingRange = MetersToUnits(15.0f);
static const float s_maxSideAngle = DegreesToRadians(40.0f);
static const float s_sideAngleRate = DegreesToRadians(200.0f);

namespace Player {

PlayerTargetBase::PlayerTargetBase(const boost::shared_ptr<PlayerBase> &owner) : m_owner(owner) {
    m_target = Target::Create(m_owner, Target::Status::GroupPlayer);
    m_sideAngle = 0.0f;
}

PlayerTargetBase::~PlayerTargetBase() {}

void PlayerTargetBase::Update() {
    if (m_target) {
        if (!m_owner->m_status.Test(PlayerStatus::KeepTargetPosition)) {
            Vector3 pos;
            if (m_owner->m_status.Test(PlayerStatus::Drive)) {
                boost::shared_ptr<Vehicle::TVehicleBase> vehicle(m_owner->m_vehicle.lock());
                vehicle->GetSeatTransform(&pos, 0);
            } else {
                pos = m_owner->m_position;
            }
            m_target->SetPosition(pos);
        }
        if (m_owner->m_status.Test(PlayerStatus::Hidden) ||
            m_owner->m_status.Test(PlayerStatus::NoTarget)) {
            m_target->ClearFlags(Target::Status::Enabled);
        } else {
            m_target->SetFlags(Target::Status::Enabled);
        }
    }

    float targetAngle = 0.0f;
    if (m_owner->m_status.Test(PlayerStatus::AimToSide) &&
        m_owner->m_status.Test(PlayerStatus::HasInput)) {
        float speed = m_owner->m_inputVector.Length();
        float clamped = Min(speed, 1.0f);
        targetAngle = s_maxSideAngle * clamped;
        //! @bug Input to the front or the back turns the aim to the left as well.
        switch (GetRelativeDirection(m_owner, m_owner->m_inputVector)) {
        case DIRECTION_RIGHT:
            targetAngle = -targetAngle;
            break;
        case DIRECTION_LEFT:
            break;
        }
    }

    float step = s_sideAngleRate * m_owner->GetFrameTime()->time;
    m_sideAngle = Clamp(targetAngle, m_sideAngle - step, m_sideAngle + step);
}

bool PlayerTargetBase::HasLookAtPosition() {
    return false;
}

bool PlayerTargetBase::HasWeaponTarget() {
    return false;
}

void PlayerTargetBase::SetLookAtPosition(const Vector3 &position, float duration) {
    (void)position;
    (void)duration;
}

Vector3 PlayerTargetBase::GetLookAtPosition() {
    return g_zeroVector;
}

Vector3 PlayerTargetBase::GetAimPosition() {
    return g_zeroVector;
}

boost::weak_ptr<Target> PlayerTargetBase::GetWeaponTarget() {
    return boost::weak_ptr<Target>();
}

boost::weak_ptr<Target> PlayerTargetBase::GetNearestTarget() {
    return boost::weak_ptr<Target>();
}

Vector3 PlayerTargetBase::TransformToWorld(const Vector3 &vector) {
    return m_owner->TransformDirection(vector);
}

float PlayerTargetBase::GetSideAngle() {
    return m_sideAngle;
}

boost::weak_ptr<Target> PlayerTargetBase::FindHomingTarget(const Vector3 &direction) {
    boost::shared_ptr<TargetSearchList> list;
    list.reset(TargetManager::Instance()->CreateSearchList());
    list->KeepFlags(Target::Status::Homing);
    list->ExcludeTarget(m_target);
    if (!m_owner->m_status.Test(PlayerStatus::SuperFlight)) {
        list->KeepInCone(m_owner->m_position, -m_owner->GetUp(), 0.0f);
    }

    if (direction.LengthSquared() > 0.09f) {
        list->KeepInCone(m_owner->m_position, direction.Normalized(), 0.0f);
        list->KeepInRange(m_owner->m_position, s_homingRange);
        list->KeepFacing(m_owner->m_position);
        boost::weak_ptr<Target> fallback(list->FindNearest(m_owner->m_position));
        float cos45 = std::cos(DegreesToRadians(45.0f));
        list->KeepInCone(m_owner->m_position, direction.Normalized(), cos45);
        boost::weak_ptr<Target> result(list->FindNearest(m_owner->m_position));
        if (result.expired()) {
            result = fallback;
        }
        return result;
    } else {
        float cos90 = std::cos(DegreesToRadians(90.0f));
        list->KeepInCone(m_owner->m_position, m_owner->GetForward(), cos90);
        list->KeepInRange(m_owner->m_position, s_homingRange);
        list->KeepFacing(m_owner->m_position);
        boost::weak_ptr<Target> result(list->FindNearest(m_owner->m_position));
        return result;
    }
}

boost::weak_ptr<Target> PlayerTargetBase::FindTargetInCone(const Vector3 &position,
                                                           const Vector3 &direction,
                                                           float coneLimit, u32 mask) {
    boost::shared_ptr<TargetSearchList> list;
    list.reset(TargetManager::Instance()->CreateSearchList());
    list->KeepFlags(mask);
    list->ExcludeTarget(m_target);
    list->KeepInCone(position, direction, coneLimit);
    list->KeepFacing(m_owner->m_position);
    boost::weak_ptr<Target> result(list->FindNearest(position));
    return result;
}

boost::weak_ptr<Target> PlayerTargetBase::GetTarget() {
    return m_target;
}

} // namespace Player
