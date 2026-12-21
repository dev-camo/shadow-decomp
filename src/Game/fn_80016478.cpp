#include "Game/PathCtrl.h"
#include "Game/SharedConstants.h"
#include <cmath>
#include <cstring>
#include "Game/UnkWorld_80021B08.h"

std::list<SonicteamUSA::System::JointPathData> *fn_80016478(SonicteamUSA::System::PathCtrl *path,
                                                            int direction, Fn8040Vector3 *out,
                                                            float distance) {
    using namespace SonicteamUSA::System;
    PathData *data = path->fn_80016B48();
    if (data == 0) {
        return 0;
    }
    float travelled = data->field_0x28[path->fn_80016AAC()];
    float fraction;
    if (path->field_0x54) {
        fraction = 1.0f - path->field_0xC;
    } else {
        fraction = path->field_0xC;
    }
    travelled = path->fn_80016FB8() * fraction + travelled;
    bool flip = (direction == 1) ^ (distance < 0.0f);
    bool towardsStart = flip ^ path->field_0x54;
    if (!towardsStart) {
        travelled = data->field_0x24->length - travelled;
    }
    float limit = fn_8000A980(distance);
    while (travelled <= limit) {
        std::list<JointPathData> *joints;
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
                *out = fn_800169F8(&data->fn_8001974C(data->field_0x24->count - 1)->position);
            }
            return joints;
        }
        if (joints->size() == 1) {
            JointPathData *joint = &joints->front();
            if (joint->m_data.expired()) {
                return 0;
            }
            data = joint->m_data.lock().get();
            travelled += data->field_0x24->length;
            towardsStart = towardsStart ^ joint->field_0x15;
        } else {
            return 0;
        }
    }
    return 0;
}

SonicteamUSA::System::UnkJointPathList_80019910 *fn_80016BB4(SonicteamUSA::System::PathCtrl *path,
                                                             float distance, int direction,
                                                             Fn8040Vector3 *out) {
    using namespace SonicteamUSA::System;
    PathData *data = path->fn_80016B48();
    if (data == 0) {
        return 0;
    }
    std::list<JointPathData> *joints = fn_80016478(path, direction, out, distance);
    if (joints == 0) {
        return 0;
    }
    UnkJointPathList_80019910 *result = new UnkJointPathList_80019910;
    for (std::list<JointPathData>::iterator it = joints->begin(); it != joints->end(); it++) {
        result->push_back(*it);
    }
    JointPathData *first = &joints->front();
    if (first->m_data.expired()) {
        return 0;
    }
    PathData *next = first->m_data.lock().get();
    std::list<JointPathData> *nextJoints;
    if (first->field_0x14) {
        nextJoints = &next->field_0x34;
    } else {
        nextJoints = &next->field_0x40;
    }
    for (std::list<JointPathData>::iterator it = nextJoints->begin(); it != nextJoints->end();
         it++) {
        if (!it->m_data.expired() && it->m_data.lock().get() == data) {
            result->push_back(*it);
        }
    }
    return result;
}

void fn_80018F1C(SonicteamUSA::System::JointPathData *joint, SonicteamUSA::System::PathCtrl *path,
                 int *outDir) {
    using namespace SonicteamUSA::System;
    PathCtrl target;
    target.m_data = joint->m_data;
    if (joint->field_0x14) {
        target.fn_8001725C(0, true);
        *outDir = 0;
    } else {
        if (joint->m_data.expired()) {
            return;
        }
        target.fn_8001725C(joint->m_data.lock()->field_0x24->count - 1, true);
        *outDir = 1;
    }
    *path = target;
}

