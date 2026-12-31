#include "Game/Common/LineTarget.h"
#include "Game/Common/TargetManageTask.h"

using Sonicteam::System::Geometry::Line;

/* Definitions are in reverse address order for MWCC's -inline deferred emission. */

LineTarget::LineTarget(const boost::weak_ptr<CharInfo> &info, int flags) : Target(info, flags) {}

LineTarget::~LineTarget() {}

void LineTarget::SetSegment(const Line &segment) {
    m_segment = segment;
}

Vector3 LineTarget::GetClosestPoint(const Vector3 *point) {
    m_position = GetClosestPointOnSegment(&m_segment, point);
    return m_position;
}

void LineTarget::Delete(LineTarget *target) {
    delete target;
    TargetManager::Instance()->RemoveExpiredTargets();
}

boost::shared_ptr<LineTarget> LineTarget::Create(const boost::weak_ptr<CharInfo> &info, int flags) {
    boost::shared_ptr<LineTarget> target(new LineTarget(info, flags), Delete);
    TargetManager::Instance()->AddTarget(target);
    return target;
}
