/* The path manager: it creates the paths and their groups, finds the path nearest to a place and
 * moves a place along a path (USA (GUPE8P) 0x8001C6B0-0x8001E858). The file name is inferred from
 * the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PathCtrl.h"
#include "Game/SharedConstants.h"
#include "Game/ToRwV3d.h"
#include "Game/CharaColliManager.h"

using namespace SonicteamUSA::System;

void PathManager::Clear() {
    /* Deleting a group takes it out of the list, so step past it first. */
    GroupList::iterator it;
    GroupList::iterator current;
    for (it = m_groups.begin(); it != m_groups.end();) {
        current = it++;
        delete *current;
    }
    m_groups.clear();
    field_0xC = 0;
}

void PathManager::RemovePath(PathCtrl *path) {
    PathGroup *group = path->GetGroup();
    if (group != 0) {
        delete group;
    } else {
        /* Matching workaround: the block is empty. The original reads the sizes of both joint lists
         * and does nothing with the answer (USA (GUPE8P) 0x8001E30C-0x8001E330). The RC1 prototype
         * (disc ID GUPP8P, 0x8001EA04) and the North American Xbox release (0x48078) test the first
         * size and fetch the path data again for the second one. What stood in the block was
         * compiled out of all three. Revisit when a build that keeps it turns up. */
        if (path->GetData()->startJoints.size() > 0 || path->GetData()->endJoints.size() > 0) {
        }
        delete path->GetData();
    }
}

void PathManager::LoadPaths(PathPointList **resources) {
    for (PathPointList *points = *resources++; points != 0; points = *resources++) {
        RegisterPath(points, 0, false);
    }
    GroupList::iterator it;
    for (it = m_groups.begin(); it != m_groups.end(); it++) {
        PathGroup *group = *it;
        if (!group->hasBranch) {
            group->UpdateStartDistances();
        }
        group->UpdateJointRotations();
    }
}

void RotateMatrix(Matrix34 *matrix, const Angle3 *rotation, RotateOrder order) {
    switch (order) {
    case ROTATE_ORDER_XYZ:
        if (rotation->z != 0.0f) {
            *matrix *= Matrix34::RotationZ(rotation->z);
        }
        if (rotation->y != 0.0f) {
            *matrix *= Matrix34::RotationY(rotation->y);
        }
        if (rotation->x != 0.0f) {
            *matrix *= Matrix34::RotationX(rotation->x);
        }
        break;
    case ROTATE_ORDER_YXZ:
        if (rotation->z != 0.0f) {
            *matrix *= Matrix34::RotationZ(rotation->z);
        }
        if (rotation->x != 0.0f) {
            *matrix *= Matrix34::RotationX(rotation->x);
        }
        if (rotation->y != 0.0f) {
            *matrix *= Matrix34::RotationY(rotation->y);
        }
        break;
    case ROTATE_ORDER_ZXY:
        if (rotation->y != 0.0f) {
            *matrix *= Matrix34::RotationY(rotation->y);
        }
        if (rotation->x != 0.0f) {
            *matrix *= Matrix34::RotationX(rotation->x);
        }
        if (rotation->z != 0.0f) {
            *matrix *= Matrix34::RotationZ(rotation->z);
        }
        break;
    }
}