void fn_800193B8(Fn8040Matrix34 *matrix, const UnkRotation3 *rotation, int order) {
    bool rotated = false;
    switch (order) {
    case 0:
        if (rotation->z != 0.0f) {
            *matrix = fn_8040B0C0(rotation->z);
            rotated = true;
        }
        if (rotation->y != 0.0f) {
            if (rotated) {
                *matrix *= fn_8040B138(rotation->y);
            } else {
                *matrix = fn_8040B138(rotation->y);
            }
            rotated = true;
        }
        if (rotation->x != 0.0f) {
            if (rotated) {
                *matrix *= fn_8040B1B0(rotation->x);
            } else {
                *matrix = fn_8040B1B0(rotation->x);
            }
            rotated = true;
        }
        if (!rotated) {
            *matrix = lbl_805E0720;
        }
        break;
    case 1:
        if (rotation->z != 0.0f) {
            *matrix = fn_8040B0C0(rotation->z);
            rotated = true;
        }
        if (rotation->x != 0.0f) {
            if (rotated) {
                *matrix *= fn_8040B1B0(rotation->x);
            } else {
                *matrix = fn_8040B1B0(rotation->x);
            }
            rotated = true;
        }
        if (rotation->y != 0.0f) {
            if (rotated) {
                *matrix *= fn_8040B138(rotation->y);
            } else {
                *matrix = fn_8040B138(rotation->y);
            }
            rotated = true;
        }
        if (!rotated) {
            *matrix = lbl_805E0720;
        }
        break;
    case 2:
        if (rotation->y != 0.0f) {
            *matrix = fn_8040B138(rotation->y);
            rotated = true;
        }
        if (rotation->x != 0.0f) {
            if (rotated) {
                *matrix *= fn_8040B1B0(rotation->x);
            } else {
                *matrix = fn_8040B1B0(rotation->x);
            }
            rotated = true;
        }
        if (rotation->z != 0.0f) {
            if (rotated) {
                *matrix *= fn_8040B0C0(rotation->z);
            } else {
                *matrix = fn_8040B0C0(rotation->z);
            }
            rotated = true;
        }
        if (!rotated) {
            *matrix = lbl_805E0720;
        }
        break;
    }
}

void SonicteamUSA::System::UnkPathLink_80017E2C::fn_80019AFC(boost::shared_ptr<PathData> data,
                                                             JointPathData &joint, bool atStart) {
    PathCtrl path;
    path.m_data = data;
    if (atStart) {
        path.fn_8001725C(0, true);
    } else {
        path.fn_8001725C(data->field_0x24->count - 1, true);
    }
    UnkRotation3 from = path.fn_80018434(0, 0);
    if (!atStart) {
        /* Seen from the path's end the heading is turned round, kept within -pi to pi. */
        from.y += lbl_805FAD38;
        if (from.y > lbl_805FAD38) {
            from.y -= 2.0f * lbl_805FAD38;
        }
    }
    path.m_data = joint.m_data;
    path.field_0xC = 0.0f;
    u8 reversed = !atStart;
    if (reversed ^ joint.field_0x15) {
        path.fn_8001725C(0, true);
    } else {
        path.fn_8001725C(path.m_data.lock()->field_0x24->count - 1, true);
    }
    UnkRotation3 to = path.fn_80018434(0, 0);
    if (reversed ^ joint.field_0x15) {
        to.y += lbl_805FAD38;
        if (to.y > lbl_805FAD38) {
            to.y -= 2.0f * lbl_805FAD38;
        }
    }
    /* Undo the first path's rotation, then apply the joined path's. */
    Fn8040Matrix34 matrix;
    matrix = fn_8040B138(-from.y);
    matrix *= fn_8040B1B0(-from.x);
    matrix *= fn_8040B0C0(-from.z);
    matrix *= fn_8040B0C0(to.z);
    matrix *= fn_8040B1B0(to.x);
    matrix *= fn_8040B138(to.y);
    fn_800493C4(&joint.rot, &matrix);
}

