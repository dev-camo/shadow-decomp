/* The path data and the link records that join them (USA (GUPE8P) 0x80018F1C-0x8001C4F8; the
 * original filename is unknown). Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
/* <vector> is first: the out-of-class members of vector (USA 0x8001BB68) come before those of list
 * (0x8001BD24), and GC/2.7 emits them in the order in which the class templates are defined.
 * List's two member templates (0x8001B83C, 0x8001B960) stand in front of both. */
#include <vector>
#include "Game/PathCtrl.h"
#include "Game/SharedConstants.h"
#include <cmath>
#include <cstring>
#include "Game/UnkWorld_80021B08.h"
/* Matching workaround: no function of this file uses the next four headers. The file's .sbss has
 * the static pointers of their singletons, in the reverse of this order (USA
 * 0x805EE014-0x805EE024), and the flag of the sound manager's static object (0x805EE010), whose
 * .bss copy is here as well (0x80570B74). Revisit if a header that brings them is found. */
#include "Game/UnkManager_80079808.h"
#include "Game/UnkObject_800B74B4.h"
#include "Game/UnkSoundManagerUser.h"
#include "Game/UnkObject_800BB74C.h"

Plane lbl_80570B50(lbl_805E07A0, lbl_805E07A0);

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

SonicteamUSA::System::UnkPathLink_80017E2C::~UnkPathLink_80017E2C() {
    UnkPathManager_8001B494::Instance()->m_links.remove(this);
}