void PathManager::LoadTransformedPath(const PathPointList *resource, const Vector3 *position,
                                      Angle3 rotation, RotateOrder rotateOrder, PathCtrl *path,
                                      const Plane &mirror) {
    /* The record and its points share one block; the points follow the record. */
    PathPointList *points = static_cast<PathPointList *>(
        AllocateMemory(resource->count * sizeof(PathPoint) + sizeof(PathPointList), HEAP_ETC));
    *points = *resource;
    PathPoint *destination = reinterpret_cast<PathPoint *>(points + 1);
    PathPoint *source = resource->points;
    bool mirrored = false;
    points->points = destination;
    /* The mirror's transform and its flip of z: the flip is applied to each point's rotation
     * again below. */
    Matrix34 reflection;
    Matrix34 flip;
    Matrix34 placement = Matrix34::Translation(*position);
    RotateMatrix(&placement, &rotation, rotateOrder);
    bool hasMirror = mirror.normal.x != g_zeroVector.x || mirror.normal.y != g_zeroVector.y ||
                     mirror.normal.z != g_zeroVector.z;
    if (hasMirror) {
        float pitch;
        float yaw;
        mirrored = true;
        GetAngleXY(mirror.normal, &pitch, &yaw);
        /* Turn the plane's normal onto the z axis, flip z, and turn back. */
        reflection = Matrix34::Translation(-mirror.point);
        reflection = Matrix34::RotationY(-yaw) * reflection;
        reflection = Matrix34::RotationX(-pitch) * reflection;
        flip = g_identityMatrix;
        flip.values[2][2] = -1.0f;
        reflection = flip * reflection;
        reflection = Matrix34::RotationX(pitch) * reflection;
        reflection = Matrix34::RotationY(yaw) * reflection;
        reflection =
            Matrix34::Translation(Vector3(mirror.point.x, mirror.point.y, mirror.point.z)) *
            reflection;
        placement *= reflection;
    }
    for (int i = 0; i < points->count; i++, source++, destination++) {
        Matrix34 transform;
        SetRotationMatrix(&transform, &source->rotation, ROTATE_ORDER_YXZ);
        transform = placement * Matrix34::Translation(ToVector3(&source->position)) * transform;
        destination->position = ToRwV3d(GetMatrixTranslation(transform));
        if (mirrored) {
            transform *= flip;
        }
        GetRotYXZ(&destination->rotation, &transform);
        if (mirrored) {
            destination->rotation.y += g_pi;
            if (destination->rotation.y > g_pi) {
                destination->rotation.y -= 2.0f * g_pi;
            }
        }
        destination->segmentLength = source->segmentLength;
    }
    PathPoint *point = points->points;
    RwV3d low;
    RwV3d high;
    high = low = point->position;
    for (int i = 0; i < points->count - 1; i++, point++) {
        PathPoint *next = point + 1;
        u32 flags = 0;
        if (point->position.x > next->position.x) {
            flags |= PathPoint::kLowerX;
        }
        if (point->position.y > next->position.y) {
            flags |= PathPoint::kLowerY;
        }
        if (point->position.z > next->position.z) {
            flags |= PathPoint::kLowerZ;
        }
        point->lowerFlags = flags;
        if (next->position.x < low.x) {
            low.x = next->position.x;
        }
        if (next->position.y < low.y) {
            low.y = next->position.y;
        }
        if (next->position.z < low.z) {
            low.z = next->position.z;
        }
        if (high.x < next->position.x) {
            high.x = next->position.x;
        }
        if (high.y < next->position.y) {
            high.y = next->position.y;
        }
        if (high.z < next->position.z) {
            high.z = next->position.z;
        }
    }
    point->lowerFlags = 0;
    points->boxHigh = high;
    points->boxLow = low;
    RegisterPath(points, path, true);
}

void PathManager::LoadTransformedPaths(const PathPointList *const *resources,
                                       const Vector3 *position, Angle3 rotation,
                                       RotateOrder rotateOrder, PathCtrl *path, const Plane &mirror,
                                       bool (*filter)(const PathFilterRecord *record), int arg) {
    const PathPointList *resource;
    const PathPointList *const *cursor = resources;
    while ((resource = *cursor++) != 0) {
        PathFilterRecord record = {resource->flags, arg};
        if (filter == 0 || filter(&record)) {
            LoadTransformedPath(resource, position, rotation, rotateOrder, path, mirror);
        }
    }
    GroupList::iterator it;
    for (it = m_groups.begin(); it != m_groups.end(); it++) {
        PathGroup *group = *it;
        if (!group->hasBranch) {
            group->UpdateStartDistances();
        }
        group->UpdateJointRotations();
    }
}

