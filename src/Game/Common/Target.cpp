#include "Game/Common/Target.h"
#include "Game/Common/TargetManageTask.h"

/* Definitions are in reverse address order for MWCC's -inline deferred emission. */

Target::Target(int flags)
    : m_position(0.0f, 0.0f, 0.0f), m_direction(0.0f, 0.0f, -1.0f), m_range(-1.0f),
      m_facingLimit(0.0f), m_info(), m_flags(flags) {
    m_flags |= Status::Enabled;
    u32 f = m_flags;
    if ((f & (Status::LightDash | Status::Homing | Status::Weapon | Status::Lockon)) != 0) {
        f |= Status::LookAt;
    }
    if ((f & Status::GroupMask) == 0) {
        f |= Status::GroupNone;
    }
    m_flags = f;
}

Target::Target(const boost::weak_ptr<CharInfo> &info, int flags)
    : m_position(0.0f, 0.0f, 0.0f), m_direction(0.0f, 0.0f, -1.0f), m_range(-1.0f),
      m_facingLimit(0.0f), m_info(info), m_flags(flags) {
    m_flags |= Status::Enabled;
    u32 f = m_flags;
    if ((f & (Status::LightDash | Status::Homing | Status::Weapon | Status::Lockon)) != 0) {
        f |= Status::LookAt;
    }
    if ((f & Status::GroupMask) == 0) {
        f |= Status::GroupNone;
    }
    m_flags = f;
}

Target::~Target() {}

Vector3 Target::GetPosition() const {
    return m_position;
}

Vector3 Target::GetClosestPoint(const Vector3 *point) {
    return m_position;
}

void Target::SetDirection(const Vector3 &direction) {
    m_direction = direction;
    m_flags |= Status::Directional;
}

void Target::Delete(Target *target) {
    delete target;
    TargetManager::Instance()->RemoveExpiredTargets();
}

/* When the allocation fails, the null pointer goes to AddTarget, which dereferences it without a
 * null check. */
boost::shared_ptr<Target> Target::Create(int flags) {
    boost::shared_ptr<Target> target(new Target(flags), Delete);
    TargetManager::Instance()->AddTarget(target);
    return target;
}

/* A failed allocation has the same result as above. */
boost::shared_ptr<Target> Target::Create(const boost::weak_ptr<CharInfo> &info, int flags) {
    boost::shared_ptr<Target> target(new Target(info, flags), Delete);
    TargetManager::Instance()->AddTarget(target);
    return target;
}

void Target::Release(boost::shared_ptr<Target> &target) {
    target.reset();
}

bool Target::IsEnabled(const boost::weak_ptr<Target> &target) {
    bool result;
    if (target.expired()) {
        result = false;
    } else if (!(target.lock()->m_flags & Status::Enabled)) {
        result = false;
    } else {
        result = true;
    }
    return result;
}