void SonicteamUSA::System::UnkPathLink_80017E2C::fn_8001A058() {
    float distance = 0.0f;
    for (std::list<boost::shared_ptr<PathData> >::iterator it = paths.begin(); it != paths.end();
         it++) {
        PathData *data = it->get();
        data->startDistance = distance;
        distance += data->field_0x24->length;
    }
}

void SonicteamUSA::System::UnkPathLink_80017E2C::fn_80019E2C() {
    for (std::list<boost::shared_ptr<PathData> >::iterator it = paths.begin(); it != paths.end();
         it++) {
        boost::shared_ptr<PathData> data = *it;
        for (std::list<JointPathData>::iterator joint = data->field_0x34.begin();
             joint != data->field_0x34.end(); joint++) {
            fn_80019AFC(data, *joint, true);
        }
        for (std::list<JointPathData>::iterator joint = data->field_0x40.begin();
             joint != data->field_0x40.end(); joint++) {
            fn_80019AFC(data, *joint, false);
        }
    }
}

SonicteamUSA::System::UnkPathLink_80017E2C::~UnkPathLink_80017E2C() {
    UnkCollisionSingleton_8001B494::Instance()->remove(this);
}

void SonicteamUSA::System::fn_8001AE40(std::list<JointPathData> &joints,
                                       const boost::weak_ptr<PathData> &path, bool field_0x14,
                                       bool field_0x15) {
    JointPathData joint;
    joint.m_data = path;
    joint.field_0x14 = field_0x14;
    joint.field_0x15 = field_0x15;
    joints.push_back(joint);
}

void SonicteamUSA::System::UnkPathLink_80017E2C::fn_8001A830(boost::shared_ptr<PathData> from,
                                                             boost::shared_ptr<PathData> to,
                                                             bool fromStart, bool toStart) {
    if (fromStart) {
        if (from->field_0x34.size() != 0) {
            field_0x38 = 1;
        }
        bool toLinked = true;
        if (to->field_0x34.size() == 0 && to->field_0x40.size() == 0) {
            toLinked = false;
        }
        if (toStart) {
            fn_8001AE40(to->field_0x34, boost::weak_ptr<PathData>(from), true, toStart);
            fn_8001AE40(from->field_0x34, boost::weak_ptr<PathData>(to), true, toStart);
        } else {
            fn_8001AE40(to->field_0x40, boost::weak_ptr<PathData>(from), true, false);
            fn_8001AE40(from->field_0x34, boost::weak_ptr<PathData>(to), false, false);
        }
        if (toLinked) {
            UnkPathLink_80017E2C *other = to->field_0x4C;
            if (other != this) {
                if (field_0x1C.lock().get() == from.get()) {
                    field_0x1C = other->field_0x1C;
                }
                field_0x0 += other->field_0x0;
                paths.merge(other->paths);
                for (std::list<boost::shared_ptr<PathData> >::iterator it = paths.begin();
                     it != paths.end(); it++) {
                    (*it)->field_0x4C = this;
                }
                other->field_0x1C.reset();
                other->field_0x24.reset();
                delete other;
            }
        } else {
            field_0x0 += to->field_0x24->length;
            to->field_0x4C = this;
            paths.push_back(to);
            if (field_0x1C.lock().get() == from.get()) {
                field_0x1C = to;
            }
        }
    } else {
        if (from->field_0x40.size() != 0) {
            field_0x38 = 1;
        }
        bool toLinked = true;
        if (to->field_0x34.size() == 0 && to->field_0x40.size() == 0) {
            toLinked = false;
        }
        /* Original behaviour (USA 0x8001A830, Japan 0x8001A830, PAL 0x8001A830): unlike the
         * fromStart branch above, the !fromStart branch appends to to->field_0x40 when toStart
         * is true and to->field_0x34 when toStart is false (unexplained whether an original
         * quirk or whether field_0x34/field_0x40 are not simply start/end lists). */
        if (toStart) {
            fn_8001AE40(to->field_0x40, boost::weak_ptr<PathData>(from), false, toStart);
            fn_8001AE40(from->field_0x40, boost::weak_ptr<PathData>(to), false, toStart);
        } else {
            fn_8001AE40(to->field_0x34, boost::weak_ptr<PathData>(from), false, false);
            fn_8001AE40(from->field_0x40, boost::weak_ptr<PathData>(to), true, false);
        }
        if (toLinked) {
            UnkPathLink_80017E2C *other = to->field_0x4C;
            if (other != this) {
                if (field_0x24.lock().get() == from.get()) {
                    field_0x24 = other->field_0x24;
                }
                field_0x0 += other->field_0x0;
                paths.merge(other->paths);
                for (std::list<boost::shared_ptr<PathData> >::iterator it = paths.begin();
                     it != paths.end(); it++) {
                    (*it)->field_0x4C = this;
                }
                other->field_0x1C.reset();
                other->field_0x24.reset();
                delete other;
            }
        } else {
            field_0x0 += to->field_0x24->length;
            to->field_0x4C = this;
            paths.push_back(to);
            if (field_0x24.lock().get() == from.get()) {
                field_0x24 = to;
            }
        }
    }
    if (to->boxLow.x < boxLow.x) {
        boxLow.x = to->boxLow.x;
    }
    if (to->boxLow.y < boxLow.y) {
        boxLow.y = to->boxLow.y;
    }
    if (to->boxLow.z < boxLow.z) {
        boxLow.z = to->boxLow.z;
    }
    if (boxHigh.x < to->boxHigh.x) {
        boxHigh.x = to->boxHigh.x;
    }
    if (boxHigh.y < to->boxHigh.y) {
        boxHigh.y = to->boxHigh.y;
    }
    if (boxHigh.z < to->boxHigh.z) {
        boxHigh.z = to->boxHigh.z;
    }
}