PathGroup *PathManager::RegisterPath(PathPointList *points, PathCtrl *path, bool ownsPoints) {
    boost::shared_ptr<PathData> data;
    PathGroup *group = 0;
    if ((data = boost::shared_ptr<PathData>(new PathData(points, ownsPoints)))) {
        if (data->flags & PATH_FLAG_JOINT) {
            GroupList::iterator it;
            for (it = m_groups.begin(); it != m_groups.end(); it++) {
                if ((*it)->TryJoinPath(data)) {
                    group = *it;
                }
                /* Joined at both ends: nothing more to join. */
                if (data->startJoints.size() > 0 && data->endJoints.size() > 0) {
                    break;
                }
            }
        }
        if (data->startJoints.size() == 0 && data->endJoints.size() == 0) {
            if ((group = new PathGroup(data)) != 0) {
                m_groups.push_back(group);
            }
            if (data->flags & PATH_FLAG_CIRCLE) {
                /* Each end joins the other end of the same path. */
                data->startJoints.AddJoint(data, false, false);
                data->endJoints.AddJoint(data, true, false);
            }
        }
        data->BuildCumulativeDistances();
        if (path != 0) {
            path->m_data = group->startPath;
            path->m_pointIndex = 0;
            path->m_fraction = 0.0f;
        }
    }
    return group;
}