bool SonicteamUSA::System::UnkPathLink_80017E2C::fn_8001AF0C(boost::shared_ptr<PathData> path) {
    const UnkPathPoints_80016AAC *points = path->field_0x24;
    const RwV3d *first = &path->fn_8001974C(0)->position;
    const RwV3d *last = &path->fn_8001974C(points->count - 1)->position;
    for (std::list<boost::shared_ptr<PathData> >::iterator it = paths.begin(); it != paths.end();
         it++) {
        if (path.get() != it->get()) {
            boost::shared_ptr<PathData> other = *it;
            /* Matching workaround: the variable of the path's points serves for the other path's,
             * too. The original keeps both in r26 (USA 0x8001AF2C, 0x8001AF88). With a second
             * variable, in the loop or below the first one, the first pointer goes into r27; only
             * above it, at the head of the function, does the second one give the same code.
             * Reading either count through GetPointCount() changes the function's size. Revisit
             * when the original's form is known. */
            points = other->field_0x24;
            if (!other->field_0x51) {
                const RwV3d *start = &other->fn_8001974C(0)->position;
                if ((start->x - first->x) * (start->x - first->x) +
                        (start->y - first->y) * (start->y - first->y) +
                        (start->z - first->z) * (start->z - first->z) <=
                    1.0f) {
                    fn_8001A830(other, path, true, true);
                }
                if ((start->x - last->x) * (start->x - last->x) +
                        (start->y - last->y) * (start->y - last->y) +
                        (start->z - last->z) * (start->z - last->z) <=
                    1.0f) {
                    fn_8001A830(other, path, true, false);
                }
            }
            if (!other->field_0x52) {
                const RwV3d *end = &other->fn_8001974C(points->count - 1)->position;
                if ((end->x - first->x) * (end->x - first->x) +
                        (end->y - first->y) * (end->y - first->y) +
                        (end->z - first->z) * (end->z - first->z) <=
                    1.0f) {
                    fn_8001A830(other, path, false, false);
                }
                if ((end->x - last->x) * (end->x - last->x) +
                        (end->y - last->y) * (end->y - last->y) +
                        (end->z - last->z) * (end->z - last->z) <=
                    1.0f) {
                    fn_8001A830(other, path, false, true);
                }
            }
        }
    }
    return path->field_0x34.size() != 0 || path->field_0x40.size() != 0;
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
            to->field_0x34.fn_8001AE40(from, true, toStart);
            from->field_0x34.fn_8001AE40(to, true, toStart);
        } else {
            to->field_0x40.fn_8001AE40(from, true, false);
            from->field_0x34.fn_8001AE40(to, false, false);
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
            to->field_0x40.fn_8001AE40(from, false, toStart);
            from->field_0x40.fn_8001AE40(to, false, toStart);
        } else {
            to->field_0x34.fn_8001AE40(from, false, false);
            from->field_0x40.fn_8001AE40(to, true, false);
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

bool SonicteamUSA::System::UnkPathLink_80017E2C::fn_8001A0EC(PathCtrl *path, const Vector3 *pos,
                                                             const Vector3 *dir, int *outDir,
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
                    const UnkPathPoints_80016AAC *points = data->field_0x24;
                    for (int i = 0; i < points->count - 1; i++) {
                        UnkPathPoint_8001974C *start = &points->points[i];
                        UnkPathPoint_8001974C *end = &points->points[i + 1];
                        if (limit != -1.0f) {
                            u32 lower = start->field_0x1C;
                            if (lower & UnkPathPoint_8001974C::kLowerX) {
                                if (!(end->position.x - radius <= pos->x &&
                                      pos->x <= start->position.x + radius)) {
                                    continue;
                                }
                            } else if (!(start->position.x - radius <= pos->x &&
                                         pos->x <= end->position.x + radius)) {
                                continue;
                            }
                            if (lower & UnkPathPoint_8001974C::kLowerY) {
                                if (!(end->position.y - radius <= pos->y &&
                                      pos->y <= start->position.y + radius)) {
                                    continue;
                                }
                            } else if (!(start->position.y - radius <= pos->y &&
                                         pos->y <= end->position.y + radius)) {
                                continue;
                            }
                            if (lower & UnkPathPoint_8001974C::kLowerZ) {
                                if (!(end->position.z - radius <= pos->z &&
                                      pos->z <= start->position.z + radius)) {
                                    continue;
                                }
                            } else if (!(start->position.z - radius <= pos->z &&
                                         pos->z <= end->position.z + radius)) {
                                continue;
                            }
                        }
                        Vector3 segment(end->position.x - start->position.x,
                                        end->position.y - start->position.y,
                                        end->position.z - start->position.z);
                        Vector3 offset(pos->x - start->position.x, pos->y - start->position.y,
                                       pos->z - start->position.z);
                        float fraction = Dot(offset, segment);
                        float lengthSquared = Dot(segment, segment);
                        if (0.0f <= fraction && fraction <= lengthSquared) {
                            fraction /= lengthSquared;
                            Vector3 nearest(segment.x * fraction + start->position.x,
                                            segment.y * fraction + start->position.y,
                                            segment.z * fraction + start->position.z);
                            float distance = DistanceSquared(*pos, nearest);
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
                            Vector3 toStart(start->position.x - pos->x, start->position.y - pos->y,
                                            start->position.z - pos->z);
                            float distance = toStart.LengthSquared();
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
                            Vector3 toEnd(end->position.x - pos->x, end->position.y - pos->y,
                                          end->position.z - pos->z);
                            float distance = toEnd.LengthSquared();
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
        }
        if (best) {
            path->m_data = best;
            path->field_0x8 = bestSegment;
            path->field_0xC = bestFraction;
            bool hasDirection =
                dir->x != lbl_805E07A0.x || dir->y != lbl_805E07A0.y || dir->z != lbl_805E07A0.z;
            if (hasDirection && outDir != 0) {
                UnkPathPoint_8001974C *start = &best->field_0x24->points[bestSegment];
                UnkPathPoint_8001974C *end = &best->field_0x24->points[bestSegment + 1];
                Vector3 segment(end->position.x - start->position.x,
                                end->position.y - start->position.y,
                                end->position.z - start->position.z);
                if (Dot(segment, *dir) >= 0.0f) {
                    *outDir = 0;
                } else {
                    *outDir = 1;
                }
            }
            return true;
        }
        return false;
    }
    return false;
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
        std::list<JointPathData>::iterator joint;
        for (joint = data->field_0x34.begin(); joint != data->field_0x34.end(); joint++) {
            fn_80019AFC(data, *joint, true);
        }
        for (joint = data->field_0x40.begin(); joint != data->field_0x40.end(); joint++) {
            fn_80019AFC(data, *joint, false);
        }
    }
}

void SonicteamUSA::System::UnkPathLink_80017E2C::fn_80019AFC(boost::shared_ptr<PathData> data,
                                                             JointPathData &joint, bool atStart) {
    PathCtrl path;
    path.m_data = data;
    if (atStart) {
        path.fn_8001725C(0, true);
    } else {
        path.fn_8001725C(data->GetPointCount() - 1, true);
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
        path.fn_8001725C(path.m_data.lock()->GetPointCount() - 1, true);
    }
    UnkRotation3 to = path.fn_80018434(0, 0);
    if (reversed ^ joint.field_0x15) {
        to.y += lbl_805FAD38;
        if (to.y > lbl_805FAD38) {
            to.y -= 2.0f * lbl_805FAD38;
        }
    }
    /* Undo the first path's rotation, then apply the joined path's. */
    Matrix34 matrix;
    matrix = Matrix34::RotationY(-from.y);
    matrix *= Matrix34::RotationX(-from.x);
    matrix *= Matrix34::RotationZ(-from.z);
    matrix *= Matrix34::RotationZ(to.z);
    matrix *= Matrix34::RotationX(to.x);
    matrix *= Matrix34::RotationY(to.y);
    fn_800493C4(&joint.rot, &matrix);
}

