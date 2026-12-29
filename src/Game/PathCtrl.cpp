/* SonicteamUSA::System::PathCtrl: a position on a path (class name from RTTI, file name inferred
 * from it) and the two functions that search for the joints ahead of one. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/PathCtrl.h"
#include "Game/SharedConstants.h"
#include "Game/CharaColliManager.h"
#include <cmath>

namespace SonicteamUSA {
namespace System {

PathCtrl::~PathCtrl() {
    GetGroup();
}

Vector3 PathCtrl::GetPosition() {
    PathData *data = GetData();
    if (data == 0) {
        return g_zeroVector;
    }
    if (m_fraction == 0.0f) {
        return ToVector3(&data->pointList->points[m_pointIndex].position);
    }
    if (m_fraction == 1.0f) {
        return ToVector3(&data->pointList->points[m_pointIndex + 1].position);
    }
    Vector3 start = ToVector3(&data->pointList->points[m_pointIndex].position);
    Vector3 end = ToVector3(&data->pointList->points[m_pointIndex + 1].position);
    return start * (1.0f - m_fraction) + end * m_fraction;
}

Angle3 PathCtrl::GetRotation(bool blend, PathDirection unused) {
    PathData *data = GetData();
    if (data == 0) {
        return g_zeroRotation;
    }
    Angle3 rotation;
    if (m_fraction == 0.0f) {
        rotation = data->pointList->points[m_pointIndex].rotation;
    } else if (m_fraction == 1.0f) {
        rotation = data->pointList->points[m_pointIndex + 1].rotation;
    } else if (blend) {
        Angle3 from = data->pointList->points[m_pointIndex].rotation;
        Angle3 to = data->pointList->points[m_pointIndex + 1].rotation;
        rotation.x = InterDivAngF(from.x, to.x, m_fraction, 1.0f - m_fraction);
        rotation.y = InterDivAngF(from.y, to.y, m_fraction, 1.0f - m_fraction);
        rotation.z = InterDivAngF(from.z, to.z, m_fraction, 1.0f - m_fraction);
    } else {
        rotation = data->pointList->points[m_pointIndex].rotation;
    }
    if (m_reversed) {
        rotation.y += g_pi;
        if (rotation.y > g_pi) {
            rotation.y -= 2.0f * g_pi;
        }
    }
    return rotation;
}

float PathCtrl::GetLength() {
    PathGroup *group = GetGroup();
    if (group != 0) {
        return group->length;
    }
    PathData *data = GetData();
    if (data != 0) {
        return data->pointList->length;
    }
    return 0.0f;
}

void PathCtrl::MoveToStart() {
    boost::shared_ptr<PathData> data = LockData();
    if (!data) {
        return;
    }
    PathGroup *group = GetGroup();
    if (group != 0) {
        data = group->startPath.lock();
        if (!data) {
            return;
        }
        m_pointIndex = 0;
        m_fraction = 0.0f;
    }
}

void PathCtrl::MoveToEnd() {
    boost::shared_ptr<PathData> data = LockData();
    if (!data) {
        return;
    }
    PathGroup *group = GetGroup();
    if (group != 0) {
        data = group->endPath.lock();
        if (!data) {
            return;
        }
        m_pointIndex = data->GetPointCount() - 1;
        m_fraction = 0.0f;
    }
}

bool PathCtrl::MoveToNearestPoint(const Vector3 *pos, const Vector3 *dir, PathDirection *outDir,
                                  float radius) {
    PathGroup *group = GetGroup();
    if (group != 0) {
        return group->FindNearestPoint(this, pos, dir, outDir, radius);
    }
    return false;
}

bool PathCtrl::IsAtStart() {
    PathData *data = GetData();
    if (data == 0) {
        return false;
    }
    if (m_fraction == 0.0f) {
        PathGroup *group = GetGroup();
        if (group != 0) {
            if (group->startPath.expired()) {
                return false;
            }
            if (data == group->startPath.lock().get()) {
                if (m_reversed) {
                    return m_pointIndex == data->GetPointCount() - 1;
                }
                return m_pointIndex == 0;
            }
        } else {
            if (m_reversed) {
                return m_pointIndex == data->GetPointCount() - 1;
            }
            return m_pointIndex == 0;
        }
    }
    return false;
}

bool PathCtrl::IsAtEnd() {
    PathData *data = GetData();
    if (data == 0) {
        return false;
    }
    if (m_fraction == 0.0f) {
        PathGroup *group = GetGroup();
        if (group != 0) {
            if (group->endPath.expired()) {
                return false;
            }
            if (data == group->endPath.lock().get()) {
                if (m_reversed) {
                    return m_pointIndex == 0;
                }
                return m_pointIndex == data->GetPointCount() - 1;
            }
        } else {
            if (m_reversed) {
                return m_pointIndex == 0;
            }
            return m_pointIndex == data->GetPointCount() - 1;
        }
    } else if (m_fraction == 1.0f) {
        PathGroup *group = GetGroup();
        if (group != 0) {
            if (group->endPath.expired()) {
                return false;
            }
            if (data == group->endPath.lock().get()) {
                if (m_reversed) {
                    return m_pointIndex == 1;
                }
                return m_pointIndex == data->GetPointCount() - 2;
            }
        } else {
            if (m_reversed) {
                return m_pointIndex == 1;
            }
            return m_pointIndex == data->GetPointCount() - 2;
        }
    }
    return false;
}

PathGroup *PathCtrl::GetGroup() const {
    return m_data.expired() ? 0 : m_data.lock()->group;
}

boost::weak_ptr<PathData> PathCtrl::GetPrevPath(bool *reversed) {
    if (m_reversed) {
        return GetEndJointPath(reversed);
    }
    return GetStartJointPath(reversed);
}

boost::weak_ptr<PathData> PathCtrl::GetStartJointPath(bool *reversed) {
    if (m_jointOwner != GetData()) {
        m_jointOwner = GetData();
        if (m_jointOwner->startJoints.size() > 1) {
            m_startJoint.data.reset();
        } else {
            m_startJoint = m_jointOwner->startJoints.front();
        }
        if (m_jointOwner->endJoints.size() > 1 || m_jointOwner->endJoints.size() == 0) {
            m_endJoint.data.reset();
        } else {
            m_endJoint = m_jointOwner->endJoints.front();
        }
    }
    if (m_startJoint.data.expired()) {
        if (m_branchCallback) {
            BranchCallBackParam param;
            param.joints = &m_jointOwner->startJoints;
            param.arg = m_branchCallbackArg;
            JointPathData *joint = m_branchCallback(param);
            if (joint != 0) {
                m_startJoint = *joint;
            }
        } else {
            for (std::list<JointPathData>::iterator it = m_jointOwner->startJoints.begin();
                 it != m_jointOwner->startJoints.end(); it++) {
                if ((it->data.lock()->flags & PATH_FLAG_PRIORITY) != 0) {
                    m_startJoint.data = it->data;
                    break;
                }
            }
            if (m_startJoint.data.expired()) {
                m_startJoint = m_jointOwner->startJoints.front();
            }
        }
    }
    *reversed = m_startJoint.reversed;
    return m_startJoint.data;
}

boost::weak_ptr<PathData> PathCtrl::GetNextPath(bool *reversed) {
    if (m_reversed) {
        return GetStartJointPath(reversed);
    }
    return GetEndJointPath(reversed);
}

PathData *PathCtrl::GetNextPathData() {
    bool reversed;
    if (m_reversed) {
        boost::shared_ptr<PathData> next(GetStartJointPath(&reversed));
        return next.get();
    }
    boost::shared_ptr<PathData> next(GetEndJointPath(&reversed));
    return next.get();
}

boost::weak_ptr<PathData> PathCtrl::GetEndJointPath(bool *reversed) {
    if (m_jointOwner != GetData()) {
        m_jointOwner = GetData();
        if (m_jointOwner->startJoints.size() > 1 || m_jointOwner->startJoints.size() == 0) {
            m_startJoint.data.reset();
        } else {
            m_startJoint = m_jointOwner->startJoints.front();
        }
        if (m_jointOwner->endJoints.size() > 1) {
            m_endJoint.data.reset();
        } else {
            m_endJoint = m_jointOwner->endJoints.front();
        }
    }
    if (m_endJoint.data.expired()) {
        if (m_branchCallback) {
            BranchCallBackParam param;
            param.joints = &m_jointOwner->endJoints;
            param.arg = m_branchCallbackArg;
            JointPathData *joint = m_branchCallback(param);
            if (joint != 0) {
                m_endJoint = *joint;
            }
        } else {
            for (std::list<JointPathData>::iterator it = m_jointOwner->endJoints.begin();
                 it != m_jointOwner->endJoints.end(); it++) {
                if ((it->data.lock()->flags & PATH_FLAG_PRIORITY) != 0) {
                    m_endJoint.data = it->data;
                    break;
                }
            }
            if (m_endJoint.data.expired()) {
                m_endJoint = m_jointOwner->endJoints.front();
            }
        }
    }
    *reversed = m_endJoint.reversed;
    return m_endJoint.data;
}

int PathData::FromTravelPointIndex(int index, bool reversed) {
    if (reversed) {
        return GetPointCount() - 1 - index;
    }
    return index;
}

int PathData::ToTravelPointIndex(int index, bool reversed) {
    if (reversed) {
        return GetPointCount() - 1 - index;
    }
    return index;
}

bool PathCtrl::StepForwardSegment() {
    PathData *data = GetData();
    if (data == 0) {
        return true;
    }
    u32 index = GetTravelSegmentIndex();
    if (index == GetData()->GetPointCount() - 2 || index == GetData()->GetPointCount() - 1) {
        if ((m_reversed && GetData()->startJoints.size() > 0) ||
            (!m_reversed && GetData()->endJoints.size() > 0)) {
            bool reversed;
            m_data = GetNextPath(&reversed);
            if (m_data.expired()) {
                return true;
            }
            m_reversed ^= reversed;
            m_fraction = m_reversed ? 1.0f : 0.0f;
            m_pointIndex = GetData()->FromTravelPointIndex(0, m_reversed);
            return false;
        }
        m_fraction = m_reversed ? 1.0f : 0.0f;
        if (m_reversed) {
            m_pointIndex = 0;
        } else {
            m_pointIndex = GetData()->GetPointCount() - 1;
        }
        return true;
    }
    m_fraction = m_reversed ? 1.0f : 0.0f;
    int curIndex = data->ToTravelPointIndex(m_pointIndex, m_reversed);
    m_pointIndex = data->FromTravelPointIndex(curIndex + 1, m_reversed);
    return false;
}

bool PathCtrl::StepBackSegment() {
    if (GetData() == 0) {
        return true;
    }
    if (GetTravelSegmentIndex() == 0) {
        if ((!m_reversed && GetData()->startJoints.size() > 0) ||
            (m_reversed && GetData()->endJoints.size() > 0)) {
            bool reversed;
            m_data = GetPrevPath(&reversed);
            m_reversed ^= reversed;
            m_fraction = m_reversed ? 0.0f : 1.0f;
            PathData *nextData = GetData();
            SetTravelSegmentIndex(nextData->GetPointCount() - 2, false);
            return false;
        }
        m_fraction = m_reversed ? 1.0f : 0.0f;
        if (m_reversed) {
            m_pointIndex = GetData()->GetPointCount() - 1;
        } else {
            m_pointIndex = 0;
        }
        return true;
    }
    m_fraction = m_reversed ? 0.0f : 1.0f;
    SetTravelSegmentIndex(GetTravelSegmentIndex() - 1, false);
    return false;
}

int PathData::GetSegmentIndex(int index, bool reversed) {
    if (reversed) {
        return GetPointCount() - 2 - index;
    }
    return index;
}

float PathCtrl::GetSegmentLength() {
    PathData *data = GetData();
    if (data == 0) {
        return 0.0f;
    }
    int index = GetTravelSegmentIndex();
    PathData *current = GetData();
    u32 currentIndex = GetTravelSegmentIndex();
    if (currentIndex == current->GetPointCount() - 1) {
        if (GetData()->endJoints.size() > 0) {
            index = 0;
            data = GetNextPathData();
        } else {
            return 0.0f;
        }
    }
    if (data == 0) {
        return 0.0f;
    }
    int next = data->GetSegmentIndex(index, m_reversed);
    return data->pointList->points[next].segmentLength;
}

JointPathList *PathCtrl::CollectBranchJoints(float distance, PathDirection direction,
                                             Vector3 *out) {
    PathData *data = GetData();
    if (data == 0) {
        return 0;
    }
    JointPathList *joints = FindJointsAhead(distance, direction, out);
    if (joints == 0) {
        return 0;
    }
    JointPathList *result = new JointPathList;
    std::list<JointPathData>::iterator it;
    for (it = joints->begin(); it != joints->end(); it++) {
        result->push_back(*it);
    }
    JointPathData *first = &joints->front();
    if (first->data.expired()) {
        return 0;
    }
    PathData *next = first->data.lock().get();
    JointPathList *nextJoints;
    if (first->atStart) {
        nextJoints = &next->startJoints;
    } else {
        nextJoints = &next->endJoints;
    }
    for (it = nextJoints->begin(); it != nextJoints->end(); it++) {
        if (!it->data.expired() && it->data.lock().get() == data) {
            result->push_back(*it);
        }
    }
    return result;
}

JointPathList *PathCtrl::FindJointsAhead(float distance, PathDirection direction, Vector3 *out) {
    PathData *data = GetData();
    if (data == 0) {
        return 0;
    }
    /* The distance from the position to the end of the path that the walk meets first. While the
     * travel is backwards (m_reversed), GetTravelSegmentIndex counts the segments from the path's
     * last point, but pointDistances holds the points' distances from the first one, and the code
     * below takes the sum for the distance from the first point: standing on the last point, a walk
     * towards the first one ends at once. The game does not get there. The only user,
     * Player::PathImpl::SearchChaosControlPath (through CollectBranchJoints), walks right after
     * FindNearestPath, which clears m_reversed. */
    float toEnd = data->pointDistances[GetTravelSegmentIndex()];
    float fraction;
    if (m_reversed) {
        fraction = 1.0f - m_fraction;
    } else {
        fraction = m_fraction;
    }
    float segment = GetSegmentLength();
    toEnd += segment * fraction;
    bool flip = (direction == PATH_DIRECTION_BACKWARD) ^ (distance < 0.0f);
    bool towardsStart = flip ^ m_reversed;
    if (!towardsStart) {
        toEnd = data->pointList->length - toEnd;
    }
    float limit = std::fabs(distance);
    while (toEnd <= limit) {
        JointPathList *joints;
        if (towardsStart) {
            joints = &data->startJoints;
        } else {
            joints = &data->endJoints;
        }
        if (joints->size() > 1) {
            if (towardsStart) {
                if (out != 0) {
                    *out = ToVector3(&data->GetPoint(0)->position);
                }
                return joints;
            }
            if (out != 0) {
                *out = ToVector3(&data->GetPoint(data->GetPointCount() - 1)->position);
            }
            return joints;
        }
        if (joints->size() == 1) {
            JointPathData *joint = &joints->front();
            if (joint->data.expired()) {
                return 0;
            }
            data = joint->data.lock().get();
            toEnd += data->pointList->length;
            towardsStart = towardsStart ^ joint->reversed;
        } else {
            return 0;
        }
    }
    return 0;
}

} // namespace System
} // namespace SonicteamUSA