bool PathManager::FindNearestPath(PathCtrl *path, const Vector3 *pos, float radius,
                                  const Vector3 *dir, PathDirection *outDir,
                                  bool (*filter)(const PathFilterRecord *record), int arg) {
    boost::shared_ptr<PathData> best;
    float bestFraction = 0.0f;
    int bestSegment = 0;
    /* A radius of 0 searches without a limit: the boxes are not tested and the limit (-1 until
     * the first hit) shrinks to each closer hit. */
    bool noLimit = false;
    float limit = radius * radius;
    if (limit == 0.0f) {
        limit = -1.0f;
        noLimit = true;
    }
    GroupList::iterator it;
    for (it = m_groups.begin(); it != m_groups.end(); it++) {
        PathGroup *group = *it;
        if (noLimit ||
            (group->boxLow.x - radius <= pos->x && group->boxLow.y - radius <= pos->y &&
             group->boxLow.z - radius <= pos->z && pos->x <= group->boxHigh.x + radius &&
             pos->y <= group->boxHigh.y + radius && pos->z <= group->boxHigh.z + radius)) {
            for (std::list<boost::shared_ptr<PathData> >::iterator data = group->paths.begin();
                 data != group->paths.end(); data++) {
                boost::shared_ptr<PathData> candidate = *data;
                u32 flags = candidate->flags;
                PathFilterRecord record = {flags, arg};
                if (filter != 0 && !filter(&record)) {
                    continue;
                }
                if (noLimit || (candidate->boxLow.x - radius <= pos->x &&
                                candidate->boxLow.y - radius <= pos->y &&
                                candidate->boxLow.z - radius <= pos->z &&
                                pos->x <= candidate->boxHigh.x + radius &&
                                pos->y <= candidate->boxHigh.y + radius &&
                                pos->z <= candidate->boxHigh.z + radius)) {
                    const PathPointList *points = candidate->pointList;
                    for (int i = 0; i < points->count - 1; i++) {
                        PathPoint *start = &points->points[i];
                        PathPoint *end = &points->points[i + 1];
                        if (!noLimit) {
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
                                best = candidate;
                                bestFraction = fraction;
                                bestSegment = i;
                                limit = distance;
                            }
                        } else if (fraction < 0.0f) {
                            Vector3 toStart(start->position.x - pos->x, start->position.y - pos->y,
                                            start->position.z - pos->z);
                            float distance = toStart.LengthSquared();
                            if (limit == -1.0f || distance <= limit) {
                                best = candidate;
                                bestSegment = i;
                                bestFraction = 0.0f;
                                limit = distance;
                            }
                        } else if (i == points->count - 2) {
                            Vector3 toEnd(end->position.x - pos->x, end->position.y - pos->y,
                                          end->position.z - pos->z);
                            float distance = toEnd.LengthSquared();
                            if (limit == -1.0f || distance <= limit) {
                                best = candidate;
                                bestSegment = i;
                                bestFraction = 1.0f;
                                limit = distance;
                            }
                        }
                    }
                }
            }
        }
    }
    if (best.get() != 0) {
        path->m_data = best;
        path->m_pointIndex = bestSegment;
        path->m_fraction = bestFraction;
        path->m_jointOwner = 0;
        path->m_reversed = false;
        bool hasDirection =
            dir->x != g_zeroVector.x || dir->y != g_zeroVector.y || dir->z != g_zeroVector.z;
        if (hasDirection && outDir != 0) {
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

bool PathManager::AdvanceAlongPath(PathCtrl *path, float distance, PathDirection direction,
                                   Vector3 *position, Angle3 *rotation, bool blend) {
    if (path->LockData().get() == 0) {
        *position = g_zeroVector;
        *rotation = g_zeroRotation;
        return true;
    }
    PathCtrl moving;
    moving = *path;
    /* A negative distance moves the other way. */
    if (distance < 0.0f) {
        distance = -distance;
        if (direction == PATH_DIRECTION_FORWARD) {
            direction = PATH_DIRECTION_BACKWARD;
        } else {
            direction = PATH_DIRECTION_FORWARD;
        }
    }
    if (direction == PATH_DIRECTION_FORWARD) {
        do {
            PathData *data = moving.GetData();
            u32 index = moving.GetTravelSegmentIndex();
            float fraction = moving.m_reversed ? 1.0f - moving.m_fraction : moving.m_fraction;
            float length = moving.GetSegmentLength();
            float travelled = length * fraction;
            float remaining = length - travelled;
            if (remaining < 0.0f) {
                remaining = 0.0f;
            }
            if (length == 0.0f || distance > remaining) {
                distance -= remaining;
                continue;
            }
            fraction = 1.0f - (remaining - distance) / length;
            if (fraction < 0.0f) {
                fraction = 0.0f;
            }
            /* Past the last point the position belongs to the next path. */
            if (index == data->GetPointCount() - 1 && fraction > 0.0f) {
                bool flip;
                moving.m_data = moving.GetNextPath(&flip);
                moving.m_reversed ^= flip;
                moving.SetTravelSegmentIndex(0, false);
            }
            *path = moving;
            path->m_fraction = path->m_reversed ? 1.0f - fraction : fraction;
            *position = path->GetPosition();
            if (rotation != 0) {
                *rotation = path->GetRotation(blend, direction);
            }
            return false;
        } while (!moving.StepForwardSegment());
        /* The path ended before the distance was used up. */
        *position = moving.GetPosition();
        if (rotation != 0) {
            *rotation = moving.GetRotation(blend, direction);
        }
        *path = moving;
        return true;
    } else {
        do {
            PathData *data = moving.GetData();
            u32 index = moving.GetTravelSegmentIndex();
            float fraction = moving.m_reversed ? 1.0f - moving.m_fraction : moving.m_fraction;
            float length = moving.GetSegmentLength();
            float travelled = length * fraction;
            if (length - travelled < 0.0f) {
                travelled = length;
            }
            if (length == 0.0f || distance > travelled) {
                distance -= travelled;
                continue;
            }
            travelled -= distance;
            fraction = travelled / length;
            if (1.0f - fraction < 0.0f) {
                fraction = 1.0f;
            }
            *path = moving;
            if (path->m_reversed) {
                fraction = 1.0f - fraction;
            }
            path->m_fraction = fraction;
            *position = path->GetPosition();
            if (rotation != 0) {
                *rotation = path->GetRotation(blend, direction);
            }
            return false;
        } while (!moving.StepBackSegment());
        /* The path ended before the distance was used up. */
        *position = moving.GetPosition();
        if (rotation != 0) {
            *rotation = moving.GetRotation(blend, direction);
        }
        *path = moving;
        return true;
    }
}

bool PathManager::SelectPathByNumber(PathCtrl *path, u32 id) {
    GroupList::iterator it;
    for (it = m_groups.begin(); it != m_groups.end(); it++) {
        for (std::list<boost::shared_ptr<PathData> >::iterator data = (*it)->paths.begin();
             data != (*it)->paths.end(); data++) {
            boost::shared_ptr<PathData> candidate = *data;
            if (id == candidate->id) {
                path->m_data = candidate;
                return true;
            }
        }
    }
    return false;
}

/* Matching workaround: stands in for a function that the linker removed. The functions of the group
 * list's iterator have their first copies in front of SelectPathByNumber (0x8001C6B0-0x8001C7B4 in
 * the USA release), although the compiler puts such copies behind the first function that uses
 * them. The PS2 release (SLUS-21261) has all of them but operator* (0x2ABD30) in front of it as
 * well. Revisit if a build that keeps the function turns up. */
void UnkDeadStripped_8001C6B0(PathManager *manager) {
    PathManager::GroupList::iterator it;
    for (it = manager->m_groups.begin(); it != manager->m_groups.end(); it++) {
        (*it)->UpdateJointRotations();
    }
}