void *SonicteamUSA::System::UnkPathLink_80017E2C::operator new(size_t size) {
    return fn_80049B90(size, 2);
}

SonicteamUSA::System::PathData::PathData(const UnkPathPoints_80016AAC *points, u8 ownsPoints)
    : field_0x0(points->field_0xC), field_0x4(points->field_0x1C),
      boxHigh(fn_800169F8(&points->field_0x10)), boxLow(fn_800169F8(&points->field_0x20)),
      field_0x24(points), field_0x4C(0), field_0x50(ownsPoints), field_0x51(0), field_0x52(0) {}

SonicteamUSA::System::PathData::~PathData() {
    if (field_0x50) {
        fn_80049B34(const_cast<UnkPathPoints_80016AAC *>(field_0x24));
    }
}

SonicteamUSA::System::UnkPathPoint_8001974C *
SonicteamUSA::System::PathData::fn_8001974C(int index) {
    int count = GetPointCount();
    if (index >= 0 && index < count) {
        return &field_0x24->points[index];
    }
    return 0;
}

void SonicteamUSA::System::PathData::fn_80019684() {
    field_0x28.assign(GetPointCount(), 0.0f);
    float distance = 0.0f;
    for (int i = 0; i < GetPointCount(); i++) {
        field_0x28[i] = distance;
        if (i == GetPointCount() - 1) {
            break;
        }
        distance += field_0x24->points[i].segmentLength;
    }
}

void fn_800193B8(Matrix34 *matrix, const UnkRotation3 *rotation, int order) {
    bool rotated = false;
    switch (order) {
    case 0:
        if (rotation->z != 0.0f) {
            *matrix = Matrix34::RotationZ(rotation->z);
            rotated = true;
        }
        if (rotation->y != 0.0f) {
            if (rotated) {
                *matrix *= Matrix34::RotationY(rotation->y);
            } else {
                *matrix = Matrix34::RotationY(rotation->y);
                rotated = true;
            }
        }
        if (rotation->x != 0.0f) {
            if (rotated) {
                *matrix *= Matrix34::RotationX(rotation->x);
            } else {
                *matrix = Matrix34::RotationX(rotation->x);
            }
        } else if (!rotated) {
            *matrix = lbl_805E0720;
        }
        break;
    case 1:
        if (rotation->z != 0.0f) {
            *matrix = Matrix34::RotationZ(rotation->z);
            rotated = true;
        }
        if (rotation->x != 0.0f) {
            if (rotated) {
                *matrix *= Matrix34::RotationX(rotation->x);
            } else {
                *matrix = Matrix34::RotationX(rotation->x);
                rotated = true;
            }
        }
        if (rotation->y != 0.0f) {
            if (rotated) {
                *matrix *= Matrix34::RotationY(rotation->y);
            } else {
                *matrix = Matrix34::RotationY(rotation->y);
            }
        } else if (!rotated) {
            *matrix = lbl_805E0720;
        }
        break;
    case 2:
        if (rotation->y != 0.0f) {
            *matrix = Matrix34::RotationY(rotation->y);
            rotated = true;
        }
        if (rotation->x != 0.0f) {
            if (rotated) {
                *matrix *= Matrix34::RotationX(rotation->x);
            } else {
                *matrix = Matrix34::RotationX(rotation->x);
                rotated = true;
            }
        }
        if (rotation->z != 0.0f) {
            if (rotated) {
                *matrix *= Matrix34::RotationZ(rotation->z);
            } else {
                *matrix = Matrix34::RotationZ(rotation->z);
            }
        } else if (!rotated) {
            *matrix = lbl_805E0720;
        }
        break;
    }
}

void *SonicteamUSA::System::PathData::operator new(size_t size) {
    return fn_80049B90(size, 2);
}

u32 SonicteamUSA::System::JointPathData::fn_80019320() const {
    return m_data.expired() ? 0 : m_data.lock()->field_0x0;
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
        target.fn_8001725C(joint->m_data.lock()->GetPointCount() - 1, true);
        *outDir = 1;
    }
    *path = target;
}