/* The squared distance between two path points. */
static inline float
fn_8001AF0C_distanceSquared(const SonicteamUSA::System::UnkPathPoint_8001974C *a,
                            const SonicteamUSA::System::UnkPathPoint_8001974C *b) {
    float dx = a->position.x - b->position.x;
    float dy = a->position.y - b->position.y;
    float dz = a->position.z - b->position.z;
    return dx * dx + dy * dy + dz * dz;
}

bool SonicteamUSA::System::UnkPathLink_80017E2C::fn_8001AF0C(boost::shared_ptr<PathData> path) {
    UnkPathPoints_80016AAC *points = path->field_0x24;
    UnkPathPoint_8001974C *first = path->fn_8001974C(0);
    UnkPathPoint_8001974C *last = path->fn_8001974C(points->count - 1);
    for (std::list<boost::shared_ptr<PathData> >::iterator it = paths.begin(); it != paths.end();
         it++) {
        if (path.get() != it->get()) {
            boost::shared_ptr<PathData> other = *it;
            UnkPathPoints_80016AAC *otherPoints = other->field_0x24;
            if (!other->field_0x51) {
                UnkPathPoint_8001974C *start = other->fn_8001974C(0);
                if (fn_8001AF0C_distanceSquared(start, first) <= 1.0f) {
                    fn_8001A830(other, path, true, true);
                }
                if (fn_8001AF0C_distanceSquared(start, last) <= 1.0f) {
                    fn_8001A830(other, path, true, false);
                }
            }
            if (!other->field_0x52) {
                UnkPathPoint_8001974C *end = other->fn_8001974C(otherPoints->count - 1);
                if (fn_8001AF0C_distanceSquared(end, first) <= 1.0f) {
                    fn_8001A830(other, path, false, false);
                }
                if (fn_8001AF0C_distanceSquared(end, last) <= 1.0f) {
                    fn_8001A830(other, path, false, true);
                }
            }
        }
    }
    bool joined = false;
    if (path->field_0x34.size() != 0 || path->field_0x40.size() != 0) {
        joined = true;
    }
    return joined;
}

