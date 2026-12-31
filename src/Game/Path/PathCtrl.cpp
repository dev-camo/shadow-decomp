/* SonicteamUSA::System::PathCtrl: a position on a path (class name from RTTI, file name inferred
 * from it) and the two functions that search for the joints ahead of one. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/Path/PathCtrl.h"
#include "Game/Math/SharedConstants.h"
#include "Game/Math/ToRwV3d.h"
#include <cmath>

namespace SonicteamUSA {
namespace System {

PathCtrl::~PathCtrl() {
    GetGroup();
}

Vector3 PathCtrl::GetPosition() {
    PathData *data = GetData();
    if (!data) {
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
    if (!data) {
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
    if (group) {
        return group->length;
    }
    PathData *data = GetData();
    if (data) {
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
    if (group) {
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
    if (group) {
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
    if (group) {
        return group->FindNearestPoint(this, pos, dir, outDir, radius);
    }
    return false;
}

bool PathCtrl::IsAtStart() {
    PathData *data = GetData();
    if (!data) {
        return false;
    }
    if (m_fraction == 0.0f) {
        PathGroup *group = GetGroup();
        if (group) {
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
    if (!data) {
        return false;
    }
    if (m_fraction == 0.0f) {
        PathGroup *group = GetGroup();
        if (group) {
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
        if (group) {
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

/* Matching workaround: stands in for a function that the linker removed. PathCtrl::GetGroup is an
 * inline function: the PS2 release (SLUS-21261) expands it in this file (GetLength, 0x2A7150) and
 * in PathManager.cpp (RemovePath, 0x2ADEC0). The compiler puts the copy of such a function behind
 * the first function that uses it, but the copy at USA (GUPE8P) 0x80017DBC stands behind
 * GetPrevPath, which does not use it. In the PS2 release the copy of std::vector<float>::operator[]
 * stands at this place (0x2A6830), and GetPrevPath does not use that either. The body is inferred:
 * no function that is left reads startDistance. Revisit if a build that keeps the function turns
 * up. */
float UnkDeadStripped_80017DBC(PathCtrl *path) {
    PathData *data = path->GetData();
    float distance = data->pointDistances[path->m_pointIndex];
    if (path->GetGroup()) {
        distance += data->startDistance;
    }
    return distance;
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
            if (joint) {
                m_startJoint = *joint;
            }
        } else {
            std::list<JointPathData>::iterator it;
            for (it = m_jointOwner->startJoints.begin(); it != m_jointOwner->startJoints.end();
                 it++) {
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
            if (joint) {
                m_endJoint = *joint;
            }
        } else {
            std::list<JointPathData>::iterator it;
            for (it = m_jointOwner->endJoints.begin(); it != m_jointOwner->endJoints.end(); it++) {
                if ((it->data.lock()->flags & PATH_FLAG_PRIORITY) != 0) {
                    /* (*it) is the original's: the PS2 release (SLUS-21261) has a function for each
                     * of the iterator's two operators. It calls operator* here (0x2A6204) and in
                     * CollectBranchJoints (0x2A4B7C and 0x2A4BC0), and operator-> at this place of
                     * GetStartJointPath (0x2A679C). */
                    m_endJoint.data = (*it).data;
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

bool PathCtrl::StepForwardSegment() {
    PathData *data = GetData();
    if (!data) {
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
    if (!GetData()) {
        return true;
    }
    if (GetTravelSegmentIndex() == 0) {
        if ((!m_reversed && GetData()->startJoints.size() > 0) ||
            (m_reversed && GetData()->endJoints.size() > 0)) {
            bool reversed;
            m_data = GetPrevPath(&reversed);
            m_reversed ^= reversed;
            m_fraction = m_reversed ? 0.0f : 1.0f;
            SetTravelSegmentIndex(GetData()->GetPointCount() - 2, false);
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

float PathCtrl::GetSegmentLength() {
    PathData *data = GetData();
    if (!data) {
        return 0.0f;
    }
    int index = GetTravelSegmentIndex();
    PathData *current = GetData();
    if (GetTravelSegmentIndex() == current->GetPointCount() - 1) {
        if (GetData()->endJoints.size() > 0) {
            index = 0;
            data = GetNextPathData();
        } else {
            return 0.0f;
        }
    }
    if (!data) {
        return 0.0f;
    }
    int next = data->GetSegmentIndex(index, m_reversed);
    return data->pointList->points[next].segmentLength;
}

JointPathList *PathCtrl::CollectBranchJoints(float distance, PathDirection direction,
                                             Vector3 *out) {
    PathData *data = GetData();
    if (!data) {
        return 0;
    }
    JointPathList *joints = FindJointsAhead(distance, direction, out);
    if (!joints) {
        return 0;
    }
    JointPathList *result = new JointPathList;
    std::list<JointPathData>::iterator it = joints->begin();
    for (; it != joints->end(); it++) {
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
        if (!(*it).data.expired() && (*it).data.lock().get() == data) {
            result->push_back(*it);
        }
    }
    return result;
}

JointPathList *PathCtrl::FindJointsAhead(float distance, PathDirection direction, Vector3 *out) {
    PathData *data = GetData();
    if (!data) {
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
    distance = std::fabs(distance);
    while (toEnd <= distance) {
        JointPathList *joints;
        if (towardsStart) {
            joints = &data->startJoints;
        } else {
            joints = &data->endJoints;
        }
        if (joints->size() > 1) {
            if (towardsStart) {
                if (out) {
                    *out = ToVector3(&data->GetPoint(0)->position);
                }
                return joints;
            }
            if (out) {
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
