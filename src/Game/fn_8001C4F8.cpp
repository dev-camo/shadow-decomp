#include "Game/PathCtrl.h"
#include "Game/SharedConstants.h"
#include "Game/UnkWorld_80021B08.h"

using namespace SonicteamUSA::System;

JointPathData *fn_8001C5D8(std::list<JointPathData> *joints, u32 mask, bool flag) {
    /* Without a joint whose path has a flag of mask, the last joint with flag 4, else the first
     * joint of the side. */
    JointPathData *fallback = 0;
    for (std::list<JointPathData>::iterator it = joints->begin(); it != joints->end(); it++) {
        /* Matching workaround: `flag == it->field_0x15` and `it->field_0x15 == flag` emit
         * `cmplw r31, r0` (98.89%, even with `JointPathData::field_0x15` typed as `bool`), and
         * `!flag == !it->field_0x15` gives 90.09%, whereas `!(flag ^ it->field_0x15)` matches the
         * original `xor. r0, r31, r0` (100.0%). Revisit if the original expression or flag type is
         * established. */
        if (!(flag ^ it->field_0x15)) {
            if (it->fn_80019320() & mask) {
                return &*it;
            }
            if (it->fn_80019320() & 4) {
                fallback = &*it;
            } else if (fallback == 0) {
                fallback = &*it;
            }
        }
    }
    return fallback;
}