bool SonicteamUSA::System::UnkPathLink_80017E2C::fn_8001A0EC(PathCtrl *path,
                                                             const Fn8040Vector3 *pos,
                                                             const Fn8040Vector3 *dir, int *outDir,
                                                             float radius) {
    using namespace SonicteamUSA::System;
    boost::shared_ptr<PathData> best;
    float bestFraction = 0.0f;
    int bestSegment = 0;
    UnkPathLink_80017E2C *link = path->fn_80017DBC();
    /* -1 means no limit: the limit then shrinks to each closer hit. */
    float limit = radius * radius;
    if (limit == 0.0f) {
        limit = -1.0f;
    }
    if (link != 0) {
        if (limit == -1.0f ||
            (link->boxLow.x - radius <= pos->x && link->boxLow.y - radius <= pos->y &&
             link->boxLow.z - radius <= pos->z && pos->x <= link->boxHigh.x + radius &&
             pos->y <= link->boxHigh.y + radius && pos->z <= link->boxHigh.z + radius)) {
            for (std::list<boost::shared_ptr<PathData> >::iterator it = paths.begin();
                 it != paths.end(); it++) {
                boost::shared_ptr<PathData> data = *it;
                if (limit == -1.0f ||
                    (data->boxLow.x - radius <= pos->x && data->boxLow.y - radius <= pos->y &&
                     data->boxLow.z - radius <= pos->z && pos->x <= data->boxHigh.x + radius &&
                     pos->y <= data->boxHigh.y + radius && pos->z <= data->boxHigh.z + radius)) {
                    UnkPathPoints_80016AAC *points = data->field_0x24;
                    for (int i = 0; i < points->count - 1; i++) {
                        UnkPathPoint_8001974C *start = &points->points[i];
                        UnkPathPoint_8001974C *end = &points->points[i + 1];
                        if (limit != -1.0f) {
                            u32 lower = start->field_0x1C;
                            if (lower & 1) {
                                if (!(end->position.x - radius <= pos->x &&
                                      pos->x <= start->position.x + radius)) {
                                    continue;
                                }
                            } else if (!(start->position.x - radius <= pos->x &&
                                         pos->x <= end->position.x + radius)) {
                                continue;
                            }
                            if (lower & 2) {
                                if (!(end->position.y - radius <= pos->y &&
                                      pos->y <= start->position.y + radius)) {
                                    continue;
                                }
                            } else if (!(start->position.y - radius <= pos->y &&
                                         pos->y <= end->position.y + radius)) {
                                continue;
                            }
                            if (lower & 4) {
                                if (!(end->position.z - radius <= pos->z &&
                                      pos->z <= start->position.z + radius)) {
                                    continue;
                                }
                            } else if (!(start->position.z - radius <= pos->z &&
                                         pos->z <= end->position.z + radius)) {
                                continue;
                            }
                        }
                        Fn8040Vector3 segment(end->position.x - start->position.x,
                                              end->position.y - start->position.y,
                                              end->position.z - start->position.z);
                        Fn8040Vector3 offset(pos->x - start->position.x, pos->y - start->position.y,
                                             pos->z - start->position.z);
                        float fraction = fn_8040CF90(offset, segment);
                        float lengthSquared = fn_8040CF90(segment, segment);
                        if (0.0f <= fraction && fraction <= lengthSquared) {
                            fraction /= lengthSquared;
                            Fn8040Vector3 nearest(segment.x * fraction + start->position.x,
                                                  segment.y * fraction + start->position.y,
                                                  segment.z * fraction + start->position.z);
                            float distance = fn_8040D180(*pos, nearest);
                            if (limit == -1.0f || distance <= limit) {
                                best = data;
                                bestFraction = fraction;
                                bestSegment = i;
                                if (limit == -1.0f) {
                                    radius = std::sqrt(distance);
                                }
                                limit = distance;
                            }
                        } else if (fraction < 0.0f) {
                            Fn8040Vector3 toStart(start->position.x - pos->x,
                                                  start->position.y - pos->y,
                                                  start->position.z - pos->z);
                            float distance = fn_8040CF2C(toStart);
                            if (limit == -1.0f || distance <= limit) {
                                best = data;
                                bestSegment = i;
                                bestFraction = 0.0f;
                                if (limit == -1.0f) {
                                    radius = std::sqrt(distance);
                                }
                                limit = distance;
                            }
                        } else if (i == points->count - 2) {
                            Fn8040Vector3 toEnd(end->position.x - pos->x, end->position.y - pos->y,
                                                end->position.z - pos->z);
                            float distance = fn_8040CF2C(toEnd);
                            if (limit == -1.0f || distance <= limit) {
                                best = data;
                                bestSegment = i;
                                bestFraction = 1.0f;
                                if (limit == -1.0f) {
                                    radius = std::sqrt(distance);
                                }
                                limit = distance;
                            }
                        }
                    }
                }
            }
            if (best) {
                path->m_data = best;
                path->field_0x8 = bestSegment;
                path->field_0xC = bestFraction;
                bool hasDirection = dir->x != lbl_805E07A0.x || dir->y != lbl_805E07A0.y ||
                                    dir->z != lbl_805E07A0.z;
                if (hasDirection && outDir != 0) {
                    UnkPathPoint_8001974C *start = &best->field_0x24->points[bestSegment];
                    UnkPathPoint_8001974C *end = &best->field_0x24->points[bestSegment + 1];
                    Fn8040Vector3 segment(end->position.x - start->position.x,
                                          end->position.y - start->position.y,
                                          end->position.z - start->position.z);
                    if (fn_8040CF90(segment, *dir) >= 0.0f) {
                        *outDir = 0;
                    } else {
                        *outDir = 1;
                    }
                }
                return true;
            }
            return false;
        }
    }
    return false;
}

