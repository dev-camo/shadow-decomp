/* Sweeps of spheres against triangles, edges and points (behaviour from the bodies; the original
 * file name is unknown). Addresses in comments are USA (GUPE8P) ones.
 *
 * NonMatching in all three regions: 10 of the original object's 15 functions are identical.
 * fn_800221A8 has the original's size and saves the same registers, but its frame is 0x170 bytes
 * against the original's 0x180. Apart from the stack offsets that follow from that, its first 150
 * instructions (the box tests and edge setup) differ only in register numbers, and later code
 * differs in register allocation and instruction order. fn_80023B28 (0xA10 bytes against the
 * original's 0xA28) and fn_80024AC8 (0xEC0 against 0xEF8) differ in register allocation and size,
 * fn_80025E2C in register numbers and one register copy, and fn_80024570 in scheduling (see their
 * comments). In fn_80023B28 only the start differs: the original keeps the normal in a stack slot
 * (its frame is 16 bytes larger), stores it there and loads the edge's components again for it
 * after the degenerate-edge test, where this build keeps the normal and the components from the
 * edge's length in registers. Most of fn_80024AC8's size difference is 0.001 + radiusSq: this
 * build computes it once for the test before the region switch and keeps it in a register, while
 * the original computes it again in each of the six cases that test it, loading the constant and
 * adding each time. The build also emits weak copies the original keeps in other files (sqrtf,
 * std::sqrt, Fn8040Vector3's copy constructor and assignment, CollisionResultList::fn_8001EDEC and
 * UnkProbeIterator_80027374's constructor). */
#include "Game/RangeCapsule.h"
#include "Game/RangeTriangle.h"
#include "Game/UnkWorld_80021B08.h"
#include "rw/rwmath.h"
#include <algorithm>
#include <cmath>

/* Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first), so these are used before they are defined. */
extern "C" bool fn_80023B28(const RwV3d *center, RwV3d *motion, const RwV3d *edge, RwV3d *contact,
                            float *distance, int *kind, int *end, float radius);
extern "C" bool fn_8002483C(const Fn8040Vector3 *point, const Fn8040Vector3 *direction,
                            const Fn8040Vector3 *origin, const Fn8040Vector3 *normal);
extern "C" float fn_80024968(const RwV3d *point, const RwV3d *end, RwV3d *nearest);
extern "C" void fn_80024AA8(const RwV3d *edge1, const RwV3d *edge2, const RwV3d *point,
                            const RwV3d *normal, float *u, float *v);

/* The distance between two points (placeholder name). The original calls an out-of-line copy of
 * it (USA (GUPE8P) 0x80024570), placed after fn_80023B28 and fn_80024550, which is consistent with
 * an inline function first used in fn_80023B28. The original sums the three squares without fused
 * multiply-adds, which the products written as separate statements reproduce. Not matching (7
 * words): the first subtraction is scheduled one load later here, dx and dy take each other's
 * registers, and the third subtraction comes after the link register store instead of before it. */
extern "C" inline float fn_80024570(const RwV3d *a, const RwV3d *b) {
    float dx = a->x - b->x;
    float dy = a->y - b->y;
    float dz = a->z - b->z;
    float xx = dx * dx;
    float yy = dy * dy;
    float zz = dz * dz;
    return std::sqrt(xx + yy + zz);
}

/* The square root of x (placeholder name). The original calls an out-of-line copy of it at
 * 0x80024550, right after fn_80023B28, its only caller, which is consistent with an inline function.
 * Its body is that of std::sqrt(float), but it is a separate function: std::sqrt's kept copy is at
 * 0x8000FEE4, called from fn_80024570 and fn_800245C8. Its real name is unknown. */
extern "C" inline float fn_80024550(float x) {
    return sqrtf(x);
}

/* Returns whether corner lies within 0.0001 in front of the plane through point with normal.
 * An inferred helper: fn_800221A8 and fn_80024AC8 make this test for each corner against each
 * plane, and the inline form gives their code more closely than the test written out. The corner
 * comes first: arguments are evaluated right to left, and in both the original loads each corner
 * after the call that returns the plane's normal. */
static inline bool IsBehind(const RwV3d *corner, const Fn8040Vector3 &normal,
                            const Fn8040Vector3 &point) {
    return normal.x * (corner->x - point.x) + normal.y * (corner->y - point.y) +
               normal.z * (corner->z - point.z) <
           0.0001f;
}

/* Adds corner to contact when contact is not null. */
static inline void AddCorner(RwV3d *contact, RwV3d **corners, int corner) {
    if (contact != 0) {
        contact->x += corners[corner]->x;
        contact->y += corners[corner]->y;
        contact->z += corners[corner]->z;
    }
}