bool fn_8001C7B4(UnkCollision_8001B494 *collision, PathCtrl *path, u32 pathNo) {
    UnkCollision_8001B494::iterator it;
    for (it = collision->begin(); it != collision->end(); it++) {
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

bool fn_8001C91C(UnkCollision_8001B494 *collision, PathCtrl *path, int reversed,
                 Fn8040Vector3 *position, float distance, UnkRotation3 *rotation, u8 flag) {
    if (path->fn_800182D8().get() == 0) {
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
            PathData *data = moving.fn_80016B48();
            u32 index = moving.fn_80016AAC();
            float fraction = moving.field_0x54 ? 1.0f - moving.field_0xC : moving.field_0xC;
            float length = moving.fn_80016FB8();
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
            if (index == data->field_0x24->count - 1 && fraction > 0.0f) {
                u8 flip;
                moving.m_data = moving.fn_80017B48(&flip);
                moving.field_0x54 ^= flip;
                moving.fn_8001725C(0, false);
            }
            *path = moving;
            path->field_0xC = path->field_0x54 ? 1.0f - fraction : fraction;
            *position = path->fn_80018634();
            if (rotation != 0) {
                *rotation = path->fn_80018434(flag, reversed);
            }
            return false;
        } while (!moving.fn_800174C4());
        /* The path ended before the distance was used up. */
        *position = moving.fn_80018634();
        if (rotation != 0) {
            *rotation = moving.fn_80018434(flag, reversed);
        }
        *path = moving;
        return true;
    } else {
        do {
            PathData *data = moving.fn_80016B48();
            u32 index = moving.fn_80016AAC();
            float fraction = moving.field_0x54 ? 1.0f - moving.field_0xC : moving.field_0xC;
            float length = moving.fn_80016FB8();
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
            *position = path->fn_80018634();
            if (rotation != 0) {
                *rotation = path->fn_80018434(flag, reversed);
            }
            return false;
        } while (!moving.fn_800170B8());
        /* The path ended before the distance was used up. */
        *position = moving.fn_80018634();
        if (rotation != 0) {
            *rotation = moving.fn_80018434(flag, reversed);
        }
        *path = moving;
        return true;
    }
}

bool fn_8001CDA0(UnkCollision_8001B494 *collision, PathCtrl *path, float radius,
                 const Fn8040Vector3 *pos, const Fn8040Vector3 *dir, int *outDir,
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
    UnkCollision_8001B494::iterator it;
    for (it = collision->begin(); it != collision->end(); it++) {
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
                    UnkPathPoints_80016AAC *points = candidate->field_0x24;
                    for (int i = 0; i < points->count - 1; i++) {
                        UnkPathPoint_8001974C *start = &points->points[i];
                        UnkPathPoint_8001974C *end = &points->points[i + 1];
                        if (!noLimit) {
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
                                best = candidate;
                                bestFraction = fraction;
                                bestSegment = i;
                                limit = distance;
                            }
                        } else if (fraction < 0.0f) {
                            Fn8040Vector3 toStart(start->position.x - pos->x,
                                                  start->position.y - pos->y,
                                                  start->position.z - pos->z);
                            float distance = fn_8040CF2C(toStart);
                            if (limit == -1.0f || distance <= limit) {
                                best = candidate;
                                bestSegment = i;
                                bestFraction = 0.0f;
                                limit = distance;
                            }
                        } else if (i == points->count - 2) {
                            Fn8040Vector3 toEnd(end->position.x - pos->x, end->position.y - pos->y,
                                                end->position.z - pos->z);
                            float distance = fn_8040CF2C(toEnd);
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

UnkPathLink_80017E2C *fn_8001D514(UnkCollision_8001B494 *collision, UnkPathPoints_80016AAC *points,
                                  PathCtrl *path, u8 ownsPoints) {
    boost::shared_ptr<PathData> data;
    UnkPathLink_80017E2C *link = 0;
    if ((data = boost::shared_ptr<PathData>(new PathData(points, ownsPoints)))) {
        if (data->field_0x0 & 1) {
            UnkCollision_8001B494::iterator it;
            for (it = collision->begin(); it != collision->end(); it++) {
                if ((*it)->fn_8001AF0C(data)) {
                    link = *it;
                }
                /* Joined at both ends: nothing more to join. */
                if (data->field_0x34.size() != 0 && data->field_0x40.size() != 0) {
                    break;
                }
            }
        }
        if (data->field_0x34.size() == 0 && data->field_0x40.size() == 0) {
            if ((link = new UnkPathLink_80017E2C(data)) != 0) {
                collision->push_back(link);
            }
            if (data->field_0x0 & 2) {
                /* A closed loop: each end joins the other end of the same path. */
                fn_8001AE40(data->field_0x34, boost::weak_ptr<PathData>(data), false, false);
                fn_8001AE40(data->field_0x40, boost::weak_ptr<PathData>(data), true, false);
            }
        }
        data->fn_80019684();
        if (path != 0) {
            path->m_data = link->field_0x1C;
            path->field_0x8 = 0;
            path->field_0xC = 0.0f;
        }
    }
    return link;
}

void fn_8001D9C0(UnkCollision_8001B494 *collision, const UnkPathPoints_80016AAC *const *resources,
                 const Fn8040Vector3 *position, UnkRotation3 rotation, int rotationOrder,
                 PathCtrl *path, const UnkBss_80570B50 &mirror,
                 bool (*filter)(const UnkPathFilterRecord_8001CDA0 *record), int arg8) {
    const UnkPathPoints_80016AAC *resource;
    const UnkPathPoints_80016AAC *const *cursor = resources;
    while ((resource = *cursor++) != 0) {
        UnkPathFilterRecord_8001CDA0 record = {resource->field_0xC, arg8};
        if (filter == 0 || filter(&record)) {
            fn_8001DB08(collision, resource, position, rotation, rotationOrder, path, mirror);
        }
    }
    UnkCollision_8001B494::iterator it;
    for (it = collision->begin(); it != collision->end(); it++) {
        UnkPathLink_80017E2C *link = *it;
        if (link->field_0x38 == 0) {
            link->fn_8001A058();
        }
        link->fn_80019E2C();
    }
}

/* Bit flags for UnkPathPoint_8001974C::field_0x1C; stored as three separate writable .sdata words
 * in the original (USA 0x805F18F4, 0x805F18F8, 0x805F18FC; names inferred). */
static u32 s_lowerFlagX = 1;
static u32 s_lowerFlagY = 2;
static u32 s_lowerFlagZ = 4;

void fn_8001DB08(UnkCollision_8001B494 *collision, const UnkPathPoints_80016AAC *resource,
                 const Fn8040Vector3 *position, UnkRotation3 rotation, int rotationOrder,
                 PathCtrl *path, const UnkBss_80570B50 &mirror) {
    /* The record and its points share one block; the points follow the record. */
    UnkPathPoints_80016AAC *points = static_cast<UnkPathPoints_80016AAC *>(fn_80049B90(
        resource->count * sizeof(UnkPathPoint_8001974C) + sizeof(UnkPathPoints_80016AAC), 2));
    *points = *resource;
    UnkPathPoint_8001974C *destination = reinterpret_cast<UnkPathPoint_8001974C *>(points + 1);
    UnkPathPoint_8001974C *source = resource->points;
    bool mirrored = false;
    points->points = destination;
    /* The mirror's transform and its flip of z: the flip is applied to each point's rotation
     * again below. */
    Fn8040Matrix34 reflection;
    Fn8040Matrix34 flip;
    Fn8040Matrix34 placement = fn_8040B034(*position);
    fn_8001E070(&placement, &rotation, rotationOrder);
    bool hasMirror = mirror.field_0xC.x != lbl_805E07A0.x || mirror.field_0xC.y != lbl_805E07A0.y ||
                     mirror.field_0xC.z != lbl_805E07A0.z;
    if (hasMirror) {
        float pitch;
        float yaw;
        mirrored = true;
        fn_8003B9E8(mirror.field_0xC, &pitch, &yaw);
        /* Turn the plane's normal onto the z axis, flip z, and turn back. */
        reflection = fn_8040B034(fn_80016284(mirror.field_0x0));
        reflection = fn_8001E044(fn_8040B138(-yaw), reflection);
        reflection = fn_8001E044(fn_8040B1B0(-pitch), reflection);
        flip = lbl_805E0720;
        flip.values[2][2] = -1.0f;
        reflection = fn_8001E044(flip, reflection);
        reflection = fn_8001E044(fn_8040B1B0(pitch), reflection);
        reflection = fn_8001E044(fn_8040B138(yaw), reflection);
        reflection = fn_8001E044(
            fn_8040B034(Fn8040Vector3(mirror.field_0x0.x, mirror.field_0x0.y, mirror.field_0x0.z)),
            reflection);
        placement *= reflection;
    }
    for (int i = 0; i < points->count; i++, source++, destination++) {
        Fn8040Matrix34 transform;
        fn_800193B8(&transform, &source->rotation, 1);
        transform = fn_8001E044(fn_8001E044(placement, fn_8040B034(fn_800169F8(&source->position))),
                                transform);
        destination->position = fn_8001DFE8(fn_800496F8(&transform));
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
    Fn8040Vector3 low;
    Fn8040Vector3 *init = fn_8001DFCC(&low, &point->position);
    float highX = init->x;
    float highY = init->y;
    float highZ = init->z;
    for (int i = 0; i < points->count - 1; i++, point++) {
        UnkPathPoint_8001974C *next = point + 1;
        u32 flags = 0;
        if (point->position.x > next->position.x) {
            flags = s_lowerFlagX;
        }
        if (point->position.y > next->position.y) {
            flags |= s_lowerFlagY;
        }
        if (point->position.z > next->position.z) {
            flags |= s_lowerFlagZ;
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
        if (highX < next->position.x) {
            highX = next->position.x;
        }
        if (highY < next->position.y) {
            highY = next->position.y;
        }
        if (highZ < next->position.z) {
            highZ = next->position.z;
        }
    }
    point->field_0x1C = 0;
    points->field_0x10.x = highX;
    points->field_0x10.y = highY;
    points->field_0x10.z = highZ;
    points->field_0x20.x = low.x;
    points->field_0x20.y = low.y;
    points->field_0x20.z = low.z;
    fn_8001D514(collision, points, path, 1);
}

Fn8040Vector3 *fn_8001DFCC(Fn8040Vector3 *dst, const RwV3d *vector) {
    dst->x = vector->x;
    dst->y = vector->y;
    dst->z = vector->z;
    return dst;
}

RwV3d fn_8001DFE8(const Fn8040Vector3 &vector) {
    RwV3d result = {0.0f, 0.0f, 0.0f};
    result.x = vector.x;
    result.y = vector.y;
    result.z = vector.z;
    return result;
}

/* Rotation-order helper (behaviour inferred). */
extern "C" void fn_8001E070(Fn8040Matrix34 *matrix, const UnkRotation3 *rotation, int order) {
    switch (order) {
    case 0:
        if (rotation->z != 0.0f) {
            *matrix *= fn_8040B0C0(rotation->z);
        }
        if (rotation->y != 0.0f) {
            *matrix *= fn_8040B138(rotation->y);
        }
        if (rotation->x != 0.0f) {
            *matrix *= fn_8040B1B0(rotation->x);
        }
        break;
    case 1:
        if (rotation->z != 0.0f) {
            *matrix *= fn_8040B0C0(rotation->z);
        }
        if (rotation->x != 0.0f) {
            *matrix *= fn_8040B1B0(rotation->x);
        }
        if (rotation->y != 0.0f) {
            *matrix *= fn_8040B138(rotation->y);
        }
        break;
    case 2:
        if (rotation->y != 0.0f) {
            *matrix *= fn_8040B138(rotation->y);
        }
        if (rotation->x != 0.0f) {
            *matrix *= fn_8040B1B0(rotation->x);
        }
        if (rotation->z != 0.0f) {
            *matrix *= fn_8040B0C0(rotation->z);
        }
        break;
    }
}

void fn_8001E20C(UnkCollision_8001B494 *collision, UnkPathPoints_80016AAC **pointsList) {
    for (UnkPathPoints_80016AAC *points = *pointsList++; points != 0; points = *pointsList++) {
        fn_8001D514(collision, points, 0, 0);
    }
    UnkCollision_8001B494::iterator it;
    for (it = collision->begin(); it != collision->end(); it++) {
        UnkPathLink_80017E2C *link = *it;
        if (link->field_0x38 == 0) {
            link->fn_8001A058();
        }
        link->fn_80019E2C();
    }
}

void fn_8001E2DC(UnkCollision_8001B494 *collision, PathCtrl *path) {
    UnkPathLink_80017E2C *link = path->fn_80017DBC();
    if (link != 0) {
        delete link;
    } else {
        if (path->fn_80016B48()->field_0x34.size() != 0 ||
            path->fn_80016B48()->field_0x40.size() != 0) {
            /* The original evaluates both joint lists' sizes and discards the result, as a
             * compiled-out release-build assert would (behaviour inferred). */
        }
        delete path->fn_80016B48();
    }
}

void fn_8001E358(UnkCollision_8001B494 *collision) {
    /* Deleting a link record takes it out of the list, so step past it first. */
    UnkCollision_8001B494::iterator it;
    UnkCollision_8001B494::iterator current;
    for (it = collision->begin(); it != collision->end();) {
        current = it++;
        delete *current;
    }
    collision->clear();
}