Fn8040Vector3 fn_800169F8(const RwV3d *vector) {
    Fn8040Vector3 result(vector->x, vector->y, vector->z);
    return result;
}

namespace SonicteamUSA {
namespace System {

UnkJointPathList_80019910::~UnkJointPathList_80019910() {}

float PathCtrl::fn_80016FB8() {
    PathData *data = fn_80016B48();
    if (data == 0) {
        return 0.0f;
    }
    int index = fn_80016AAC();
    PathData *current = fn_80016B48();
    if (fn_80016AAC() == current->field_0x24->count - 1) {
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
    return data->field_0x24->points[data->fn_80017094(index, field_0x54)].segmentLength;
}

} // namespace System
} // namespace SonicteamUSA

int SonicteamUSA::System::PathData::fn_80017094(int index, u8 reversed) {
    if (reversed) {
        return field_0x24->count - 2 - index;
    }
    return index;
}

namespace SonicteamUSA {
namespace System {

u32 PathCtrl::fn_80016AAC() {
    PathData *data = fn_80016B48();
    if (data == 0) {
        return 0;
    }
    if (field_0x54 && field_0x8 == data->field_0x24->count - 1) {
        field_0x8 = field_0x8 - 1;
        field_0xC = 1.0f;
    }
    if (field_0x54) {
        return data->field_0x24->count - 1 - field_0x8 - 1;
    }
    return field_0x8;
}

PathData *PathCtrl::fn_80016B48() const {
    return m_data.expired() ? 0 : m_data.lock().get();
}

UnkPathLink_80017E2C *PathCtrl::fn_80017DBC() const {
    return m_data.expired() ? 0 : m_data.lock()->field_0x4C;
}

boost::weak_ptr<PathData> PathCtrl::fn_800176FC(u8 *flag) {
    if (field_0x10 != fn_80016B48()) {
        field_0x10 = fn_80016B48();
        /* The original tests each list twice (at most one joint, then none); the redundant
         * first test is kept because the bytes branch on both. */
        if (field_0x10->field_0x34.size() <= 1 && field_0x10->field_0x34.size() == 0) {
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

boost::weak_ptr<PathData> PathCtrl::fn_80017B88(u8 *flag) {
    if (field_0x10 != fn_80016B48()) {
        field_0x10 = fn_80016B48();
        /* The second list is tested twice (at most one joint, then none); the redundant first
         * test is kept because the bytes branch on both. */
        if (field_0x10->field_0x34.size() > 1) {
            field_0x14.m_data.reset();
        } else {
            field_0x14 = field_0x10->field_0x34.front();
        }
        if (field_0x10->field_0x40.size() <= 1 && field_0x10->field_0x40.size() == 0) {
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

JointPathData *UnkBranchCallback_80018838::fn_80017954(BranchCallBackParam &param) {
    if (function.empty()) {
        return 0;
    }
    return function(param);
}

bool UnkBranchCallback_80018838::fn_80017988() const {
    return fn_800179A8();
}

bool UnkBranchCallback_80018838::fn_800179A8() const {
    return !function.empty();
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
            fn_8001725C(nextData->field_0x24->count - 2, false);
            return false;
        }
        field_0xC = field_0x54 ? 1.0f : 0.0f;
        if (field_0x54) {
            field_0x8 = fn_80016B48()->field_0x24->count - 1;
        } else {
            field_0x8 = 0;
        }
        return true;
    }
    field_0xC = field_0x54 ? 0.0f : 1.0f;
    fn_8001725C(fn_80016AAC() - 1, false);
    return false;
}

void PathCtrl::fn_8001725C(int index, bool stayOnPath) {
    PathData *data = fn_80016B48();
    if (data == 0) {
        return;
    }
    /* Matching workaround: `index` is `int` and `count` is declared `s32`, so a direct equality
     * emits signed `cmpw`; the original emits unsigned `cmplw r29, r0` at USA 0x8001729C. Revisit
     * if `count` or `index` is proven unsigned across all consumers and retyped in `PathCtrl.h`. */
    if (field_0x54 && static_cast<u32>(index) == static_cast<u32>(data->field_0x24->count - 1)) {
        if (data->field_0x40.size() != 0 && !stayOnPath) {
            u8 reversed;
            m_data = fn_80017B48(&reversed);
            field_0x54 = field_0x54 ^ reversed;
            fn_8001725C(0, false);
            return;
        }
        field_0xC = 0.0f;
        index = index - 1;
    }
    field_0x8 = field_0x54 ? (data->field_0x24->count - 2 - index) : index;
}

boost::weak_ptr<PathData> PathCtrl::fn_80017D7C(u8 *flag) {
    if (field_0x54) {
        return fn_800176FC(flag);
    }
    return fn_80017B88(flag);
}

boost::weak_ptr<PathData> PathCtrl::fn_80017B48(u8 *flag) {
    if (field_0x54) {
        return fn_80017B88(flag);
    }
    return fn_800176FC(flag);
}

bool PathCtrl::fn_800174C4() {
    PathData *data = fn_80016B48();
    if (data == 0) {
        return true;
    }
    u32 index = fn_80016AAC();
    if (index == fn_80016B48()->field_0x24->count - 2 ||
        index == fn_80016B48()->field_0x24->count - 1) {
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
            field_0x8 = fn_80016B48()->field_0x24->count - 1;
        }
        return true;
    }
    field_0xC = field_0x54 ? 1.0f : 0.0f;
    int nextIndex = data->fn_800176B4(field_0x8, field_0x54) + 1;
    field_0x8 = data->fn_800176D8(nextIndex, field_0x54);
    return false;
}

int PathData::fn_800176B4(int index, u8 reversed) {
    if (reversed) {
        return field_0x24->count - 1 - index;
    }
    return index;
}

int PathData::fn_800176D8(int index, u8 reversed) {
    if (reversed) {
        return field_0x24->count - 1 - index;
    }
    return index;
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
                return field_0x8 == data->field_0x24->count - 1;
            }
        } else {
            if (field_0x54) {
                return field_0x8 == 0;
            }
            return field_0x8 == data->field_0x24->count - 1;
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
                return field_0x8 == data->field_0x24->count - 2;
            }
        } else {
            if (field_0x54) {
                return field_0x8 == 1;
            }
            return field_0x8 == data->field_0x24->count - 2;
        }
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
                    return field_0x8 == data->field_0x24->count - 1;
                }
                return field_0x8 == 0;
            }
        } else {
            if (field_0x54) {
                return field_0x8 == data->field_0x24->count - 1;
            }
            return field_0x8 == 0;
        }
    }
    return false;
}

