/* SonicteamUSA::System::PathCtrl: a position on a path (class name from RTTI, file name inferred
 * from it) and the two functions that search for the joints ahead of one. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/PathCtrl.h"
#include "Game/SharedConstants.h"
#include "Game/UnkWorld_80021B08.h"
#include <cmath>

namespace SonicteamUSA {
namespace System {

PathCtrl::~PathCtrl() {
    GetLink();
}

Vector3 PathCtrl::GetPosition() {
    PathData *data = GetData();
    if (data == 0) {
        return lbl_805E07A0;
    }
    if (field_0xC == 0.0f) {
        return fn_800169F8(&data->field_0x24->points[field_0x8].position);
    }
    if (field_0xC == 1.0f) {
        return fn_800169F8(&data->field_0x24->points[field_0x8 + 1].position);
    }
    Vector3 start = fn_800169F8(&data->field_0x24->points[field_0x8].position);
    Vector3 end = fn_800169F8(&data->field_0x24->points[field_0x8 + 1].position);
    return start * (1.0f - field_0xC) + end * field_0xC;
}

UnkRotation3 PathCtrl::GetRotation(u8 blend, int unused) {
    PathData *data = GetData();
    if (data == 0) {
        return lbl_805E07B8;
    }
    UnkRotation3 rotation;
    if (field_0xC == 0.0f) {
        rotation = data->field_0x24->points[field_0x8].rotation;
    } else if (field_0xC == 1.0f) {
        rotation = data->field_0x24->points[field_0x8 + 1].rotation;
    } else if (blend) {
        UnkRotation3 from = data->field_0x24->points[field_0x8].rotation;
        UnkRotation3 to = data->field_0x24->points[field_0x8 + 1].rotation;
        rotation.x = InterDivAngF(from.x, to.x, field_0xC, 1.0f - field_0xC);
        rotation.y = InterDivAngF(from.y, to.y, field_0xC, 1.0f - field_0xC);
        rotation.z = InterDivAngF(from.z, to.z, field_0xC, 1.0f - field_0xC);
    } else {
        rotation = data->field_0x24->points[field_0x8].rotation;
    }
    if (field_0x54) {
        rotation.y += lbl_805FAD38;
        if (rotation.y > lbl_805FAD38) {
            rotation.y -= 2.0f * lbl_805FAD38;
        }
    }
    return rotation;
}

float PathCtrl::GetLength() {
    UnkPathLink_80017E2C *link = GetLink();
    if (link != 0) {
        return link->field_0x0;
    }
    PathData *data = GetData();
    if (data != 0) {
        return data->field_0x24->length;
    }
    return 0.0f;
}

void PathCtrl::MoveToLinkStart() {
    boost::shared_ptr<PathData> data = LockData();
    if (!data) {
        return;
    }
    UnkPathLink_80017E2C *link = GetLink();
    if (link != 0) {
        data = link->field_0x1C.lock();
        if (!data) {
            return;
        }
        field_0x8 = 0;
        field_0xC = 0.0f;
    }
}

void PathCtrl::MoveToLinkEnd() {
    boost::shared_ptr<PathData> data = LockData();
    if (!data) {
        return;
    }
    UnkPathLink_80017E2C *link = GetLink();
    if (link != 0) {
        data = link->field_0x24.lock();
        if (!data) {
            return;
        }
        field_0x8 = data->GetPointCount() - 1;
        field_0xC = 0.0f;
    }
}

bool PathCtrl::FindNearestOnLink(const Vector3 *pos, const Vector3 *dir, int *outDir,
                                 float radius) {
    UnkPathLink_80017E2C *link = GetLink();
    if (link != 0) {
        return link->FindNearestPoint(this, pos, dir, outDir, radius);
    }
    return false;
}

bool PathCtrl::IsAtStart() {
    PathData *data = GetData();
    if (data == 0) {
        return false;
    }
    if (field_0xC == 0.0f) {
        UnkPathLink_80017E2C *link = GetLink();
        if (link != 0) {
            if (link->field_0x1C.expired()) {
                return false;
            }
            if (data == link->field_0x1C.lock().get()) {
                if (field_0x54) {
                    return field_0x8 == data->GetPointCount() - 1;
                }
                return field_0x8 == 0;
            }
        } else {
            if (field_0x54) {
                return field_0x8 == data->GetPointCount() - 1;
            }
            return field_0x8 == 0;
        }
    }
    return false;
}

bool PathCtrl::IsAtEnd() {
    PathData *data = GetData();
    if (data == 0) {
        return false;
    }
    if (field_0xC == 0.0f) {
        UnkPathLink_80017E2C *link = GetLink();
        if (link != 0) {
            if (link->field_0x24.expired()) {
                return false;
            }
            if (data == link->field_0x24.lock().get()) {
                if (field_0x54) {
                    return field_0x8 == 0;
                }
                return field_0x8 == data->GetPointCount() - 1;
            }
        } else {
            if (field_0x54) {
                return field_0x8 == 0;
            }
            return field_0x8 == data->GetPointCount() - 1;
        }
    } else if (field_0xC == 1.0f) {
        UnkPathLink_80017E2C *link = GetLink();
        if (link != 0) {
            if (link->field_0x24.expired()) {
                return false;
            }
            if (data == link->field_0x24.lock().get()) {
                if (field_0x54) {
                    return field_0x8 == 1;
                }
                return field_0x8 == data->GetPointCount() - 2;
            }
        } else {
            if (field_0x54) {
                return field_0x8 == 1;
            }
            return field_0x8 == data->GetPointCount() - 2;
        }
    }
    return false;
}

UnkPathLink_80017E2C *PathCtrl::GetLink() const {
    return m_data.expired() ? 0 : m_data.lock()->field_0x4C;
}

boost::weak_ptr<PathData> PathCtrl::GetPrevPath(u8 *flag) {
    if (field_0x54) {
        return GetEndJointPath(flag);
    }
    return GetStartJointPath(flag);
}

boost::weak_ptr<PathData> PathCtrl::GetStartJointPath(u8 *flag) {
    if (field_0x10 != GetData()) {
        field_0x10 = GetData();
        if (field_0x10->field_0x34.size() > 1) {
            field_0x14.m_data.reset();
        } else {
            field_0x14 = field_0x10->field_0x34.front();
        }
        if (field_0x10->field_0x40.size() > 1 || field_0x10->field_0x40.size() == 0) {
            field_0x2C.m_data.reset();
        } else {
            field_0x2C = field_0x10->field_0x40.front();
        }
    }
    if (field_0x14.m_data.expired()) {
        if (m_branchCallback) {
            BranchCallBackParam param;
            param.joints = &field_0x10->field_0x34;
            param.field_0x4 = field_0x50;
            JointPathData *joint = m_branchCallback(param);
            if (joint != 0) {
                field_0x14 = *joint;
            }
        } else {
            for (std::list<JointPathData>::iterator it = field_0x10->field_0x34.begin();
                 it != field_0x10->field_0x34.end(); it++) {
                if ((it->m_data.lock()->field_0x0 & 4) != 0) {
                    field_0x14.m_data = it->m_data;
                    break;
                }
            }
            if (field_0x14.m_data.expired()) {
                field_0x14 = field_0x10->field_0x34.front();
            }
        }
    }
    *flag = field_0x14.field_0x15;
    return field_0x14.m_data;
}

boost::weak_ptr<PathData> PathCtrl::GetNextPath(u8 *flag) {
    if (field_0x54) {
        return GetStartJointPath(flag);
    }
    return GetEndJointPath(flag);
}

PathData *PathCtrl::GetNextPathData() {
    u8 reversed;
    if (field_0x54) {
        boost::shared_ptr<PathData> next(GetStartJointPath(&reversed));
        return next.get();
    }
    boost::shared_ptr<PathData> next(GetEndJointPath(&reversed));
    return next.get();
}

boost::weak_ptr<PathData> PathCtrl::GetEndJointPath(u8 *flag) {
    if (field_0x10 != GetData()) {
        field_0x10 = GetData();
        if (field_0x10->field_0x34.size() > 1 || field_0x10->field_0x34.size() == 0) {
            field_0x14.m_data.reset();
        } else {
            field_0x14 = field_0x10->field_0x34.front();
        }
        if (field_0x10->field_0x40.size() > 1) {
            field_0x2C.m_data.reset();
        } else {
            field_0x2C = field_0x10->field_0x40.front();
        }
    }
    if (field_0x2C.m_data.expired()) {
        if (m_branchCallback) {
            BranchCallBackParam param;
            param.joints = &field_0x10->field_0x40;
            param.field_0x4 = field_0x50;
            JointPathData *joint = m_branchCallback(param);
            if (joint != 0) {
                field_0x2C = *joint;
            }
        } else {
            for (std::list<JointPathData>::iterator it = field_0x10->field_0x40.begin();
                 it != field_0x10->field_0x40.end(); it++) {
                if ((it->m_data.lock()->field_0x0 & 4) != 0) {
                    field_0x2C.m_data = it->m_data;
                    break;
                }
            }
            if (field_0x2C.m_data.expired()) {
                field_0x2C = field_0x10->field_0x40.front();
            }
        }
    }
    *flag = field_0x2C.field_0x15;
    return field_0x2C.m_data;
}

int PathData::FromTravelPointIndex(int index, u8 reversed) {
    if (reversed) {
        return GetPointCount() - 1 - index;
    }
    return index;
}

int PathData::ToTravelPointIndex(int index, u8 reversed) {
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
        if ((field_0x54 && GetData()->field_0x34.size() > 0) ||
            (!field_0x54 && GetData()->field_0x40.size() > 0)) {
            u8 reversed;
            m_data = GetNextPath(&reversed);
            if (m_data.expired()) {
                return true;
            }
            field_0x54 = field_0x54 ^ reversed;
            field_0xC = field_0x54 ? 1.0f : 0.0f;
            field_0x8 = GetData()->FromTravelPointIndex(0, field_0x54);
            return false;
        }
        field_0xC = field_0x54 ? 1.0f : 0.0f;
        if (field_0x54) {
            field_0x8 = 0;
        } else {
            field_0x8 = GetData()->GetPointCount() - 1;
        }
        return true;
    }
    field_0xC = field_0x54 ? 1.0f : 0.0f;
    int curIndex = data->ToTravelPointIndex(field_0x8, field_0x54);
    field_0x8 = data->FromTravelPointIndex(curIndex + 1, field_0x54);
    return false;
}

bool PathCtrl::StepBackSegment() {
    if (GetData() == 0) {
        return true;
    }
    if (GetTravelSegmentIndex() == 0) {
        if ((!field_0x54 && GetData()->field_0x34.size() > 0) ||
            (field_0x54 && GetData()->field_0x40.size() > 0)) {
            u8 reversed;
            m_data = GetPrevPath(&reversed);
            field_0x54 = field_0x54 ^ reversed;
            field_0xC = field_0x54 ? 0.0f : 1.0f;
            PathData *nextData = GetData();
            SetTravelSegmentIndex(nextData->GetPointCount() - 2, false);
            return false;
        }
        field_0xC = field_0x54 ? 1.0f : 0.0f;
        if (field_0x54) {
            field_0x8 = GetData()->GetPointCount() - 1;
        } else {
            field_0x8 = 0;
        }
        return true;
    }
    field_0xC = field_0x54 ? 0.0f : 1.0f;
    SetTravelSegmentIndex(GetTravelSegmentIndex() - 1, false);
    return false;
}

int PathData::GetSegmentIndex(int index, u8 reversed) {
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
        if (GetData()->field_0x40.size() > 0) {
            index = 0;
            data = GetNextPathData();
        } else {
            return 0.0f;
        }
    }
    if (data == 0) {
        return 0.0f;
    }
    int next = data->GetSegmentIndex(index, field_0x54);
    return data->field_0x24->points[next].segmentLength;
}

UnkJointPathList_80019910 *PathCtrl::CollectBranchJoints(float distance, int direction,
                                                         Vector3 *out) {
    PathData *data = GetData();
    if (data == 0) {
        return 0;
    }
    UnkJointPathList_80019910 *joints = FindJointsAhead(direction, out, distance);
    if (joints == 0) {
        return 0;
    }
    UnkJointPathList_80019910 *result = new UnkJointPathList_80019910;
    std::list<JointPathData>::iterator it;
    for (it = joints->begin(); it != joints->end(); it++) {
        result->push_back(*it);
    }
    JointPathData *first = &joints->front();
    if (first->m_data.expired()) {
        return 0;
    }
    PathData *next = first->m_data.lock().get();
    UnkJointPathList_80019910 *nextJoints;
    if (first->field_0x14) {
        nextJoints = &next->field_0x34;
    } else {
        nextJoints = &next->field_0x40;
    }
    for (it = nextJoints->begin(); it != nextJoints->end(); it++) {
        if (!it->m_data.expired() && it->m_data.lock().get() == data) {
            result->push_back(*it);
        }
    }
    return result;
}

UnkJointPathList_80019910 *PathCtrl::FindJointsAhead(int direction, Vector3 *out, float distance) {
    PathData *data = GetData();
    if (data == 0) {
        return 0;
    }
    /* The distance from the position to the end of the path that the walk meets first. While the
     * travel is backwards (field_0x54), GetTravelSegmentIndex counts the segments from the path's
     * last point, but field_0x28 holds the points' distances from the first one, and the code below
     * takes the sum for the distance from the first point: standing on the last point, a walk
     * towards the first one ends at once. The game does not get there. The only user,
     * Player::PathImpl::SearchChaosControlPath (through CollectBranchJoints), walks right after
     * FindNearestPath, which clears field_0x54. */
    float toEnd = data->field_0x28[GetTravelSegmentIndex()];
    float fraction;
    if (field_0x54) {
        fraction = 1.0f - field_0xC;
    } else {
        fraction = field_0xC;
    }
    float segment = GetSegmentLength();
    toEnd += segment * fraction;
    bool flip = (direction == 1) ^ (distance < 0.0f);
    bool towardsStart = flip ^ field_0x54;
    if (!towardsStart) {
        toEnd = data->field_0x24->length - toEnd;
    }
    float limit = std::fabs(distance);
    while (toEnd <= limit) {
        UnkJointPathList_80019910 *joints;
        if (towardsStart) {
            joints = &data->field_0x34;
        } else {
            joints = &data->field_0x40;
        }
        if (joints->size() > 1) {
            if (towardsStart) {
                if (out != 0) {
                    *out = fn_800169F8(&data->GetPoint(0)->position);
                }
                return joints;
            }
            if (out != 0) {
                *out = fn_800169F8(&data->GetPoint(data->GetPointCount() - 1)->position);
            }
            return joints;
        }
        if (joints->size() == 1) {
            JointPathData *joint = &joints->front();
            if (joint->m_data.expired()) {
                return 0;
            }
            data = joint->m_data.lock().get();
            toEnd += data->field_0x24->length;
            towardsStart = towardsStart ^ joint->field_0x15;
        } else {
            return 0;
        }
    }
    return 0;
}

} // namespace System
} // namespace SonicteamUSA
