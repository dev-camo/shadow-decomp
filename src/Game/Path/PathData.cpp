/* The paths, the joints between them and the groups that they form (USA (GUPE8P)
 * 0x80018F1C-0x8001C4F8). The file name is inferred from the class PathData. Definitions are in
 * reverse address order (deferred inlining emits functions last-defined first). */
/* <vector> is first: the out-of-class members of vector (USA 0x8001BB68) come before those of list
 * (0x8001BD24), and GC/2.7 emits them in the order in which the class templates are defined.
 * List's two member templates (0x8001B83C, 0x8001B960) stand in front of both. */
#include <vector>
#include "Game/Path/PathCtrl.h"
#include "Game/Math/SharedConstants.h"
#include <cmath>
#include <cstring>
#include "Game/Math/ToRwV3d.h"
/* Matching workaround: no function of this file uses the next three headers. The file's .sbss has
 * the static pointers of their singletons, in the reverse of this order (USA (GUPE8P) 0x805EE014,
 * 0x805EE01C and 0x805EE020). The sound manager's pointer between the first two (0x805EE018), its
 * flag (0x805EE010) and its static object (.bss 0x80570B74) come with SaveData.h, which includes
 * LanguageSettings.h. Revisit if a header that brings the three is found. */
#include "Game/Stage/Status/StageStatus.h"
#include "Game/Stage/StageInfoTable.h"
#include "Game/Common/SaveData.h"

const Plane g_zeroPlane(g_zeroVector, g_zeroVector);

SonicteamUSA::System::PathGroup::PathGroup(boost::shared_ptr<PathData> path)
    : length(path->pointList->length), boxHigh(path->boxHigh), boxLow(path->boxLow),
      startPath(path), endPath(path) {
    hasBranch = false;
    path->group = this;
    paths.push_back(path);
    if (path->pointList->name) {
        strncpy(name, path->pointList->name, sizeof(name) - 1);
        name[sizeof(name) - 1] = 0;
    }
}

SonicteamUSA::System::PathGroup::~PathGroup() {
    PathManager::Instance()->m_groups.remove(this);
}

bool SonicteamUSA::System::PathGroup::TryJoinPath(boost::shared_ptr<PathData> path) {
    const PathPointList *points = path->pointList;
    const RwV3d *first = &path->GetPoint(0)->position;
    const RwV3d *last = &path->GetPoint(points->count - 1)->position;
    std::list<boost::shared_ptr<PathData> >::iterator it;
    for (it = paths.begin(); it != paths.end(); it++) {
        if (path.get() != it->get()) {
            boost::shared_ptr<PathData> other = *it;
            /* Matching workaround: the variable of the path's points serves for the other path's,
             * too. The original keeps both in r26 (USA 0x8001AF2C, 0x8001AF88). With a second
             * variable, in the loop or below the first one, the first pointer goes into r27; only
             * above it, at the head of the function, does the second one give the same code.
             * Reading either count through GetPointCount() changes the function's size. Revisit
             * when the original's form is known. */
            points = other->pointList;
            if (!other->noStartJoint) {
                const RwV3d *start = &other->GetPoint(0)->position;
                if ((start->x - first->x) * (start->x - first->x) +
                        (start->y - first->y) * (start->y - first->y) +
                        (start->z - first->z) * (start->z - first->z) <=
                    1.0f) {
                    JoinPaths(other, path, true, true);
                }
                if ((start->x - last->x) * (start->x - last->x) +
                        (start->y - last->y) * (start->y - last->y) +
                        (start->z - last->z) * (start->z - last->z) <=
                    1.0f) {
                    JoinPaths(other, path, true, false);
                }
            }
            if (!other->noEndJoint) {
                const RwV3d *end = &other->GetPoint(points->count - 1)->position;
                if ((end->x - first->x) * (end->x - first->x) +
                        (end->y - first->y) * (end->y - first->y) +
                        (end->z - first->z) * (end->z - first->z) <=
                    1.0f) {
                    JoinPaths(other, path, false, false);
                }
                if ((end->x - last->x) * (end->x - last->x) +
                        (end->y - last->y) * (end->y - last->y) +
                        (end->z - last->z) * (end->z - last->z) <=
                    1.0f) {
                    JoinPaths(other, path, false, true);
                }
            }
        }
    }
    return path->startJoints.size() > 0 || path->endJoints.size() > 0;
}