bool PathCtrl::fn_80018150(const Fn8040Vector3 *pos, const Fn8040Vector3 *dir, int *outDir,
                           float radius) {
    UnkPathLink_80017E2C *link = fn_80017DBC();
    if (link != 0) {
        return link->fn_8001A0EC(this, pos, dir, outDir, radius);
    }
    return false;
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
        field_0x8 = data->field_0x24->count - 1;
        field_0xC = 0.0f;
    }
}

boost::shared_ptr<PathData> PathCtrl::fn_800182D8() const {
    return m_data.lock();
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

Fn8040Vector3 PathCtrl::fn_80018634() {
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
    Fn8040Vector3 start = fn_800169F8(&data->field_0x24->points[field_0x8].position);
    Fn8040Vector3 end = fn_800169F8(&data->field_0x24->points[field_0x8 + 1].position);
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

u32 JointPathData::fn_80019320() const {
    return m_data.expired() ? 0 : m_data.lock()->field_0x0;
}

void PathData::fn_80019684() {
    field_0x28.assign(field_0x24->count, 0.0f);
    float distance = 0.0f;
    for (int i = 0; i < field_0x24->count; i++) {
        field_0x28[i] = distance;
        if (i == field_0x24->count - 1) {
            break;
        }
        distance += field_0x24->points[i].segmentLength;
    }
}

PathCtrl::~PathCtrl() {
    fn_80017DBC();
}

PathCtrl::PathCtrl() : field_0x8(0), field_0xC(0.0f), field_0x10(0), field_0x50(0), field_0x54(0) {}

} // namespace System
} // namespace SonicteamUSA

