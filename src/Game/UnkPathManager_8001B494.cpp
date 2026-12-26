/* The path manager: it builds the paths and their links from the point records, finds the path
 * nearest to a point and moves a point along a path (USA (GUPE8P) 0x8001C6B0-0x8001E858). The file
 * name is a placeholder after the class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/PathCtrl.h"
#include "Game/SharedConstants.h"
#include "Game/ToRwV3d.h"
#include "Game/UnkWorld_80021B08.h"

using namespace SonicteamUSA::System;

void UnkPathManager_8001B494::Clear() {
    /* Deleting a link record takes it out of the list, so step past it first. */
    LinkList::iterator it;
    LinkList::iterator current;
    for (it = m_links.begin(); it != m_links.end();) {
        current = it++;
        delete *current;
    }
    m_links.clear();
    field_0xC = 0;
}

void UnkPathManager_8001B494::RemovePath(PathCtrl *path) {
    UnkPathLink_80017E2C *link = path->GetLink();
    if (link != 0) {
        delete link;
    } else {
        /* Matching workaround: the block is empty. The original reads the sizes of both joint lists
         * and does nothing with the answer (USA (GUPE8P) 0x8001E30C-0x8001E330). The RC1 prototype
         * (disc ID GUPP8P, 0x8001EA04) and the North American Xbox release (0x48078) test the first
         * size and fetch the path data again for the second one. What stood in the block was
         * compiled out of all three. Revisit when a build that keeps it turns up. */
        if (path->GetData()->field_0x34.size() > 0 || path->GetData()->field_0x40.size() > 0) {
        }
        delete path->GetData();
    }
}

void UnkPathManager_8001B494::LoadPaths(UnkPathPoints_80016AAC **pointsList) {
    for (UnkPathPoints_80016AAC *points = *pointsList++; points != 0; points = *pointsList++) {
        RegisterPath(points, 0, 0);
    }
    LinkList::iterator it;
    for (it = m_links.begin(); it != m_links.end(); it++) {
        UnkPathLink_80017E2C *link = *it;
        if (link->field_0x38 == 0) {
            link->UpdateStartDistances();
        }
        link->UpdateJointRotations();
    }
}

