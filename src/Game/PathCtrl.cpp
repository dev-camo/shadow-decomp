/* SonicteamUSA::System::PathCtrl: a position on a path (class name from RTTI, file name inferred
 * from it) and the two functions that search for the joints ahead of one. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/PathCtrl.h"
#include "Game/SharedConstants.h"
#include "Game/UnkWorld_80021B08.h"

namespace SonicteamUSA {
namespace System {

PathCtrl::~PathCtrl() {
    fn_80017DBC();
}

Vector3 PathCtrl::fn_80018634() {
    PathData *data = fn_80016B48();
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

UnkRotation3 PathCtrl::fn_80018434(u8 blend, int unused) {
    PathData *data = fn_80016B48();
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
        rotation.x = fn_8004924C(from.x, to.x, field_0xC, 1.0f - field_0xC);
        rotation.y = fn_8004924C(from.y, to.y, field_0xC, 1.0f - field_0xC);
        rotation.z = fn_8004924C(from.z, to.z, field_0xC, 1.0f - field_0xC);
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

float PathCtrl::fn_800183D8() {
    UnkPathLink_80017E2C *link = fn_80017DBC();
    if (link != 0) {
        return link->field_0x0;
    }
    PathData *data = fn_80016B48();
    if (data != 0) {
        return data->field_0x24->length;
    }
    return 0.0f;
}

void PathCtrl::fn_80018304() {
    boost::shared_ptr<PathData> data = fn_800182D8();
    if (!data) {
        return;
    }
    UnkPathLink_80017E2C *link = fn_80017DBC();
    if (link != 0) {
        data = link->field_0x1C.lock();
        if (!data) {
            return;
        }
        field_0x8 = 0;
        field_0xC = 0.0f;
    }
}

void PathCtrl::fn_800181BC() {
    boost::shared_ptr<PathData> data = fn_800182D8();
    if (!data) {
        return;
    }
    UnkPathLink_80017E2C *link = fn_80017DBC();
    if (link != 0) {
        data = link->field_0x24.lock();
        if (!data) {
            return;
        }
        field_0x8 = data->GetPointCount() - 1;
        field_0xC = 0.0f;
    }
}

bool PathCtrl::fn_80018150(const Vector3 *pos, const Vector3 *dir, int *outDir, float radius) {
    UnkPathLink_80017E2C *link = fn_80017DBC();
    if (link != 0) {
        return link->fn_8001A0EC(this, pos, dir, outDir, radius);
    }
    return false;
}

bool PathCtrl::fn_80018030() {
    PathData *data = fn_80016B48();
    if (data == 0) {
        return false;
    }
    if (field_0xC == 0.0f) {
        UnkPathLink_80017E2C *link = fn_80017DBC();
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

bool PathCtrl::fn_80017E2C() {
    PathData *data = fn_80016B48();
    if (data == 0) {
        return false;
    }
    if (field_0xC == 0.0f) {
        UnkPathLink_80017E2C *link = fn_80017DBC();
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
        UnkPathLink_80017E2C *link = fn_80017DBC();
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

UnkPathLink_80017E2C *PathCtrl::fn_80017DBC() const {
    return m_data.expired() ? 0 : m_data.lock()->field_0x4C;
}

boost::weak_ptr<PathData> PathCtrl::fn_80017D7C(u8 *flag) {
    if (field_0x54) {
        return fn_800176FC(flag);
    }
    return fn_80017B88(flag);
}

boost::weak_ptr<PathData> PathCtrl::fn_80017B88(u8 *flag) {
    if (field_0x10 != fn_80016B48()) {
        field_0x10 = fn_80016B48();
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
        if (m_branchCallback.fn_80017988()) {
            BranchCallBackParam param;
            param.joints = &field_0x10->field_0x34;
            param.field_0x4 = field_0x50;
            JointPathData *joint = m_branchCallback.fn_80017954(param);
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

boost::weak_ptr<PathData> PathCtrl::fn_80017B48(u8 *flag) {
    if (field_0x54) {
        return fn_80017B88(flag);
    }
    return fn_800176FC(flag);
}

PathData *PathCtrl::fn_80017A9C() {
    u8 reversed;
    if (field_0x54) {
        boost::shared_ptr<PathData> next(fn_80017B88(&reversed));
        return next.get();
    }
    boost::shared_ptr<PathData> next(fn_800176FC(&reversed));
    return next.get();
}

boost::weak_ptr<PathData> PathCtrl::fn_800176FC(u8 *flag) {
    if (field_0x10 != fn_80016B48()) {
        field_0x10 = fn_80016B48();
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
        if (m_branchCallback.fn_80017988()) {
            BranchCallBackParam param;
            param.joints = &field_0x10->field_0x40;
            param.field_0x4 = field_0x50;
            JointPathData *joint = m_branchCallback.fn_80017954(param);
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

int PathData::fn_800176D8(int index, u8 reversed) {
    if (reversed) {
        return GetPointCount() - 1 - index;
    }
    return index;
}

int PathData::fn_800176B4(int index, u8 reversed) {
    if (reversed) {
        return GetPointCount() - 1 - index;
    }
    return index;
}

bool PathCtrl::fn_800174C4() {
    PathData *data = fn_80016B48();
    if (data == 0) {
        return true;
    }
    u32 index = fn_80016AAC();
    if (index == fn_80016B48()->GetPointCount() - 2 ||
        index == fn_80016B48()->GetPointCount() - 1) {
        if ((field_0x54 && fn_80016B48()->field_0x34.size() != 0) ||
            (!field_0x54 && fn_80016B48()->field_0x40.size() != 0)) {
            u8 reversed;
            m_data = fn_80017B48(&reversed);
            if (m_data.expired()) {
                return true;
            }
            field_0x54 = field_0x54 ^ reversed;
            field_0xC = field_0x54 ? 1.0f : 0.0f;
            field_0x8 = fn_80016B48()->fn_800176D8(0, field_0x54);
            return false;
        }
        field_0xC = field_0x54 ? 1.0f : 0.0f;
        if (field_0x54) {
            field_0x8 = 0;
        } else {
            field_0x8 = fn_80016B48()->GetPointCount() - 1;
        }
        return true;
    }
    field_0xC = field_0x54 ? 1.0f : 0.0f;
    int curIndex = data->fn_800176B4(field_0x8, field_0x54);
    field_0x8 = data->fn_800176D8(curIndex + 1, field_0x54);
    return false;
}

bool PathCtrl::fn_800170B8() {
    if (fn_80016B48() == 0) {
        return true;
    }
    if (fn_80016AAC() == 0) {
        if ((!field_0x54 && fn_80016B48()->field_0x34.size() != 0) ||
            (field_0x54 && fn_80016B48()->field_0x40.size() != 0)) {
            u8 reversed;
            m_data = fn_80017D7C(&reversed);
            field_0x54 = field_0x54 ^ reversed;
            field_0xC = field_0x54 ? 0.0f : 1.0f;
            PathData *nextData = fn_80016B48();
            fn_8001725C(nextData->GetPointCount() - 2, false);
            return false;
        }
        field_0xC = field_0x54 ? 1.0f : 0.0f;
        if (field_0x54) {
            field_0x8 = fn_80016B48()->GetPointCount() - 1;
        } else {
            field_0x8 = 0;
        }
        return true;
    }
    field_0xC = field_0x54 ? 0.0f : 1.0f;
    fn_8001725C(fn_80016AAC() - 1, false);
    return false;
}

int PathData::fn_80017094(int index, u8 reversed) {
    if (reversed) {
        return GetPointCount() - 2 - index;
    }
    return index;
}

float PathCtrl::fn_80016FB8() {
    PathData *data = fn_80016B48();
    if (data == 0) {
        return 0.0f;
    }
    int index = fn_80016AAC();
    PathData *current = fn_80016B48();
    u32 currentIndex = fn_80016AAC();
    if (currentIndex == current->GetPointCount() - 1) {
        if (fn_80016B48()->field_0x40.size() != 0) {
            index = 0;
            data = fn_80017A9C();
        } else {
            return 0.0f;
        }
    }
    if (data == 0) {
        return 0.0f;
    }
    int next = data->fn_80017094(index, field_0x54);
    return data->field_0x24->points[next].segmentLength;
}

UnkJointPathList_80019910 *PathCtrl::fn_80016BB4(float distance, int direction, Vector3 *out) {
    PathData *data = fn_80016B48();
    if (data == 0) {
        return 0;
    }
    UnkJointPathList_80019910 *joints = fn_80016478(direction, out, distance);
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

UnkJointPathList_80019910 *PathCtrl::fn_80016478(int direction, Vector3 *out, float distance) {
    PathData *data = fn_80016B48();
    if (data == 0) {
        return 0;
    }
    /* The distance from the position to the end of the path that the walk meets first. While the
     * travel is backwards (field_0x54), fn_80016AAC counts the segments from the path's last point,
     * but field_0x28 holds the points' distances from the first one, and the code below takes the
     * sum for the distance from the first point: standing on the last point, a walk towards the
     * first one ends at once. The game does not get there. The only user, PathImpl::fn_800ACB90
     * (through fn_80016BB4), walks right after fn_8001CDA0, which clears field_0x54. */
    float toEnd = data->field_0x28[fn_80016AAC()];
    float fraction;
    if (field_0x54) {
        fraction = 1.0f - field_0xC;
    } else {
        fraction = field_0xC;
    }
    float segment = fn_80016FB8();
    toEnd += segment * fraction;
    bool flip = (direction == 1) ^ (distance < 0.0f);
    bool towardsStart = flip ^ field_0x54;
    if (!towardsStart) {
        toEnd = data->field_0x24->length - toEnd;
    }
    float limit = fn_8000A980(distance);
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
                    *out = fn_800169F8(&data->fn_8001974C(0)->position);
                }
                return joints;
            }
            if (out != 0) {
                *out = fn_800169F8(&data->fn_8001974C(data->GetPointCount() - 1)->position);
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