void SonicteamUSA::System::PathGroup::JoinPaths(boost::shared_ptr<PathData> from,
                                                boost::shared_ptr<PathData> to, bool fromStart,
                                                bool reversed) {
    if (fromStart) {
        if (from->startJoints.size() > 0) {
            hasBranch = true;
        }
        bool toIsJoined = to->startJoints.size() > 0 || to->endJoints.size() > 0;
        if (reversed) {
            to->startJoints.AddJoint(from, true, reversed);
            from->startJoints.AddJoint(to, true, reversed);
        } else {
            to->endJoints.AddJoint(from, true, false);
            from->startJoints.AddJoint(to, false, false);
        }
        if (toIsJoined) {
            PathGroup *other = to->group;
            if (other != this) {
                if (startPath.lock().get() == from.get()) {
                    startPath = other->startPath;
                }
                length += other->length;
                paths.merge(other->paths);
                std::list<boost::shared_ptr<PathData> >::iterator it;
                for (it = paths.begin(); it != paths.end(); it++) {
                    (*it)->group = this;
                }
                other->startPath.reset();
                other->endPath.reset();
                delete other;
            }
        } else {
            length += to->pointList->length;
            to->group = this;
            paths.push_back(to);
            if (startPath.lock().get() == from.get()) {
                startPath = to;
            }
        }
    } else {
        if (from->endJoints.size() > 0) {
            hasBranch = true;
        }
        bool toIsJoined = to->startJoints.size() > 0 || to->endJoints.size() > 0;
        if (reversed) {
            to->endJoints.AddJoint(from, false, reversed);
            from->endJoints.AddJoint(to, false, reversed);
        } else {
            to->startJoints.AddJoint(from, false, false);
            from->endJoints.AddJoint(to, true, false);
        }
        if (toIsJoined) {
            PathGroup *other = to->group;
            if (other != this) {
                if (endPath.lock().get() == from.get()) {
                    endPath = other->endPath;
                }
                length += other->length;
                paths.merge(other->paths);
                std::list<boost::shared_ptr<PathData> >::iterator it;
                for (it = paths.begin(); it != paths.end(); it++) {
                    (*it)->group = this;
                }
                other->startPath.reset();
                other->endPath.reset();
                delete other;
            }
        } else {
            length += to->pointList->length;
            to->group = this;
            paths.push_back(to);
            if (endPath.lock().get() == from.get()) {
                endPath = to;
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

bool SonicteamUSA::System::PathGroup::FindNearestPoint(PathCtrl *path, const Vector3 *pos,
                                                       const Vector3 *dir, PathDirection *outDir,
                                                       float radius) {
    boost::shared_ptr<PathData> best;
    float bestFraction = 0.0f;
    int bestSegment = 0;
    PathGroup *group = path->GetGroup();
    /* -1 means no limit: the limit then shrinks to each closer hit. */
    float limit = radius * radius;
    if (limit == 0.0f) {
        limit = -1.0f;
    }
    if (group) {
        if (limit == -1.0f ||
            (group->boxLow.x - radius <= pos->x && group->boxLow.y - radius <= pos->y &&
             group->boxLow.z - radius <= pos->z && pos->x <= group->boxHigh.x + radius &&
             pos->y <= group->boxHigh.y + radius && pos->z <= group->boxHigh.z + radius)) {
            for (std::list<boost::shared_ptr<PathData> >::iterator it = paths.begin();
                 it != paths.end(); it++) {
                boost::shared_ptr<PathData> data = *it;
                if (limit == -1.0f ||
                    (data->boxLow.x - radius <= pos->x && data->boxLow.y - radius <= pos->y &&
                     data->boxLow.z - radius <= pos->z && pos->x <= data->boxHigh.x + radius &&
                     pos->y <= data->boxHigh.y + radius && pos->z <= data->boxHigh.z + radius)) {
                    const PathPointList *points = data->pointList;
                    for (int i = 0; i < points->count - 1; i++) {
                        PathPoint *start = &points->points[i];
                        PathPoint *end = &points->points[i + 1];
                        if (limit != -1.0f) {
                            u32 lower = start->lowerFlags;
                            if (lower & PathPoint::kLowerX) {
                                if (!(end->position.x - radius <= pos->x &&
                                      pos->x <= start->position.x + radius)) {
                                    continue;
                                }
                            } else if (!(start->position.x - radius <= pos->x &&
                                         pos->x <= end->position.x + radius)) {
                                continue;
                            }
                            if (lower & PathPoint::kLowerY) {
                                if (!(end->position.y - radius <= pos->y &&
                                      pos->y <= start->position.y + radius)) {
                                    continue;
                                }
                            } else if (!(start->position.y - radius <= pos->y &&
                                         pos->y <= end->position.y + radius)) {
                                continue;
                            }
                            if (lower & PathPoint::kLowerZ) {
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
            path->m_pointIndex = bestSegment;
            path->m_fraction = bestFraction;
            bool hasDirection =
                dir->x != g_zeroVector.x || dir->y != g_zeroVector.y || dir->z != g_zeroVector.z;
            if (hasDirection && outDir) {
                PathPoint *start = &best->pointList->points[bestSegment];
                PathPoint *end = &best->pointList->points[bestSegment + 1];
                Vector3 segment(end->position.x - start->position.x,
                                end->position.y - start->position.y,
                                end->position.z - start->position.z);
                if (Dot(segment, *dir) >= 0.0f) {
                    *outDir = PATH_DIRECTION_FORWARD;
                } else {
                    *outDir = PATH_DIRECTION_BACKWARD;
                }
            }
            return true;
        }
        return false;
    }
    return false;
}

void SonicteamUSA::System::PathGroup::UpdateStartDistances() {
    float distance = 0.0f;
    std::list<boost::shared_ptr<PathData> >::iterator it;
    for (it = paths.begin(); it != paths.end(); it++) {
        PathData *data = it->get();
        data->startDistance = distance;
        distance += data->pointList->length;
    }
}

void SonicteamUSA::System::PathGroup::UpdateJointRotations() {
    std::list<boost::shared_ptr<PathData> >::iterator it;
    for (it = paths.begin(); it != paths.end(); it++) {
        boost::shared_ptr<PathData> data = *it;
        std::list<JointPathData>::iterator joint;
        for (joint = data->startJoints.begin(); joint != data->startJoints.end(); joint++) {
            ComputeJointRotation(data, *joint, true);
        }
        for (joint = data->endJoints.begin(); joint != data->endJoints.end(); joint++) {
            ComputeJointRotation(data, *joint, false);
        }
    }
}

void SonicteamUSA::System::PathGroup::ComputeJointRotation(boost::shared_ptr<PathData> data,
                                                           JointPathData &joint, bool atStart) {
    PathCtrl path;
    path.m_data = data;
    if (atStart) {
        path.SetTravelSegmentIndex(0, true);
    } else {
        path.SetTravelSegmentIndex(data->GetPointCount() - 1, true);
    }
    Angle3 from = path.GetRotation(false, PATH_DIRECTION_FORWARD);
    if (!atStart) {
        /* Seen from the path's end the heading is turned round, kept within -pi to pi. */
        from.y += g_pi;
        if (from.y > g_pi) {
            from.y -= 2.0f * g_pi;
        }
    }
    path.m_data = joint.data;
    path.m_fraction = 0.0f;
    bool fromEnd = !atStart;
    if (fromEnd ^ joint.reversed) {
        path.SetTravelSegmentIndex(0, true);
    } else {
        path.SetTravelSegmentIndex(path.m_data.lock()->GetPointCount() - 1, true);
    }
    Angle3 to = path.GetRotation(false, PATH_DIRECTION_FORWARD);
    if (fromEnd ^ joint.reversed) {
        to.y += g_pi;
        if (to.y > g_pi) {
            to.y -= 2.0f * g_pi;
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
    GetRotYXZ(&joint.rotation, &matrix);
}

void *SonicteamUSA::System::PathGroup::operator new(size_t size) {
    return AllocateMemory(size, HEAP_ETC);
}

SonicteamUSA::System::PathData::PathData(const PathPointList *points, bool owned)
    : flags(points->flags), id(points->id), boxHigh(ToVector3(&points->boxHigh)),
      boxLow(ToVector3(&points->boxLow)), pointList(points), group(0), ownsPoints(owned),
      noStartJoint(false), noEndJoint(false) {}

SonicteamUSA::System::PathData::~PathData() {
    if (ownsPoints) {
        FreeMemory(const_cast<PathPointList *>(pointList));
    }
}

SonicteamUSA::System::PathPoint *SonicteamUSA::System::PathData::GetPoint(int index) {
    int count = GetPointCount();
    if (0 <= index && index < count) {
        return &pointList->points[index];
    }
    return 0;
}

void SonicteamUSA::System::PathData::BuildCumulativeDistances() {
    int count = GetPointCount();
    pointDistances.assign(count, 0.0f);
    float distance = 0.0f;
    for (int i = 0; i < GetPointCount(); i++) {
        pointDistances[i] = distance;
        if (i == GetPointCount() - 1) {
            break;
        }
        distance += pointList->points[i].segmentLength;
    }
}

void SetRotationMatrix(Matrix34 *matrix, const Angle3 *rotation, RotateOrder order) {
    bool rotated = false;
    switch (order) {
    case ROTATE_ORDER_XYZ:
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
            *matrix = g_identityMatrix;
        }
        break;
    case ROTATE_ORDER_YXZ:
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
            *matrix = g_identityMatrix;
        }
        break;
    case ROTATE_ORDER_ZXY:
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
            *matrix = g_identityMatrix;
        }
        break;
    }
}

void *SonicteamUSA::System::PathData::operator new(size_t size) {
    return AllocateMemory(size, HEAP_ETC);
}

u32 SonicteamUSA::System::JointPathData::GetFlags() const {
    return data.expired() ? 0 : data.lock()->flags;
}

void SonicteamUSA::System::JointPathData::AttachPath(PathCtrl *path, PathDirection *outDir) {
    PathCtrl target;
    target.m_data = data;
    if (atStart) {
        target.SetTravelSegmentIndex(0, true);
        *outDir = PATH_DIRECTION_FORWARD;
    } else {
        if (data.expired()) {
            return;
        }
        target.SetTravelSegmentIndex(data.lock()->GetPointCount() - 1, true);
        *outDir = PATH_DIRECTION_BACKWARD;
    }
    *path = target;
}