/* Rotation-order helper (behaviour inferred). */
extern "C" void fn_8001E070(Matrix34 *matrix, const UnkRotation3 *rotation, RotateOrder order) {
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

void UnkPathManager_8001B494::LoadTransformedPath(const UnkPathPoints_80016AAC *resource,
                                                  const Vector3 *position, UnkRotation3 rotation,
                                                  RotateOrder rotateOrder, PathCtrl *path,
                                                  const Plane &mirror) {
    /* The record and its points share one block; the points follow the record. */
    UnkPathPoints_80016AAC *points = static_cast<UnkPathPoints_80016AAC *>(AllocateMemory(
        resource->count * sizeof(UnkPathPoint_8001974C) + sizeof(UnkPathPoints_80016AAC),
        HEAP_ETC));
    *points = *resource;
    UnkPathPoint_8001974C *destination = reinterpret_cast<UnkPathPoint_8001974C *>(points + 1);
    UnkPathPoint_8001974C *source = resource->points;
    bool mirrored = false;
    points->points = destination;
    /* The mirror's transform and its flip of z: the flip is applied to each point's rotation
     * again below. */
    Matrix34 reflection;
    Matrix34 flip;
    Matrix34 placement = Matrix34::Translation(*position);
    fn_8001E070(&placement, &rotation, rotateOrder);
    bool hasMirror = mirror.normal.x != lbl_805E07A0.x || mirror.normal.y != lbl_805E07A0.y ||
                     mirror.normal.z != lbl_805E07A0.z;
    if (hasMirror) {
        float pitch;
        float yaw;
        mirrored = true;
        fn_8003B9E8(mirror.normal, &pitch, &yaw);
        /* Turn the plane's normal onto the z axis, flip z, and turn back. */
        reflection = Matrix34::Translation(-mirror.point);
        reflection = Matrix34::RotationY(-yaw) * reflection;
        reflection = Matrix34::RotationX(-pitch) * reflection;
        flip = lbl_805E0720;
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
        fn_800193B8(&transform, &source->rotation, ROTATE_ORDER_YXZ);
        transform = placement * Matrix34::Translation(fn_800169F8(&source->position)) * transform;
        destination->position = ToRwV3d(fn_800496F8(transform));
        if (mirrored) {
            transform *= flip;
        }
        fn_800493C4(&destination->rotation, &transform);
        if (mirrored) {
            destination->rotation.y += lbl_805FAD38;
            if (destination->rotation.y > lbl_805FAD38) {
                destination->rotation.y -= 2.0f * lbl_805FAD38;
            }
        }
        destination->segmentLength = source->segmentLength;
    }
    UnkPathPoint_8001974C *point = points->points;
    RwV3d low;
    RwV3d high;
    high = low = point->position;
    for (int i = 0; i < points->count - 1; i++, point++) {
        UnkPathPoint_8001974C *next = point + 1;
        u32 flags = 0;
        if (point->position.x > next->position.x) {
            flags |= UnkPathPoint_8001974C::kLowerX;
        }
        if (point->position.y > next->position.y) {
            flags |= UnkPathPoint_8001974C::kLowerY;
        }
        if (point->position.z > next->position.z) {
            flags |= UnkPathPoint_8001974C::kLowerZ;
        }
        point->field_0x1C = flags;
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
    point->field_0x1C = 0;
    points->field_0x10 = high;
    points->field_0x20 = low;
    RegisterPath(points, path, 1);
}

void UnkPathManager_8001B494::LoadTransformedPaths(
    const UnkPathPoints_80016AAC *const *resources, const Vector3 *position, UnkRotation3 rotation,
    RotateOrder rotateOrder, PathCtrl *path, const Plane &mirror,
    bool (*filter)(const UnkPathFilterRecord_8001CDA0 *record), int arg8) {
    const UnkPathPoints_80016AAC *resource;
    const UnkPathPoints_80016AAC *const *cursor = resources;
    while ((resource = *cursor++) != 0) {
        UnkPathFilterRecord_8001CDA0 record = {resource->field_0xC, arg8};
        if (filter == 0 || filter(&record)) {
            LoadTransformedPath(resource, position, rotation, rotateOrder, path, mirror);
        }
    }
    LinkList::iterator it;
    for (it = m_links.begin(); it != m_links.end(); it++) {
        UnkPathLink_80017E2C *link = *it;
        if (link->field_0x38 == 0) {
            link->UpdateStartDistances();
        }
        link->UpdateJointRotations();
    }
}

UnkPathLink_80017E2C *UnkPathManager_8001B494::RegisterPath(UnkPathPoints_80016AAC *points,
                                                            PathCtrl *path, u8 ownsPoints) {
    boost::shared_ptr<PathData> data;
    UnkPathLink_80017E2C *link = 0;
    if ((data = boost::shared_ptr<PathData>(new PathData(points, ownsPoints)))) {
        if (data->field_0x0 & 1) {
            LinkList::iterator it;
            for (it = m_links.begin(); it != m_links.end(); it++) {
                if ((*it)->TryJoinPath(data)) {
                    link = *it;
                }
                /* Joined at both ends: nothing more to join. */
                if (data->field_0x34.size() > 0 && data->field_0x40.size() > 0) {
                    break;
                }
            }
        }
        if (data->field_0x34.size() == 0 && data->field_0x40.size() == 0) {
            if ((link = new UnkPathLink_80017E2C(data)) != 0) {
                m_links.push_back(link);
            }
            if (data->field_0x0 & 2) {
                /* A closed loop: each end joins the other end of the same path. */
                data->field_0x34.AddJoint(data, false, false);
                data->field_0x40.AddJoint(data, true, false);
            }
        }
        data->BuildCumulativeDistances();
        if (path != 0) {
            path->m_data = link->field_0x1C;
            path->field_0x8 = 0;
            path->field_0xC = 0.0f;
        }
    }
    return link;
}

bool UnkPathManager_8001B494::FindNearestPath(
    PathCtrl *path, float radius, const Vector3 *pos, const Vector3 *dir, int *outDir,
    bool (*filter)(const UnkPathFilterRecord_8001CDA0 *record), int arg7) {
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
    LinkList::iterator it;
    for (it = m_links.begin(); it != m_links.end(); it++) {
        UnkPathLink_80017E2C *link = *it;
        if (noLimit || (link->boxLow.x - radius <= pos->x && link->boxLow.y - radius <= pos->y &&
                        link->boxLow.z - radius <= pos->z && pos->x <= link->boxHigh.x + radius &&
                        pos->y <= link->boxHigh.y + radius && pos->z <= link->boxHigh.z + radius)) {
            for (std::list<boost::shared_ptr<PathData> >::iterator data = link->paths.begin();
                 data != link->paths.end(); data++) {
                boost::shared_ptr<PathData> candidate = *data;
                u32 pathId = candidate->field_0x0;
                UnkPathFilterRecord_8001CDA0 record = {pathId, arg7};
                if (filter != 0 && !filter(&record)) {
                    continue;
                }
                if (noLimit || (candidate->boxLow.x - radius <= pos->x &&
                                candidate->boxLow.y - radius <= pos->y &&
                                candidate->boxLow.z - radius <= pos->z &&
                                pos->x <= candidate->boxHigh.x + radius &&
                                pos->y <= candidate->boxHigh.y + radius &&
                                pos->z <= candidate->boxHigh.z + radius)) {
                    const UnkPathPoints_80016AAC *points = candidate->field_0x24;
                    for (int i = 0; i < points->count - 1; i++) {
                        UnkPathPoint_8001974C *start = &points->points[i];
                        UnkPathPoint_8001974C *end = &points->points[i + 1];
                        if (!noLimit) {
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
        path->field_0x8 = bestSegment;
        path->field_0xC = bestFraction;
        path->field_0x10 = 0;
        path->field_0x54 = 0;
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

bool UnkPathManager_8001B494::AdvanceAlongPath(PathCtrl *path, int reversed, Vector3 *position,
                                               float distance, UnkRotation3 *rotation, u8 flag) {
    if (path->LockData().get() == 0) {
        *position = lbl_805E07A0;
        *rotation = lbl_805E07B8;
        return true;
    }
    PathCtrl moving;
    moving = *path;
    /* A negative distance moves the other way. */
    if (distance < 0.0f) {
        distance = -distance;
        if (reversed == 0) {
            reversed = 1;
        } else {
            reversed = 0;
        }
    }
    if (reversed == 0) {
        do {
            PathData *data = moving.GetData();
            u32 index = moving.GetTravelSegmentIndex();
            float fraction = moving.field_0x54 ? 1.0f - moving.field_0xC : moving.field_0xC;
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
                u8 flip;
                moving.m_data = moving.GetNextPath(&flip);
                moving.field_0x54 ^= flip;
                moving.SetTravelSegmentIndex(0, false);
            }
            *path = moving;
            path->field_0xC = path->field_0x54 ? 1.0f - fraction : fraction;
            *position = path->GetPosition();
            if (rotation != 0) {
                *rotation = path->GetRotation(flag, reversed);
            }
            return false;
        } while (!moving.StepForwardSegment());
        /* The path ended before the distance was used up. */
        *position = moving.GetPosition();
        if (rotation != 0) {
            *rotation = moving.GetRotation(flag, reversed);
        }
        *path = moving;
        return true;
    } else {
        do {
            PathData *data = moving.GetData();
            u32 index = moving.GetTravelSegmentIndex();
            float fraction = moving.field_0x54 ? 1.0f - moving.field_0xC : moving.field_0xC;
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
            if (path->field_0x54) {
                fraction = 1.0f - fraction;
            }
            path->field_0xC = fraction;
            *position = path->GetPosition();
            if (rotation != 0) {
                *rotation = path->GetRotation(flag, reversed);
            }
            return false;
        } while (!moving.StepBackSegment());
        /* The path ended before the distance was used up. */
        *position = moving.GetPosition();
        if (rotation != 0) {
            *rotation = moving.GetRotation(flag, reversed);
        }
        *path = moving;
        return true;
    }
}

bool UnkPathManager_8001B494::SelectPathByNumber(PathCtrl *path, u32 pathNo) {
    LinkList::iterator it;
    for (it = m_links.begin(); it != m_links.end(); it++) {
        for (std::list<boost::shared_ptr<PathData> >::iterator data = (*it)->paths.begin();
             data != (*it)->paths.end(); data++) {
            boost::shared_ptr<PathData> candidate = *data;
            if (pathNo == candidate->field_0x4) {
                path->m_data = candidate;
                return true;
            }
        }
    }
    return false;
}

/* Matching workaround: stands in for a function that the linker removed. The functions of the link
 * list's iterator have their first copies in front of SelectPathByNumber (0x8001C6B0-0x8001C7B4 in
 * the USA release), although the compiler puts such copies behind the first function that uses
 * them. The PS2 release (SLUS-21261) has all of them but operator* (0x2ABD30) in front of it as
 * well. Revisit if a build that keeps the function turns up. */
void UnkDeadStripped_8001C6B0(UnkPathManager_8001B494 *manager) {
    UnkPathManager_8001B494::LinkList::iterator it;
    for (it = manager->m_links.begin(); it != manager->m_links.end(); it++) {
        (*it)->UpdateJointRotations();
    }
}