/* The RwV3d counterpart of fn_800259C0 with the vector arithmetic written out: moves point along
 * motion and stores in result where it meets the segment from the origin to axis, returning
 * whether it does (behaviour from its body; roles as in fn_800259C0).
 * Not matching: 0x608 bytes against the original's 0x604. The instructions differ only in
 * register numbers, except that this build copies t to another register before negating it for
 * result->z, where the original negates it in place (t is not used afterwards). Writing the
 * division out in each of the three products instead of t gives the original's instructions,
 * at the cost of writing the same division three times. */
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
                (axisLengthSq < startAlong && axisLengthSq < endAlong)) {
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

bool fn_800259C0(const Fn8040Vector3 *point, const Fn8040Vector3 *motion, const Fn8040Vector3 *axis,
                 Fn8040Vector3 *result) {
    Fn8040Vector3 end = *point + *motion;
    float motionScale;
    float pointScale =
        std::max(std::max(fn_8000A980(point->x), fn_8000A980(point->y)), fn_8000A980(point->z));
    motionScale =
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
                (axisLengthSq < startAlong && axisLengthSq < endAlong)) {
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
    float side = fn_8040CF90(*point, normal);
    if (side * fn_8040CF90(end, normal) > 0.0f) {
        return false;
    }
    normal = fn_8040CFB8(*motion, cross);
    Fn8040Vector3 toAxis = *axis - *point;
    side = -fn_8040CF90(*point, normal);
    float after = fn_8040CF90(toAxis, normal);
    if (side * after > 0.0f) {
        return false;
    }
    if (result != 0) {
        *result = *axis * fn_8000A980(side / (side - after));
    }
    return true;
}

/* Tests the sphere, resting with the motion it started with, against the triangle with corners
 * corners[0..2] (behaviour from its body; see the declaration). It returns false when the
 * triangle lies behind a plane of list or a hit of previous, when motion points away from the
 * triangle's front, or when the sphere does not reach the triangle. Otherwise it stores the
 * nearest point of the triangle in contact and its distance from the centre in distance (each
 * when not null), and in kind and index how the sphere touches it: 0 on the face, 1 on the edge
 * from corner index, 2 at corner index. */
bool fn_80024AC8(RwSphere *sphere, RwV3d **corners, RwV3d *contact, float *distance, int *kind,
                 int *index, UnkProbeList_80023AF0 *list,
                 SonicteamUSA::System::Collision::CollisionResultList *previous, float radius,
                 RwV3d *motion, bool arg9, bool arg10) {
    Fn8040Vector3 edge1;
    edge1.x = corners[1]->x - corners[0]->x;
    float relX = sphere->center.x - corners[0]->x;
    edge1.y = corners[1]->y - corners[0]->y;
    float relY = sphere->center.y - corners[0]->y;
    edge1.z = corners[1]->z - corners[0]->z;
    float relZ = sphere->center.z - corners[0]->z;
    Fn8040Vector3 edge2;
    edge2.x = corners[2]->x - corners[0]->x;
    edge2.y = corners[2]->y - corners[0]->y;
    edge2.z = corners[2]->z - corners[0]->z;
    Fn8040Vector3 normal;
    normal.x = edge1.y * edge2.z - edge1.z * edge2.y;
    normal.y = edge1.z * edge2.x - edge1.x * edge2.z;
    normal.z = edge1.x * edge2.y - edge1.y * edge2.x;

    if (list != 0) {
        for (UnkProbeList_80023AF0::iterator it = list->begin(); it != list->end(); it++) {
            const UnkProbePlane_80023AF0 &plane = *it;
            if (!arg10) {
                if (IsBehind(corners[0], plane.normal, plane.point) &&
                    IsBehind(corners[1], plane.normal, plane.point) &&
                    IsBehind(corners[2], plane.normal, plane.point)) {
                    return false;
                }
            } else if (fn_8002483C(reinterpret_cast<const Fn8040Vector3 *>(corners[0]), &normal,
                                   &plane.point, &plane.normal)) {
                return false;
            }
        }
    }

    if (previous != 0) {
        UnkProbeIterator_80027374 it;
        for (it = previous->fn_8001EE04(); it != previous->fn_8001EDEC(); fn_80027374(&it, 0)) {
            SonicteamUSA::System::Collision::CollisionResult *node = it.node;
            SonicteamUSA::System::Range::RangeBase *range = node->field_0xC;
            if (range->field_0x14 == -1) {
                if (!arg10) {
                    UnkProbeHit_8001E9BC *hit = node->hit;
                    if (hit != 0) {
                        const Fn8040Vector3 *point = fn_8001E9BC(hit);
                        SonicteamUSA::System::Range::RangeTriangle *triangle =
                            static_cast<SonicteamUSA::System::Range::RangeTriangle *>(range);
                        if (IsBehind(corners[0], *triangle->fn_80035E2C(), *point) &&
                            IsBehind(corners[1], *triangle->fn_80035E2C(), *point) &&
                            IsBehind(corners[2], *triangle->fn_80035E2C(), *point)) {
                            return false;
                        }
                    }
                } else {
                    UnkProbeHit_8001E9BC *hit = node->hit;
                    if (hit != 0) {
                        const Fn8040Vector3 *point = fn_8001E9BC(hit);
                        if (fn_8002483C(reinterpret_cast<const Fn8040Vector3 *>(corners[0]),
                                        &normal, point, fn_800266D4(hit))) {
                            return false;
                        }
                    }
                }
            } else if (!arg10) {
                if (arg9) {
                    UnkProbeHit_8001E9BC *hit = node->hit;
                    if (hit != 0) {
                        const Fn8040Vector3 *point = fn_8001E9BC(hit);
                        const Fn8040Vector3 *hitNormal = fn_800266D4(hit);
                        if (IsBehind(corners[0], *hitNormal, *point) &&
                            IsBehind(corners[1], *hitNormal, *point) &&
                            IsBehind(corners[2], *hitNormal, *point)) {
                            return false;
                        }
                    }
                }
            } else {
                UnkProbeHit_8001E9BC *hit = node->hit;
                if (hit != 0) {
                    const Fn8040Vector3 *point = fn_8001E9BC(hit);
                    if (fn_8002483C(reinterpret_cast<const Fn8040Vector3 *>(corners[0]), &normal,
                                    point, fn_800266D4(hit))) {
                        return false;
                    }
                }
            }
        }
    }

    if (motion != 0 &&
        motion->x * normal.x + motion->y * normal.y + motion->z * normal.z >= -0.0001f) {
        return false;
    }
    float centerAlong = relX * normal.x + relY * normal.y + relZ * normal.z;
    if (!arg10 && centerAlong < 0.0f) {
        return false;
    }

    /* The centre's offset from the plane and its projection onto it. */
    float projX;
    float projY;
    float projZ;
    Fn8040Vector3 inPlane;
    float projSq;
    float normalSq = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
    if (normalSq > 0.001f) {
        float s = centerAlong / normalSq;
        projY = normal.y * s;
        projX = normal.x * s;
        projZ = normal.z * s;
        inPlane.x = relX - projX;
        inPlane.y = relY - projY;
        inPlane.z = relZ - projZ;
        projSq = projX * projX + projY * projY + projZ * projZ;
    } else {
        projZ = 0.0f;
        projY = projZ;
        projX = projZ;
        inPlane.x = relX;
        inPlane.y = relY;
        inPlane.z = relZ;
        projSq = projZ;
    }
    float radiusSq = radius * radius;
    if (0.001f + radiusSq < projSq) {
        return false;
    }

    /* Which part of the triangle is nearest: 1 the face, 2, 4 and 8 the edges from corner 0 to
     * 1, from 0 to 2 and from 1 to 2, 0x10, 0x20 and 0x40 the corners. */
    float u;
    float v;
    fn_80020F48(&edge1, &edge2, &inPlane, &normal, &u, &v);
    int region;
    if (u < 0.0f) {
        if (v < 0.0f) {
            if (edge1.x * edge2.x + edge1.y * edge2.y + edge1.z * edge2.z < 0.0f) {
                if (edge1.x * relX + edge1.y * relY + edge1.z * relZ > 0.0f) {
                    region = 2;
                } else if (edge2.x * relX + edge2.y * relY + edge2.z * relZ > 0.0f) {
                    region = 4;
                } else {
                    region = 0x10;
                }
            } else {
                region = 0x10;
            }
        } else if (u + v > 1.0f) {
            float sideX = edge1.x - edge2.x;
            float sideY = edge1.y - edge2.y;
            float sideZ = edge1.z - edge2.z;
            if (edge2.x * sideX + edge2.y * sideY + edge2.z * sideZ > 0.0f) {
                float toX = relX - edge2.x;
                float toY = relY - edge2.y;
                float toZ = relZ - edge2.z;
                if (edge2.x * toX + edge2.y * toY + edge2.z * toZ < 0.0f) {
                    region = 4;
                } else if (sideX * toX + sideY * toY + sideZ * toZ > 0.0f) {
                    region = 8;
                } else {
                    region = 0x40;
                }
            } else {
                region = 0x40;
            }
        } else {
            region = 4;
        }
    } else if (v < 0.0f) {
        if (u + v > 1.0f) {
            float sideX = edge2.x - edge1.x;
            float sideY = edge2.y - edge1.y;
            float sideZ = edge2.z - edge1.z;
            if (edge1.x * sideX + edge1.y * sideY + edge1.z * sideZ > 0.0f) {
                float toX = relX - edge1.x;
                float toY = relY - edge1.y;
                float toZ = relZ - edge1.z;
                if (edge1.x * toX + edge1.y * toY + edge1.z * toZ < 0.0f) {
                    region = 2;
                } else if (sideX * toX + sideY * toY + sideZ * toZ > 0.0f) {
                    region = 8;
                } else {
                    region = 0x20;
                }
            } else {
                region = 0x20;
            }
        } else {
            region = 2;
        }
    } else if (u + v > 1.0f) {
        region = 8;
    } else {
        region = 1;
    }

    Fn8040Vector3 nearest;
    RwV3d onEdge;
    switch (region) {
    case 1:
        nearest.Set(sphere->center.x - projX, sphere->center.y - projY, sphere->center.z - projZ);
        if (kind != 0) {
            *kind = 0;
            if (index != 0) {
                *index = 0;
            }
        }
        break;
    case 0x10:
        if (0.001f + radiusSq < relX * relX + relY * relY + relZ * relZ) {
            return false;
        }
        nearest.Set(sphere->center.x - relX, sphere->center.y - relY, sphere->center.z - relZ);
        if (kind != 0) {
            *kind = 2;
            if (index != 0) {
                *index = 0;
            }
        }
        break;
    case 0x20:
        relY -= edge1.y;
        relX -= edge1.x;
        relZ -= edge1.z;
        if (0.001f + radiusSq < relX * relX + relY * relY + relZ * relZ) {
            return false;
        }
        nearest.Set(sphere->center.x - relX, sphere->center.y - relY, sphere->center.z - relZ);
        if (kind != 0) {
            *kind = 2;
            if (index != 0) {
                *index = 1;
            }
        }
        break;
    case 0x40:
        relY -= edge2.y;
        relX -= edge2.x;
        relZ -= edge2.z;
        if (0.001f + radiusSq < relX * relX + relY * relY + relZ * relZ) {
            return false;
        }
        nearest.Set(sphere->center.x - relX, sphere->center.y - relY, sphere->center.z - relZ);
        if (kind != 0) {
            *kind = 2;
            if (index != 0) {
                *index = 2;
            }
        }
        break;
    case 2: {
        float along = relX * edge1.x + relY * edge1.y + relZ * edge1.z;
        float distanceSq;
        if (along > 0.0f) {
            float edgeSq = edge1.x * edge1.x + edge1.y * edge1.y + edge1.z * edge1.z;
            if (edgeSq < 0.001f) {
                distanceSq = relX * relX + relY * relY + relZ * relZ;
            } else if (along >= edgeSq) {
                float dx = relX - edge1.x;
                float dy = relY - edge1.y;
                float dz = relZ - edge1.z;
                distanceSq = dx * dx + dy * dy + dz * dz;
            } else {
                float t = along / edgeSq;
                float dx = relX - t * edge1.x;
                float dy = relY - t * edge1.y;
                float dz = relZ - t * edge1.z;
                distanceSq = dx * dx + dy * dy + dz * dz;
            }
        } else {
            distanceSq = relX * relX + relY * relY + relZ * relZ;
        }
        if (0.001f + radiusSq < distanceSq) {
            return false;
        }
        RwV3d onPlane;
        onPlane.x = relX - projX;
        onPlane.y = relY - projY;
        onPlane.z = relZ - projZ;
        fn_80024968(&onPlane, reinterpret_cast<const RwV3d *>(&edge1), &onEdge);
        nearest.Set(onEdge.x - relX, onEdge.y - relY, onEdge.z - relZ);
        nearest.Set(nearest.x + sphere->center.x, nearest.y + sphere->center.y,
                    nearest.z + sphere->center.z);
        if (kind != 0) {
            *kind = 1;
            if (index != 0) {
                *index = 0;
            }
        }
        break;
    }
    case 4: {
        float along = relX * edge2.x + relY * edge2.y + relZ * edge2.z;
        float distanceSq;
        if (along > 0.0f) {
            float edgeSq = edge2.x * edge2.x + edge2.y * edge2.y + edge2.z * edge2.z;
            if (edgeSq < 0.001f) {
                distanceSq = relX * relX + relY * relY + relZ * relZ;
            } else if (along >= edgeSq) {
                float dx = relX - edge2.x;
                float dy = relY - edge2.y;
                float dz = relZ - edge2.z;
                distanceSq = dx * dx + dy * dy + dz * dz;
            } else {
                float t = along / edgeSq;
                float dx = relX - t * edge2.x;
                float dy = relY - t * edge2.y;
                float dz = relZ - t * edge2.z;
                distanceSq = dx * dx + dy * dy + dz * dz;
            }
        } else {
            distanceSq = relX * relX + relY * relY + relZ * relZ;
        }
        if (0.001f + radiusSq < distanceSq) {
            return false;
        }
        RwV3d onPlane;
        onPlane.x = relX - projX;
        onPlane.y = relY - projY;
        onPlane.z = relZ - projZ;
        fn_80024968(&onPlane, reinterpret_cast<const RwV3d *>(&edge2), &onEdge);
        nearest.Set(onEdge.x - relX, onEdge.y - relY, onEdge.z - relZ);
        nearest.Set(nearest.x + sphere->center.x, nearest.y + sphere->center.y,
                    nearest.z + sphere->center.z);
        if (kind != 0) {
            *kind = 1;
            if (index != 0) {
                *index = 1;
            }
        }
        break;
    }
    case 8: {
        relY -= edge1.y;
        edge2.y -= edge1.y;
        relX -= edge1.x;
        edge2.x -= edge1.x;
        edge2.z -= edge1.z;
        relZ -= edge1.z;
        float along = relX * edge2.x + relY * edge2.y + relZ * edge2.z;
        float distanceSq;
        if (along > 0.0f) {
            float edgeSq = edge2.x * edge2.x + edge2.y * edge2.y + edge2.z * edge2.z;
            if (edgeSq < 0.001f) {
                distanceSq = relX * relX + relY * relY + relZ * relZ;
            } else if (along >= edgeSq) {
                float dx = relX - edge2.x;
                float dy = relY - edge2.y;
                float dz = relZ - edge2.z;
                distanceSq = dx * dx + dy * dy + dz * dz;
            } else {
                float t = along / edgeSq;
                float dx = relX - t * edge2.x;
                float dy = relY - t * edge2.y;
                float dz = relZ - t * edge2.z;
                distanceSq = dx * dx + dy * dy + dz * dz;
            }
        } else {
            distanceSq = relX * relX + relY * relY + relZ * relZ;
        }
        if (0.001f + radiusSq < distanceSq) {
            return false;
        }
        RwV3d onPlane;
        onPlane.x = relX - projX;
        onPlane.y = relY - projY;
        onPlane.z = relZ - projZ;
        fn_80024968(&onPlane, reinterpret_cast<const RwV3d *>(&edge2), &onEdge);
        nearest.Set(onEdge.x - relX, onEdge.y - relY, onEdge.z - relZ);
        nearest.Set(nearest.x + sphere->center.x, nearest.y + sphere->center.y,
                    nearest.z + sphere->center.z);
        if (kind != 0) {
            *kind = 1;
            if (index != 0) {
                *index = 2;
            }
        }
        break;
    }
    }

    if (contact != 0) {
        contact->x = nearest.x;
        contact->y = nearest.y;
        contact->z = nearest.z;
    }
    if (distance != 0) {
        *distance = fn_80024570(&sphere->center, reinterpret_cast<const RwV3d *>(&nearest));
    }
    return true;
}

/* Solves for the triangle coordinates of point: takes RenderWare vectors and passes them to
 * fn_80020F48. Not inline: fn_800221A8 calls it, and it sits between fn_80024AC8 and fn_80024968
 * in address order, where a function defined at this point is placed. */
extern "C" void fn_80024AA8(const RwV3d *edge1, const RwV3d *edge2, const RwV3d *point,
                            const RwV3d *normal, float *u, float *v) {
    fn_80020F48(reinterpret_cast<const Fn8040Vector3 *>(edge1),
                reinterpret_cast<const Fn8040Vector3 *>(edge2),
                reinterpret_cast<const Fn8040Vector3 *>(point),
                reinterpret_cast<const Fn8040Vector3 *>(normal), u, v);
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
            float dx = point->x - end->x;
            float dy = point->y - end->y;
            float dz = point->z - end->z;
            if (nearest != 0) {
                *nearest = *end;
            }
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

bool fn_800245C8(const RwV3d *offset, RwV3d *motion, float *distance, float radius) {
    float along = offset->x * motion->x + offset->y * motion->y + offset->z * motion->z;
    float motionSq = motion->x * motion->x + motion->y * motion->y + motion->z * motion->z;
    float lengthSq = offset->x * offset->x + offset->y * offset->y + offset->z * offset->z;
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
    if (fn_8003B7AC(&root0, &root1, motionSq, 2.0f * along, lengthSq - radiusSq)) {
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
            /* Both roots lie on the motion: stop at the nearer one. The original compares the
             * roots again for each component instead of keeping the nearer one in a local. */
            motion->x *= root0 < root1 ? root0 : root1;
            motion->y *= root0 < root1 ? root0 : root1;
            motion->z *= root0 < root1 ? root0 : root1;
            return true;
        }
    }
    return false;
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
    /* Declared together: the original gives the vectors stack slots in this order. */
    RwV3d normal;
    RwV3d inPlane;
    RwV3d hit;
    RwV3d offset;
    RwV3d fromEnd;
    RwV3d nearest;
    RwV3d touch;
    RwV3d moved;
    bool inside = false;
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
    normal.x = edge->y * motion->z - edge->z * motion->y;
    normal.y = edge->z * motion->x - edge->x * motion->z;
    normal.z = edge->x * motion->y - edge->y * motion->x;
    float normalLengthSq = normal.x * normal.x + normal.y * normal.y + normal.z * normal.z;
    float centerAlongNormal = normal.x * center->x + normal.y * center->y + normal.z * center->z;

    if (normalLengthSq < 0.001f) {
        /* The motion runs along the edge. */
        float t = (edge->x * center->x + edge->y * center->y + edge->z * center->z) / edgeLengthSq;
        /* The point on the edge first, then the offset: the original subtracts the products
         * instead of fusing the multiply and subtract. */
        float alongX = edge->x * t;
        float alongY = edge->y * t;
        float alongZ = edge->z * t;
        offset.x = center->x - alongX;
        offset.y = center->y - alongY;
        offset.z = center->z - alongZ;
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
                    if (hitDistance < 0.001f) {
                        *kind = 4;
                    } else {
                        *kind = 2;
                    }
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
            fromEnd.x = center->x - edge->x;
            fromEnd.y = center->y - edge->y;
            fromEnd.z = center->z - edge->z;
            float hitDistance;
            if (fn_800245C8(&fromEnd, motion, &hitDistance, radius)) {
                if (kind != 0) {
                    if (hitDistance < 0.001f) {
                        *kind = 4;
                    } else {
                        *kind = 2;
                    }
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
    inPlane.x = center->x - normal.x * s;
    inPlane.y = center->y - normal.y * s;
    inPlane.z = center->z - normal.z * s;
    if (planeDistanceSq == radiusSq) {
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
                if (startDistance < 0.001f) {
                    *kind = 4;
                } else {
                    *kind = 2;
                }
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
                if (endDistance < 0.001f) {
                    *kind = 4;
                } else {
                    *kind = 2;
                }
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
                if (edgeDistance < 0.001f) {
                    *kind = 4;
                } else {
                    *kind = 1;
                }
            }
            motion->x = motion->y = motion->z = 0.0f;
            return true;
        }
        if (toEdge.x * motion->x + toEdge.y * motion->y + toEdge.z * motion->z < 0.0f) {
            return false;
        }
    }

    /* Where the sphere first meets the line of the edge, then the edge itself. */
    if (remainingSq >= toEdgeSq) {
        inside = true;
    }
    float scale = fn_80024550(remainingSq / toEdgeSq);
    toEdge.x *= scale;
    toEdge.y *= scale;
    toEdge.z *= scale;
    touch.x = inPlane.x + toEdge.x;
    touch.y = inPlane.y + toEdge.y;
    touch.z = inPlane.z + toEdge.z;
    if (!inside && fn_80025E2C(&touch, motion, edge, &hit)) {
        if (contact != 0) {
            *contact = hit;
        }
        motion->x = hit.x - touch.x;
        motion->y = hit.y - touch.y;
        motion->z = hit.z - touch.z;
        if (distance != 0) {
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
    /* The same offset as fromEnd, in a variable of its own: the original gives it a separate
     * stack slot. */
    RwV3d endOffset;
    RwV3d startMotion = *motion;
    RwV3d endMotion = *motion;
    float startDistance;
    float endDistance;
    bool hitStart = fn_800245C8(center, &startMotion, &startDistance, radius);
    endOffset.x = center->x - edge->x;
    endOffset.y = center->y - edge->y;
    endOffset.z = center->z - edge->z;
    bool hitEnd = fn_800245C8(&endOffset, &endMotion, &endDistance, radius);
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

/* Moves the sphere along motion against the triangle with corners corners[0..2] (behaviour from
 * its body; see the declaration). It returns false early when the triangle lies outside the box
 * the moving sphere sweeps, behind a plane of list (or, without a list, a hit of previous), or
 * when motion does not point towards its front. A sphere that meets the face stops there
 * (kind 0); otherwise the edges and corners nearest the point where it meets the plane are swept
 * with fn_80023B28, and the hit with the shorter remaining motion is kept. */
bool fn_800221A8(RwSphere *sphere, RwV3d *motion, RwV3d **corners, RwV3d *contact, float *distance,
                 int *kind, int *index, UnkProbeList_80023AF0 *list, float radius,
                 SonicteamUSA::System::Collision::CollisionResultList *previous, bool arg10) {
    float reach = 0.001f + radius;
    /* The box test on each axis: false when all three corners lie below low or all lie above high.
     * The original loads each corner only once the previous ones leave the test undecided, and
     * leaves for the next axis with a direct branch; measured, a helper taking the three
     * coordinates loads them all first, and a loop, a second flag or nested conditions add tests. */
    float low = sphere->center.y - reach;
    float high = sphere->center.y + reach;
    bool below = false;
    bool backwards = motion->y < 0.0f;
    if (backwards) {
        low += motion->y;
    }
    if (!backwards) {
        high += motion->y;
    }
    if (corners[0]->y < low) {
        below = true;
    } else if (corners[0]->y <= high) {
        goto checkX;
    }
    if (corners[1]->y < low) {
        if (!below) {
            goto checkX;
        }
    } else if (corners[1]->y > high) {
        if (below) {
            goto checkX;
        }
    } else {
        goto checkX;
    }
    if (corners[2]->y < low) {
        if (below) {
            return false;
        }
    } else if (corners[2]->y > high) {
        if (!below) {
            return false;
        }
    }
checkX:
    low = sphere->center.x - reach;
    high = sphere->center.x + reach;
    below = false;
    backwards = motion->x < 0.0f;
    if (backwards) {
        low += motion->x;
    }
    if (!backwards) {
        high += motion->x;
    }
    if (corners[0]->x < low) {
        below = true;
    } else if (corners[0]->x <= high) {
        goto checkZ;
    }
    if (corners[1]->x < low) {
        if (!below) {
            goto checkZ;
        }
    } else if (corners[1]->x > high) {
        if (below) {
            goto checkZ;
        }
    } else {
        goto checkZ;
    }
    if (corners[2]->x < low) {
        if (below) {
            return false;
        }
    } else if (corners[2]->x > high) {
        if (!below) {
            return false;
        }
    }
checkZ:
    low = sphere->center.z - reach;
    high = sphere->center.z + reach;
    below = false;
    backwards = motion->z < 0.0f;
    if (backwards) {
        low += motion->z;
    }
    if (!backwards) {
        high += motion->z;
    }
    if (corners[0]->z < low) {
        below = true;
    } else if (corners[0]->z <= high) {
        goto checked;
    }
    if (corners[1]->z < low) {
        if (!below) {
            goto checked;
        }
    } else if (corners[1]->z > high) {
        if (below) {
            goto checked;
        }
    } else {
        goto checked;
    }
    if (corners[2]->z < low) {
        if (below) {
            return false;
        }
    } else if (corners[2]->z > high) {
        if (!below) {
            return false;
        }
    }
checked:;

    RwV3d edge1;
    edge1.x = corners[1]->x - corners[0]->x;
    edge1.y = corners[1]->y - corners[0]->y;
    edge1.z = corners[1]->z - corners[0]->z;
    RwV3d edge2;
    edge2.x = corners[2]->x - corners[0]->x;
    edge2.y = corners[2]->y - corners[0]->y;
    edge2.z = corners[2]->z - corners[0]->z;
    RwV3d normal;
    normal.x = edge1.y * edge2.z - edge1.z * edge2.y;
    normal.y = edge1.z * edge2.x - edge1.x * edge2.z;
    normal.z = edge1.x * edge2.y - edge1.y * edge2.x;

    if (list != 0) {
        for (UnkProbeList_80023AF0::iterator it = list->begin(); it != list->end(); it++) {
            const UnkProbePlane_80023AF0 &plane = *it;
            if (IsBehind(corners[0], plane.normal, plane.point) &&
                IsBehind(corners[1], plane.normal, plane.point) &&
                IsBehind(corners[2], plane.normal, plane.point)) {
                return false;
            }
        }
    } else if (previous != 0) {
        UnkProbeIterator_80027374 it;
        for (it = previous->fn_8001EE04(); it != previous->fn_8001EDEC(); fn_80027374(&it, 0)) {
            SonicteamUSA::System::Collision::CollisionResult *node = it.node;
            SonicteamUSA::System::Range::RangeBase *range = node->field_0xC;
            if (range->field_0x14 == -1) {
                UnkProbeHit_8001E9BC *hit = node->hit;
                if (hit != 0) {
                    const Fn8040Vector3 *point = fn_8001E9BC(hit);
                    SonicteamUSA::System::Range::RangeTriangle *triangle =
                        static_cast<SonicteamUSA::System::Range::RangeTriangle *>(range);
                    if (IsBehind(corners[0], *triangle->fn_80035E2C(), *point) &&
                        IsBehind(corners[1], *triangle->fn_80035E2C(), *point) &&
                        IsBehind(corners[2], *triangle->fn_80035E2C(), *point)) {
                        return false;
                    }
                }
            } else if (arg10) {
                UnkProbeHit_8001E9BC *hit = node->hit;
                if (hit != 0) {
                    const Fn8040Vector3 *point = fn_8001E9BC(hit);
                    const Fn8040Vector3 *hitNormal = fn_800266D4(hit);
                    if (IsBehind(corners[0], *hitNormal, *point) &&
                        IsBehind(corners[1], *hitNormal, *point) &&
                        IsBehind(corners[2], *hitNormal, *point)) {
                        return false;
                    }
                }
            }
        }
    }

    if (motion->x * normal.x + motion->y * normal.y + motion->z * normal.z >= -0.0001f) {
        return false;
    }

    RwV3d rel;
    rel.x = sphere->center.x - corners[0]->x;
    rel.y = sphere->center.y - corners[0]->y;
    rel.z = sphere->center.z - corners[0]->z;
    float along = rel.x * normal.x + rel.y * normal.y + rel.z * normal.z;
    float inverseLength =
        fn_80482394(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
    float planeDistance = along * inverseLength;
    if (planeDistance <= -radius) {
        return false;
    }
    /* From the centre to the plane. */
    RwV3d toPlane;
    float scale = -(inverseLength * planeDistance);
    toPlane.x = normal.x * scale;
    toPlane.y = normal.y * scale;
    toPlane.z = normal.z * scale;

    float u;
    float v;
    float absDistance = RwRealAbs(planeDistance);
    if (absDistance <= reach) {
        /* The sphere already touches the plane. */
        RwV3d onPlane;
        onPlane.x = rel.x + toPlane.x;
        onPlane.y = rel.y + toPlane.y;
        onPlane.z = rel.z + toPlane.z;
        fn_80024AA8(&edge1, &edge2, &onPlane, &normal, &u, &v);
        if (u >= 0.0f && v >= 0.0f && u + v <= 1.0f) {
            if (contact != 0) {
                contact->x = corners[0]->x + onPlane.x;
                contact->y = corners[0]->y + onPlane.y;
                contact->z = corners[0]->z + onPlane.z;
            }
            if (distance != 0) {
                *distance = fn_80482300(&toPlane);
            }
            if (kind != 0) {
                *kind = 0;
            }
            if (index != 0) {
                *index = 0;
            }
            motion->x = motion->y = motion->z = 0.0f;
            return true;
        }
    } else {
        if (absDistance < 0.001f) {
            return false;
        }
        /* Where along motion the sphere first touches the plane. */
        float k = (absDistance - radius) / absDistance;
        float stepX = toPlane.x * k;
        float stepY = toPlane.y * k;
        float stepZ = toPlane.z * k;
        float stepSq = stepX * stepX + stepY * stepY + stepZ * stepZ;
        float stepAlong = stepX * motion->x + stepY * motion->y + stepZ * motion->z;
        if (stepSq >= 1.0001f * stepAlong) {
            return false;
        }
        float t = stepSq / stepAlong;
        float movedX = motion->x * t;
        float movedY = motion->y * t;
        float movedZ = motion->z * t;
        RwV3d touch;
        touch.x = rel.x + movedX + (toPlane.x - stepX);
        touch.y = rel.y + movedY + (toPlane.y - stepY);
        touch.z = rel.z + movedZ + (toPlane.z - stepZ);
        fn_80024AA8(&edge1, &edge2, &touch, &normal, &u, &v);
        if (u >= 0.0f && v >= 0.0f && u + v <= 1.0f) {
            if (contact != 0) {
                contact->x = corners[0]->x + touch.x;
                contact->y = corners[0]->y + touch.y;
                contact->z = corners[0]->z + touch.z;
            }
            if (distance != 0) {
                *distance = radius;
            }
            if (t < 1.0f) {
                motion->x = movedX;
                motion->y = movedY;
                motion->z = movedZ;
            }
            if (kind != 0) {
                *kind = 0;
            }
            if (index != 0) {
                *index = 0;
            }
            return true;
        }
    }

    /* The sphere meets the plane outside the triangle: sweep it against the nearest edges. */
    float savedX;
    float savedY;
    float savedZ;
    int savedKind;
    int end;
    if (u < 0.0f) {
        if (v < 0.0f) {
            /* Corner 0: its two edges. */
            RwV3d firstMotion = *motion;
            float firstDistance;
            float secondDistance;
            bool hitFirst =
                fn_80023B28(&rel, &firstMotion, &edge1, contact, &firstDistance, kind, 0, radius);
            if (hitFirst == true) {
                if (index != 0) {
                    *index = 0;
                }
                if (firstDistance < radius - 0.001f) {
                    AddCorner(contact, corners, 0);
                    if (distance != 0) {
                        *distance = firstDistance;
                    }
                    *motion = firstMotion;
                    return true;
                }
                if (contact != 0) {
                    savedX = contact->x;
                    savedY = contact->y;
                    savedZ = contact->z;
                }
                if (kind != 0) {
                    savedKind = *kind;
                }
            }
            bool hitSecond =
                fn_80023B28(&rel, motion, &edge2, contact, &secondDistance, kind, 0, radius);
            if ((hitSecond && secondDistance < radius - 0.001f) || (!hitFirst && hitSecond)) {
                AddCorner(contact, corners, 0);
                if (distance != 0) {
                    *distance = secondDistance;
                }
                if (index != 0) {
                    *index = 1;
                }
                return true;
            }
            if (!hitFirst && !hitSecond) {
                return false;
            }
            if (hitFirst && !hitSecond) {
                AddCorner(contact, corners, 0);
                if (distance != 0) {
                    *distance = firstDistance;
                }
                *motion = firstMotion;
                return true;
            }
            if (firstMotion.x * firstMotion.x + firstMotion.y * firstMotion.y +
                    firstMotion.z * firstMotion.z <=
                motion->x * motion->x + motion->y * motion->y + motion->z * motion->z) {
                *motion = firstMotion;
                if (contact != 0) {
                    contact->x = savedX + corners[0]->x;
                    contact->y = savedY + corners[0]->y;
                    contact->z = savedZ + corners[0]->z;
                }
                if (distance != 0) {
                    *distance = firstDistance;
                }
                if (kind != 0) {
                    *kind = savedKind;
                }
            } else {
                if (distance != 0) {
                    *distance = secondDistance;
                }
                AddCorner(contact, corners, 0);
                if (index != 0) {
                    *index = 1;
                }
            }
            return true;
        }
        if (u + v > 1.0f) {
            /* Corner 2: the edges to corners 1 and 0. */
            edge1.x -= edge2.x;
            edge1.y -= edge2.y;
            edge1.z -= edge2.z;
            rel.x -= edge2.x;
            rel.y -= edge2.y;
            rel.z -= edge2.z;
            RwV3d firstMotion = *motion;
            float firstDistance;
            float secondDistance;
            bool hitFirst =
                fn_80023B28(&rel, &firstMotion, &edge1, contact, &firstDistance, kind, 0, radius);
            if (hitFirst == true) {
                if (index != 0) {
                    *index = 2;
                }
                if (firstDistance < radius - 0.001f) {
                    AddCorner(contact, corners, 2);
                    if (distance != 0) {
                        *distance = firstDistance;
                    }
                    *motion = firstMotion;
                    return true;
                }
                if (contact != 0) {
                    savedX = contact->x;
                    savedY = contact->y;
                    savedZ = contact->z;
                }
                if (kind != 0) {
                    savedKind = *kind;
                }
            }
            edge2.x = -edge2.x;
            edge2.y = -edge2.y;
            edge2.z = -edge2.z;
            bool hitSecond =
                fn_80023B28(&rel, motion, &edge2, contact, &secondDistance, kind, 0, radius);
            if ((hitSecond && secondDistance < radius - 0.001f) || (!hitFirst && hitSecond)) {
                AddCorner(contact, corners, 2);
                if (distance != 0) {
                    *distance = secondDistance;
                }
                if (index != 0) {
                    *index = 1;
                }
                return true;
            }
            if (!hitFirst && !hitSecond) {
                return false;
            }
            if (hitFirst && !hitSecond) {
                AddCorner(contact, corners, 2);
                if (distance != 0) {
                    *distance = firstDistance;
                }
                *motion = firstMotion;
                return true;
            }
            if (firstMotion.x * firstMotion.x + firstMotion.y * firstMotion.y +
                    firstMotion.z * firstMotion.z <=
                motion->x * motion->x + motion->y * motion->y + motion->z * motion->z) {
                *motion = firstMotion;
                if (contact != 0) {
                    contact->x = savedX + corners[2]->x;
                    contact->y = savedY + corners[2]->y;
                    contact->z = savedZ + corners[2]->z;
                }
                if (distance != 0) {
                    *distance = firstDistance;
                }
                if (kind != 0) {
                    *kind = savedKind;
                }
            } else {
                if (distance != 0) {
                    *distance = secondDistance;
                }
                AddCorner(contact, corners, 2);
                if (index != 0) {
                    *index = 1;
                }
            }
            return true;
        }
        /* The edge from corner 0 to corner 2. */
        if (!fn_80023B28(&rel, motion, &edge2, contact, distance, kind, &end, radius)) {
            return false;
        }
        AddCorner(contact, corners, 0);
        if (kind != 0 && index != 0) {
            if (*kind == 2) {
                *index = end != 0 ? 0 : 2;
            } else {
                *index = 1;
            }
        }
        return true;
    }
    if (v < 0.0f) {
        if (u + v > 1.0f) {
            /* Corner 1: the edges to corners 2 and 0. */
            edge2.x -= edge1.x;
            edge2.y -= edge1.y;
            edge2.z -= edge1.z;
            rel.x -= edge1.x;
            rel.y -= edge1.y;
            rel.z -= edge1.z;
            RwV3d firstMotion = *motion;
            float firstDistance;
            float secondDistance;
            bool hitFirst =
                fn_80023B28(&rel, &firstMotion, &edge2, contact, &firstDistance, kind, 0, radius);
            if (hitFirst == true) {
                if (index != 0) {
                    *index = 1;
                }
                if (firstDistance < radius - 0.001f) {
                    AddCorner(contact, corners, 1);
                    if (distance != 0) {
                        *distance = firstDistance;
                    }
                    *motion = firstMotion;
                    return true;
                }
                if (contact != 0) {
                    savedX = contact->x;
                    savedY = contact->y;
                    savedZ = contact->z;
                }
                if (kind != 0) {
                    savedKind = *kind;
                }
            }
            edge1.x = -edge1.x;
            edge1.y = -edge1.y;
            edge1.z = -edge1.z;
            bool hitSecond =
                fn_80023B28(&rel, motion, &edge1, contact, &secondDistance, kind, 0, radius);
            if ((hitSecond && secondDistance < radius - 0.001f) || (!hitFirst && hitSecond)) {
                AddCorner(contact, corners, 1);
                if (distance != 0) {
                    *distance = secondDistance;
                }
                if (index != 0) {
                    *index = 0;
                }
                return true;
            }
            if (!hitFirst && !hitSecond) {
                return false;
            }
            if (hitFirst && !hitSecond) {
                AddCorner(contact, corners, 1);
                if (distance != 0) {
                    *distance = firstDistance;
                }
                *motion = firstMotion;
                return true;
            }
            if (firstMotion.x * firstMotion.x + firstMotion.y * firstMotion.y +
                    firstMotion.z * firstMotion.z <=
                motion->x * motion->x + motion->y * motion->y + motion->z * motion->z) {
                *motion = firstMotion;
                if (contact != 0) {
                    contact->x = savedX + corners[1]->x;
                    contact->y = savedY + corners[1]->y;
                    contact->z = savedZ + corners[1]->z;
                }
                if (distance != 0) {
                    *distance = firstDistance;
                }
                if (kind != 0) {
                    *kind = savedKind;
                }
            } else {
                if (distance != 0) {
                    *distance = secondDistance;
                }
                AddCorner(contact, corners, 1);
                if (index != 0) {
                    *index = 0;
                }
            }
            return true;
        }
        /* The edge from corner 0 to corner 1. */
        if (!fn_80023B28(&rel, motion, &edge1, contact, distance, kind, &end, radius)) {
            return false;
        }
        AddCorner(contact, corners, 0);
        if (kind != 0 && index != 0) {
            if (*kind == 2) {
                *index = end == 0;
            } else {
                *index = 0;
            }
        }
        return true;
    }
    if (u + v > 1.0f) {
        /* The edge from corner 1 to corner 2. */
        edge2.x -= edge1.x;
        edge2.y -= edge1.y;
        edge2.z -= edge1.z;
        rel.x -= edge1.x;
        rel.y -= edge1.y;
        rel.z -= edge1.z;
        if (!fn_80023B28(&rel, motion, &edge2, contact, distance, kind, &end, radius)) {
            return false;
        }
        AddCorner(contact, corners, 1);
        if (kind != 0 && index != 0) {
            if (*kind == 2) {
                *index = end != 0 ? 1 : 2;
            } else {
                *index = 2;
            }
        }
        return true;
    }
    return false;
}