SonicteamUSA::System::PathData::PathData(UnkPathPoints_80016AAC *points, u8 ownsPoints)
    : field_0x0(points->field_0xC), field_0x4(points->field_0x1C),
      boxHigh(fn_800169F8(&points->field_0x10)), boxLow(fn_800169F8(&points->field_0x20)),
      field_0x24(points), field_0x4C(0), field_0x50(ownsPoints), field_0x51(0), field_0x52(0) {}

SonicteamUSA::System::PathData::~PathData() {
    if (field_0x50) {
        fn_80049B34(field_0x24);
    }
}

void *SonicteamUSA::System::PathData::operator new(size_t size) {
    return fn_80049B90(size, 2);
}

void *SonicteamUSA::System::UnkPathLink_80017E2C::operator new(size_t size) {
    return fn_80049B90(size, 2);
}

SonicteamUSA::System::UnkPathLink_80017E2C::UnkPathLink_80017E2C(boost::shared_ptr<PathData> path)
    : field_0x0(path->field_0x24->length), boxHigh(path->boxHigh), boxLow(path->boxLow),
      field_0x1C(path), field_0x24(path) {
    field_0x38 = 0;
    path->field_0x4C = this;
    paths.push_back(path);
    if (path->field_0x24->name != 0) {
        strncpy(name, path->field_0x24->name, sizeof(name) - 1);
        name[sizeof(name) - 1] = 0;
    }
}
