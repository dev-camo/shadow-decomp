#include "Game/PathCtrl.h"
#include "Game/SharedConstants.h"
#include <cmath>
#include <cstring>
#include "Game/UnkWorld_80021B08.h"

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
    UnkPathManager_8001B494::Instance()->m_links.remove(this);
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

namespace SonicteamUSA {
namespace System {

UnkJointPathList_80019910::~UnkJointPathList_80019910() {}

} // namespace System
} // namespace SonicteamUSA

namespace SonicteamUSA {
namespace System {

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
