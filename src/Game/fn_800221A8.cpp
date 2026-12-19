#include "Game/RangeCapsule.h"
#include "Game/UnkWorld_80021B08.h"
#include "rw/rwmath.h"
#include <algorithm>
#include <cmath>

/* The distance between two points (placeholder name). The original calls an out-of-line copy of
 * it, placed after fn_80023B28 and std::sqrt, so it is an inline function first used there. */
extern "C" inline float fn_80024570(const RwV3d *a, const RwV3d *b) {
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

/* Moves a sphere of radius radius at center (relative to the start of the edge) along motion
 * against the edge from the origin to edge, the sphere counterpart of fn_800245C8 (behaviour from
 * its body). On a hit it returns true, shortens motion to the point of contact (or zeroes it when
 * the sphere already touches the edge) and stores, each when not null, the contact point, the
 * distance from the centre to it, a kind (1 on the edge, 2 at an end, 4 when the centre is on the
 * edge) and the end it touched (1 for the start, 0 for edge; left alone for a contact on the
 * edge). */
extern "C" bool fn_80023B28(const RwV3d *center, RwV3d *motion, const RwV3d *edge, RwV3d *contact,
                            float *distance, int *kind, int *end, float radius) {
    bool hitStart = false;
    float edgeLengthSq = edge->x * edge->x + edge->y * edge->y + edge->z * edge->z;

    if (edgeLengthSq < 0.001f) {
        /* A degenerate edge is a point. */
        if (fn_800245C8(center, motion, distance, radius)) {
            if (contact != 0) {
                contact->x = contact->y = contact->z = 0.0f;
            }
            if (kind != 0) {
                *kind = 2;
            }
            if (end != 0) {
                *end = 1;
            }
            return true;
        }
        return false;
    }

    float radiusSq = radius * radius;
    RwV3d normal;
    normal.x = edge->y * motion->z - edge->z * motion->y;
    normal.y = edge->z * motion->x - edge->x * motion->z;
    normal.z = edge->x * motion->y - edge->y * motion->x;
    float normalLengthSq = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
    float centerAlongNormal = normal.x * center->x + normal.y * center->y + normal.z * center->z;

    if (normalLengthSq < 0.001f) {
        /* The motion runs along the edge. */
        float t = (edge->x * center->x + edge->y * center->y + edge->z * center->z) / edgeLengthSq;
        RwV3d offset;
        offset.x = center->x - edge->x * t;
        offset.y = center->y - edge->y * t;
        offset.z = center->z - edge->z * t;
        float offsetSq = offset.x * offset.x + offset.y * offset.y + offset.z * offset.z;
        if (offsetSq > radiusSq) {
            return false;
        }
        if (0.0f <= t && t <= 1.0f) {
            motion->x = motion->y = motion->z = 0.0f;
            if (offsetSq < 0.001f) {
                if (contact != 0) {
                    *contact = *center;
                }
                if (distance != 0) {
                    *distance = 0.0f;
                }
                if (kind != 0) {
                    *kind = 4;
                }
                if (end != 0) {
                    *end = 1;
                }
            } else {
                if (contact != 0) {
                    contact->x = center->x - offset.x;
                    contact->y = center->y - offset.y;
                    contact->z = center->z - offset.z;
                }
                if (distance != 0) {
                    *distance = fn_80482300(&offset);
                }
                if (kind != 0) {
                    *kind = 1;
                }
            }
            return true;
        }
        if (t < 0.0f) {
            float hitDistance;
            if (fn_800245C8(center, motion, &hitDistance, radius)) {
                if (kind != 0) {
                    *kind = hitDistance < 0.001f ? 4 : 2;
                }
                if (distance != 0) {
                    *distance = hitDistance;
                }
                if (contact != 0) {
                    contact->x = contact->y = contact->z = 0.0f;
                }
                if (end != 0) {
                    *end = 1;
                }
                return true;
            }
            return false;
        } else if (t > 0.0f) {
            RwV3d fromEnd;
            fromEnd.x = center->x - edge->x;
            fromEnd.y = center->y - edge->y;
            fromEnd.z = center->z - edge->z;
            float hitDistance;
            if (fn_800245C8(&fromEnd, motion, &hitDistance, radius)) {
                if (kind != 0) {
                    *kind = hitDistance < 0.001f ? 4 : 2;
                }
                if (distance != 0) {
                    *distance = hitDistance;
                }
                if (contact != 0) {
                    *contact = *edge;
                }
                if (end != 0) {
                    *end = 0;
                }
                return true;
            }
            return false;
        }
    }

    float s = centerAlongNormal / normalLengthSq;
    float planeDistanceSq = centerAlongNormal * s;
    if (planeDistanceSq > radiusSq) {
        return false;
    }
    /* The centre projected onto the plane through the edge along the motion. */
    RwV3d inPlane;
    inPlane.x = center->x - normal.x * s;
    inPlane.y = center->y - normal.y * s;
    inPlane.z = center->z - normal.z * s;
    if (planeDistanceSq == radiusSq) {
        RwV3d hit;
        if (fn_80025E2C(&inPlane, motion, edge, &hit)) {
            if (contact != 0) {
                *contact = hit;
            }
            if (distance != 0) {
                *distance = fn_80024570(center, &hit);
            }
            if (kind != 0) {
                *kind = 1;
            }
            return true;
        }
        return false;
    }

    float remainingSq = radiusSq - planeDistanceSq;
    float along = edge->x * inPlane.x + edge->y * inPlane.y + edge->z * inPlane.z;
    float u = along / edgeLengthSq;
    RwV3d nearest;
    nearest.x = edge->x * u;
    nearest.y = edge->y * u;
    nearest.z = edge->z * u;
    RwV3d toEdge;
    toEdge.x = nearest.x - inPlane.x;
    toEdge.y = nearest.y - inPlane.y;
    toEdge.z = nearest.z - inPlane.z;
    float toEdgeSq = toEdge.x * toEdge.x + toEdge.y * toEdge.y + toEdge.z * toEdge.z;
    if (along <= 0.0f) {
        if (inPlane.x * inPlane.x + inPlane.y * inPlane.y + inPlane.z * inPlane.z <=
            0.001f + remainingSq) {
            if (contact != 0) {
                contact->x = contact->y = contact->z = 0.0f;
            }
            float startDistance = fn_80482300(center);
            if (distance != 0) {
                *distance = startDistance;
            }
            if (kind != 0) {
                *kind = startDistance < 0.001f ? 4 : 2;
            }
            if (end != 0) {
                *end = 1;
            }
            motion->x = motion->y = motion->z = 0.0f;
            return true;
        }
        if (inPlane.x * motion->x + inPlane.y * motion->y + inPlane.z * motion->z > 0.0f) {
            return false;
        }
    } else if (u >= 1.0f) {
        RwV3d toEnd;
        toEnd.x = edge->x - inPlane.x;
        toEnd.y = edge->y - inPlane.y;
        toEnd.z = edge->z - inPlane.z;
        if (toEnd.x * toEnd.x + toEnd.y * toEnd.y + toEnd.z * toEnd.z <= 0.001f + remainingSq) {
            if (contact != 0) {
                *contact = *edge;
            }
            float endDistance = fn_80024570(center, edge);
            if (distance != 0) {
                *distance = endDistance;
            }
            if (kind != 0) {
                *kind = endDistance < 0.001f ? 4 : 2;
            }
            if (end != 0) {
                *end = 0;
            }
            motion->x = motion->y = motion->z = 0.0f;
            return true;
        }
        if (toEnd.x * motion->x + toEnd.y * motion->y + toEnd.z * motion->z < 0.0f) {
            return false;
        }
    } else {
        if (0.001f + remainingSq >= toEdgeSq) {
            if (contact != 0) {
                *contact = nearest;
            }
            float edgeDistance = fn_80024570(center, &nearest);
            if (distance != 0) {
                *distance = edgeDistance;
            }
            if (kind != 0) {
                *kind = edgeDistance < 0.001f ? 4 : 1;
            }
            motion->x = motion->y = motion->z = 0.0f;
            return true;
        }
        if (toEdge.x * motion->x + toEdge.y * motion->y + toEdge.z * motion->z < 0.0f) {
            return false;
        }
    }

    /* Where the sphere first meets the line of the edge, then the edge itself. */
    bool inside = false;
    if (remainingSq >= toEdgeSq) {
        inside = true;
    }
    float scale = std::sqrt(remainingSq / toEdgeSq);
    toEdge.x *= scale;
    toEdge.y *= scale;
    toEdge.z *= scale;
    RwV3d touch;
    touch.x = inPlane.x + toEdge.x;
    touch.y = inPlane.y + toEdge.y;
    touch.z = inPlane.z + toEdge.z;
    RwV3d hit;
    if (!inside && fn_80025E2C(&touch, motion, edge, &hit)) {
        if (contact != 0) {
            *contact = hit;
        }
        motion->x = hit.x - touch.x;
        motion->y = hit.y - touch.y;
        motion->z = hit.z - touch.z;
        if (distance != 0) {
            RwV3d moved;
            moved.x = center->x + motion->x;
            moved.y = center->y + motion->y;
            moved.z = center->z + motion->z;
            *distance = fn_80024570(&moved, &hit);
        }
        if (kind != 0) {
            *kind = 1;
        }
        return true;
    }

    /* Otherwise the sphere can only meet one of the ends: take the nearer hit. */
    RwV3d startMotion = *motion;
    RwV3d endMotion = *motion;
    float startDistance;
    float endDistance;
    hitStart = fn_800245C8(center, &startMotion, &startDistance, radius);
    RwV3d fromEnd;
    fromEnd.x = center->x - edge->x;
    fromEnd.y = center->y - edge->y;
    fromEnd.z = center->z - edge->z;
    bool hitEnd = fn_800245C8(&fromEnd, &endMotion, &endDistance, radius);
    if (hitStart && hitEnd) {
        if (startDistance < endDistance) {
            hitEnd = false;
        } else {
            hitStart = false;
        }
    }
    if (hitStart) {
        *motion = startMotion;
        if (contact != 0) {
            contact->x = contact->y = contact->z = 0.0f;
        }
        if (distance != 0) {
            *distance = startDistance;
        }
        if (kind != 0) {
            *kind = 2;
        }
        if (end != 0) {
            *end = 1;
        }
        return true;
    }
    if (hitEnd) {
        *motion = endMotion;
        if (contact != 0) {
            *contact = *edge;
        }
        if (distance != 0) {
            *distance = endDistance;
        }
        if (kind != 0) {
            *kind = 2;
        }
        if (end != 0) {
            *end = 0;
        }
        return true;
    }
    return false;
}

bool fn_800245C8(const RwV3d *offset, RwV3d *motion, float *distance, float radius) {
    float lengthSq = offset->x * offset->x + offset->y * offset->y + offset->z * offset->z;
    float along = offset->x * motion->x + offset->y * motion->y + offset->z * motion->z;
    float motionSq = motion->x * motion->x + motion->y * motion->y + motion->z * motion->z;
    float radiusSq = radius * radius;
    int hits = 0;

    if (lengthSq <= 0.001f + radiusSq) {
        motion->x = motion->y = motion->z = 0.0f;
        if (distance != 0) {
            *distance = std::sqrt(lengthSq);
        }
        return true;
    }
    /* A motion that does not point towards the centre cannot reach the surface. */
    if (along >= 0.0f) {
        return false;
    }

    float root0;
    float root1;
    if (!fn_8003B7AC(&root0, &root1, motionSq, 2.0f * along, lengthSq - radiusSq)) {
        return false;
    }
    if (0.0f <= root0 && root0 <= 1.0f) {
        hits = 1;
    }
    if (0.0f <= root1 && root1 <= 1.0f) {
        hits |= 2;
    }
    if (hits == 0) {
        return false;
    }
    if (distance != 0) {
        *distance = radius;
    }
    switch (hits) {
    case 1:
        motion->x *= root0;
        motion->y *= root0;
        motion->z *= root0;
        return true;
    case 2:
        motion->x *= root1;
        motion->y *= root1;
        motion->z *= root1;
        return true;
    case 3:
        /* Both roots lie on the motion: stop at the nearer one. */
        motion->x *= std::min(root0, root1);
        motion->y *= std::min(root0, root1);
        motion->z *= std::min(root0, root1);
        return true;
    }
    return false;
}

/* Returns whether direction is nearly parallel to normal ((direction . normal)^2 above 0.9999 of
 * direction . direction, so normal is taken to be of unit length) and point lies within the plane
 * through origin with that normal, up to 0.0001 of the largest coordinate of their difference
 * (behaviour from its body; names are placeholders). */
extern "C" bool fn_8002483C(const Fn8040Vector3 *point, const Fn8040Vector3 *direction,
                            const Fn8040Vector3 *origin, const Fn8040Vector3 *normal) {
    float lengthSq =
        direction->x * direction->x + direction->y * direction->y + direction->z * direction->z;
    float along = direction->x * normal->x + direction->y * normal->y + direction->z * normal->z;

    if (along * along > 0.9999f * lengthSq) {
        Fn8040Vector3 offset(point->x - origin->x, point->y - origin->y, point->z - origin->z);
        float tolerance = 0.0001f * std::max(std::max(fn_8000A980(offset.x), fn_8000A980(offset.y)),
                                             fn_8000A980(offset.z));
        return fn_8000A980(fn_8040CF90(*normal, offset)) < tolerance;
    }
    return false;
}

/* Returns the squared distance from point to the segment from the origin to end and stores the
 * nearest point of the segment in nearest when it is not null (behaviour from its body). */
extern "C" float fn_80024968(const RwV3d *point, const RwV3d *end, RwV3d *nearest) {
    float along = point->x * end->x + point->y * end->y + point->z * end->z;

    if (along > 0.0f) {
        float lengthSq = end->x * end->x + end->y * end->y + end->z * end->z;
        if (lengthSq < 0.001f) {
            if (nearest != 0) {
                nearest->x = nearest->y = nearest->z = 0.0f;
            }
            return point->x * point->x + point->y * point->y + point->z * point->z;
        }
        if (along >= lengthSq) {
            if (nearest != 0) {
                *nearest = *end;
            }
            float dx = point->x - end->x;
            float dy = point->y - end->y;
            float dz = point->z - end->z;
            return dx * dx + dy * dy + dz * dz;
        }
        float t = along / lengthSq;
        float x = t * end->x;
        float y = t * end->y;
        float z = t * end->z;
        if (nearest != 0) {
            nearest->x = x;
            nearest->y = y;
            nearest->z = z;
        }
        float dx = point->x - x;
        float dy = point->y - y;
        float dz = point->z - z;
        return dx * dx + dy * dy + dz * dz;
    }
    if (nearest != 0) {
        nearest->x = nearest->y = nearest->z = 0.0f;
    }
    return point->x * point->x + point->y * point->y + point->z * point->z;
}

bool fn_800259C0(const Fn8040Vector3 *point, const Fn8040Vector3 *motion, const Fn8040Vector3 *axis,
                 Fn8040Vector3 *result) {
    Fn8040Vector3 end = *point + *motion;
    float pointScale =
        std::max(std::max(fn_8000A980(point->x), fn_8000A980(point->y)), fn_8000A980(point->z));
    float motionScale =
        std::max(std::max(fn_8000A980(motion->x), fn_8000A980(motion->y)), fn_8000A980(motion->z));
    float axisScale =
        std::max(std::max(fn_8000A980(axis->x), fn_8000A980(axis->y)), fn_8000A980(axis->z));
    Fn8040Vector3 cross = fn_8040CFB8(*axis, *motion);

    float tolerance = 0.0001f * (axisScale * motionScale);
    if (fn_8000A980(cross.x) <= tolerance && fn_8000A980(cross.y) <= tolerance &&
        fn_8000A980(cross.z) <= tolerance) {
        /* The motion runs along the axis: it meets the segment only when the point lies on the
         * axis line, and then the segment's part it reaches decides the result. */
        cross = fn_8040CFB8(*axis, *point);
        tolerance = 0.0001f * (axisScale * pointScale);
        if (fn_8000A980(cross.x) <= tolerance && fn_8000A980(cross.y) <= tolerance &&
            fn_8000A980(cross.z) <= tolerance) {
            float startAlong = fn_8040CF90(*axis, *point);
            float endAlong = fn_8040CF90(*axis, end);
            float axisLengthSq = fn_8040CF2C(*axis);
            if ((startAlong < 0.0f && endAlong < 0.0f) ||
                (startAlong > axisLengthSq && endAlong > axisLengthSq)) {
                return false;
            }
            if (0.0f <= startAlong && startAlong <= axisLengthSq) {
                if (result != 0) {
                    *result = *point;
                }
                return true;
            }
            if (0.0f <= endAlong && endAlong <= axisLengthSq) {
                if (startAlong < 0.0f) {
                    if (result != 0) {
                        *result = lbl_805E07A0;
                    }
                    return true;
                }
                if (result != 0) {
                    *result = *axis;
                }
                return true;
            }
            if (startAlong < 0.0f) {
                if (result != 0) {
                    *result = lbl_805E07A0;
                }
            } else if (result != 0) {
                *result = *axis;
            }
            return true;
        }
    }

    Fn8040Vector3 normal = fn_8040CFB8(*axis, cross);
    if (fn_8040CF90(*point, normal) * fn_8040CF90(end, normal) > 0.0f) {
        return false;
    }
    normal = fn_8040CFB8(*motion, cross);
    Fn8040Vector3 toAxis = *axis - *point;
    float before = -fn_8040CF90(*point, normal);
    float after = fn_8040CF90(toAxis, normal);
    if (before * after > 0.0f) {
        return false;
    }
    if (result != 0) {
        *result = *axis * fn_8000A980(before / (before - after));
    }
    return true;
}

/* The RwV3d counterpart of fn_800259C0 with the vector arithmetic written out: moves point along
 * motion and stores in result where it meets the segment from the origin to axis, returning
 * whether it does (behaviour from its body; roles as in fn_800259C0). */
bool fn_80025E2C(const RwV3d *point, const RwV3d *motion, const RwV3d *axis, RwV3d *result) {
    RwV3d end;
    end.x = point->x + motion->x;
    end.y = point->y + motion->y;
    end.z = point->z + motion->z;
    float pointScale =
        std::max(std::max(RwRealAbs(point->x), RwRealAbs(point->y)), RwRealAbs(point->z));
    float motionScale =
        std::max(std::max(RwRealAbs(motion->x), RwRealAbs(motion->y)), RwRealAbs(motion->z));
    float axisScale =
        std::max(std::max(RwRealAbs(axis->x), RwRealAbs(axis->y)), RwRealAbs(axis->z));

    RwV3d cross;
    cross.x = axis->y * motion->z - axis->z * motion->y;
    cross.y = axis->z * motion->x - axis->x * motion->z;
    cross.z = axis->x * motion->y - axis->y * motion->x;
    float tolerance = 0.0001f * (axisScale * motionScale);
    if (RwRealAbs(cross.x) <= tolerance && RwRealAbs(cross.y) <= tolerance &&
        RwRealAbs(cross.z) <= tolerance) {
        /* The motion runs along the axis (see fn_800259C0). */
        cross.x = axis->y * point->z - axis->z * point->y;
        cross.y = axis->z * point->x - axis->x * point->z;
        cross.z = axis->x * point->y - axis->y * point->x;
        tolerance = 0.0001f * (axisScale * pointScale);
        if (RwRealAbs(cross.x) <= tolerance && RwRealAbs(cross.y) <= tolerance &&
            RwRealAbs(cross.z) <= tolerance) {
            float startAlong = axis->x * point->x + axis->y * point->y + axis->z * point->z;
            float endAlong = axis->x * end.x + axis->y * end.y + axis->z * end.z;
            float axisLengthSq = axis->x * axis->x + axis->y * axis->y + axis->z * axis->z;
            if ((startAlong < 0.0f && endAlong < 0.0f) ||
                (startAlong > axisLengthSq && endAlong > axisLengthSq)) {
                return false;
            }
            if (0.0f <= startAlong && startAlong <= axisLengthSq) {
                if (result != 0) {
                    *result = *point;
                }
                return true;
            }
            if (0.0f <= endAlong && endAlong <= axisLengthSq) {
                if (startAlong < 0.0f) {
                    if (result != 0) {
                        result->x = 0.0f;
                        result->y = 0.0f;
                        result->z = 0.0f;
                    }
                    return true;
                }
                if (result != 0) {
                    *result = *axis;
                }
                return true;
            }
            if (startAlong < 0.0f) {
                if (result != 0) {
                    result->x = result->y = result->z = 0.0f;
                }
            } else if (result != 0) {
                *result = *axis;
            }
            return true;
        }
    }

    RwV3d normal;
    normal.x = axis->y * cross.z - axis->z * cross.y;
    normal.y = axis->z * cross.x - axis->x * cross.z;
    normal.z = axis->x * cross.y - axis->y * cross.x;
    if ((point->x * normal.x + point->y * normal.y + point->z * normal.z) *
            (end.x * normal.x + end.y * normal.y + end.z * normal.z) >
        0.0f) {
        return false;
    }
    normal.x = motion->y * cross.z - motion->z * cross.y;
    normal.y = motion->z * cross.x - motion->x * cross.z;
    normal.z = motion->x * cross.y - motion->y * cross.x;
    float before = -(point->x * normal.x + point->y * normal.y + point->z * normal.z);
    float after = (axis->x - point->x) * normal.x + (axis->y - point->y) * normal.y +
                  (axis->z - point->z) * normal.z;
    if (before * after > 0.0f) {
        return false;
    }
    if (result != 0) {
        float t = before / (before - after);
        result->x = axis->x * RwRealAbs(t);
        result->y = axis->y * RwRealAbs(t);
        result->z = axis->z * RwRealAbs(t);
    }
    return true;
}
