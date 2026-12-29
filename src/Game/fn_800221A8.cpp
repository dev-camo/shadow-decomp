/* The sweeps of a sphere against a triangle, an edge and a point (behaviour from the bodies; the
 * original file name is unknown). Addresses in comments are USA (GUPE8P) ones. The file ends at
 * 0x8002483C: from there on the code uses constants of its own (from 0x805F1948), five of which are
 * among this file's. The North American Xbox release has two copies of 0.0001f as well: this
 * file's functions use the one at 0x42B500, the next file's the one at 0x42B530. */
#include "Game/RangeTriangle.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionManager.h"
#include "Game/fn_8002483C.h"
#include "rw/rwmath.h"
#include <algorithm>
#include <cmath>

using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionPlaneList;
using SonicteamUSA::System::Collision::CollisionResultIterator;

/* The square root of x (placeholder name). The original calls an out-of-line copy of it at
 * 0x80024550, right after fn_80023B28, its only caller, which is consistent with an inline function.
 * Its body is that of std::sqrt(float), but it is a separate function: std::sqrt's kept copy is at
 * 0x8000FEE4, called from fn_80024570 and fn_800245C8. Its real name is unknown. */
extern "C" inline float fn_80024550(float x) {
    return sqrtf(x);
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
    if (SolveQuadratic(&root0, &root1, motionSq, 2.0f * along, lengthSq - radiusSq)) {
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
 * distance from the centre to it, a kind (COLLISION_HIT_EDGE, COLLISION_HIT_CORNER at an end or
 * COLLISION_HIT_COINCIDENT when the centre is on the edge) and the end it touched (1 for the start,
 * 0 for edge; left alone for a contact on the edge). */
extern "C" bool fn_80023B28(const RwV3d *center, RwV3d *motion, const RwV3d *edge, RwV3d *contact,
                            float *distance, CollisionHitKind *kind, int *end, float radius) {
    /* Declared together: the original gives the vectors stack slots in this order.
     *
     * Matching workaround: radiusSq is declared with them and assigned behind the test of the
     * degenerate edge. Declared where it gets its value, it exchanges f10 and f11 with the length
     * test's sum (19 of 650 words differ, the first at USA (GUPE8P) 0x80023B9C); computed in front
     * of that test, 38 words differ. Revisit if a plain form gives these registers. */
    Vector3 normal;
    RwV3d inPlane;
    RwV3d hit;
    RwV3d offset;
    RwV3d fromEnd;
    RwV3d nearest;
    RwV3d touch;
    RwV3d moved;
    float radiusSq;
    bool inside = false;
    float edgeLengthSq = RwV3dDotProduct(edge, edge);

    if (edgeLengthSq < 0.001f) {
        /* A degenerate edge is a point. */
        if (fn_800245C8(center, motion, distance, radius)) {
            if (contact != 0) {
                contact->x = contact->y = contact->z = 0.0f;
            }
            if (kind != 0) {
                *kind = COLLISION_HIT_CORNER;
            }
            if (end != 0) {
                *end = 1;
            }
            return true;
        }
        return false;
    }

    radiusSq = radius * radius;
    /* Matching workaround: the casts of normal and edge. The original stores normal at 0x90(r1)
     * (0x80023C40-0x80023C58) without reading it back, and loads edge's components a second time
     * (0x80023C08-0x80023C20) although they are still in registers. The compiler does so when
     * normal's address is converted to another type and edge is read through a pointer that is not
     * const; normal's type is inferred from that. Revisit if the original's types are found. */
    RwV3dCrossProduct((RwV3d *)&normal, (RwV3d *)edge, motion);
    float centerAlongNormal = RwV3dDotProduct(&normal, center);
    float normalLengthSq = RwV3dDotProduct(&normal, &normal);

    if (normalLengthSq < 0.001f) {
        /* The motion runs along the edge. */
        float t = RwV3dDotProduct(edge, center) / edgeLengthSq;
        RwV3d along;
        RwV3dScale(&along, edge, t);
        RwV3dSub(&offset, center, &along);
        float offsetSq = RwV3dDotProduct(&offset, &offset);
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
                    *kind = COLLISION_HIT_COINCIDENT;
                }
                if (end != 0) {
                    *end = 1;
                }
            } else {
                if (contact != 0) {
                    RwV3dSub(contact, center, &offset);
                }
                if (distance != 0) {
                    *distance = RwV3dLength(&offset);
                }
                if (kind != 0) {
                    *kind = COLLISION_HIT_EDGE;
                }
            }
            return true;
        }
        if (t < 0.0f) {
            float hitDistance;
            if (fn_800245C8(center, motion, &hitDistance, radius)) {
                if (kind != 0) {
                    if (hitDistance < 0.001f) {
                        *kind = COLLISION_HIT_COINCIDENT;
                    } else {
                        *kind = COLLISION_HIT_CORNER;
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
            RwV3dSub(&fromEnd, center, edge);
            float hitDistance;
            if (fn_800245C8(&fromEnd, motion, &hitDistance, radius)) {
                if (kind != 0) {
                    if (hitDistance < 0.001f) {
                        *kind = COLLISION_HIT_COINCIDENT;
                    } else {
                        *kind = COLLISION_HIT_CORNER;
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
                *kind = COLLISION_HIT_EDGE;
            }
            return true;
        }
        return false;
    }

    float remainingSq = radiusSq - planeDistanceSq;
    float along = RwV3dDotProduct(edge, &inPlane);
    float u = along / edgeLengthSq;
    RwV3dScale(&nearest, edge, u);
    RwV3d toEdge;
    RwV3dSub(&toEdge, &nearest, &inPlane);
    float toEdgeSq = RwV3dDotProduct(&toEdge, &toEdge);
    if (along <= 0.0f) {
        if (RwV3dDotProduct(&inPlane, &inPlane) <= 0.001f + remainingSq) {
            if (contact != 0) {
                contact->x = contact->y = contact->z = 0.0f;
            }
            float startDistance = RwV3dLength(center);
            if (distance != 0) {
                *distance = startDistance;
            }
            if (kind != 0) {
                if (startDistance < 0.001f) {
                    *kind = COLLISION_HIT_COINCIDENT;
                } else {
                    *kind = COLLISION_HIT_CORNER;
                }
            }
            if (end != 0) {
                *end = 1;
            }
            motion->x = motion->y = motion->z = 0.0f;
            return true;
        }
        if (RwV3dDotProduct(&inPlane, motion) > 0.0f) {
            return false;
        }
    } else if (u >= 1.0f) {
        RwV3d toEnd;
        RwV3dSub(&toEnd, edge, &inPlane);
        if (RwV3dDotProduct(&toEnd, &toEnd) <= 0.001f + remainingSq) {
            if (contact != 0) {
                *contact = *edge;
            }
            float endDistance = fn_80024570(center, edge);
            if (distance != 0) {
                *distance = endDistance;
            }
            if (kind != 0) {
                if (endDistance < 0.001f) {
                    *kind = COLLISION_HIT_COINCIDENT;
                } else {
                    *kind = COLLISION_HIT_CORNER;
                }
            }
            if (end != 0) {
                *end = 0;
            }
            motion->x = motion->y = motion->z = 0.0f;
            return true;
        }
        if (RwV3dDotProduct(&toEnd, motion) < 0.0f) {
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
                    *kind = COLLISION_HIT_COINCIDENT;
                } else {
                    *kind = COLLISION_HIT_EDGE;
                }
            }
            motion->x = motion->y = motion->z = 0.0f;
            return true;
        }
        if (RwV3dDotProduct(&toEdge, motion) < 0.0f) {
            return false;
        }
    }

    /* Where the sphere first meets the line of the edge, then the edge itself. */
    if (remainingSq >= toEdgeSq) {
        inside = true;
    }
    float scale = fn_80024550(remainingSq / toEdgeSq);
    RwV3dScale(&toEdge, &toEdge, scale);
    RwV3dAdd(&touch, &inPlane, &toEdge);
    if (!inside && fn_80025E2C(&touch, motion, edge, &hit)) {
        if (contact != 0) {
            *contact = hit;
        }
        RwV3dSub(motion, &hit, &touch);
        if (distance != 0) {
            RwV3dAdd(&moved, center, motion);
            *distance = fn_80024570(&moved, &hit);
        }
        if (kind != 0) {
            *kind = COLLISION_HIT_EDGE;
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
    RwV3dSub(&endOffset, center, edge);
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
            *kind = COLLISION_HIT_CORNER;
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
            *kind = COLLISION_HIT_CORNER;
        }
        if (end != 0) {
            *end = 0;
        }
        return true;
    }
    return false;
}

/* Moves the sphere along motion against the triangle with corners corners[0..2] (behaviour from its
 * body; see the declaration). It returns false early when the triangle lies outside the box the
 * moving sphere sweeps, when planes or previous leave it out, or when motion does not point towards
 * its front. A sphere that meets the face stops there (COLLISION_HIT_FACE); otherwise the edges and
 * corners nearest the point where it meets the plane are swept with fn_80023B28, and the hit with
 * the shorter remaining motion is kept. */
bool fn_800221A8(const RwSphere *sphere, RwV3d *motion, RwV3d **corners, RwV3d *contact,
                 float *distance, CollisionHitKind *kind, int *index, CollisionPlaneList *planes,
                 float radius, SonicteamUSA::System::Collision::CollisionResultList *previous,
                 bool useObjectHits) {
    RwV3d rel;
    RwV3d edge1;
    RwV3d edge2;
    RwV3d toPlane;
    RwV3d touch;
    RwV3d normal;
    RwV3d onPlane;
    float u;
    float v;

    /* The box test on each axis: false when all three corners lie below low or all lie above high.
     * The original loads each corner only once the previous ones leave the test undecided, and
     * leaves for the next axis with a direct branch; measured, a helper taking the three
     * coordinates loads them all first, and a loop, a second flag or nested conditions add
     * tests. */
    {
        float low = sphere->center.y - (0.001f + radius);
        float high = sphere->center.y + (0.001f + radius);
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
    }
checkX:
    {
        /* Matching workaround: on this axis high is declared before low and assigned after it.
         * Declared with their values as on the other two axes, they exchange f3 and f4 (10 of 1598
         * words differ, the first at USA (GUPE8P) 0x80022300; 22 words with high first), and one
         * pair for all three axes gives the same 10 words. Revisit if a plain form gives these
         * registers. */
        float high;
        float low;

        low = sphere->center.x - (0.001f + radius);
        high = sphere->center.x + (0.001f + radius);
        bool below = false;
        bool backwards = motion->x < 0.0f;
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
    }
checkZ:
    {
        float low = sphere->center.z - (0.001f + radius);
        float high = sphere->center.z + (0.001f + radius);
        bool below = false;
        bool backwards = motion->z < 0.0f;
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
    }
checked:
    RwV3dSub(&edge1, corners[1], corners[0]);
    RwV3dSub(&edge2, corners[2], corners[0]);
    RwV3dCrossProduct(&normal, &edge1, &edge2);

    if (planes != 0) {
        for (CollisionPlaneList::iterator it = planes->begin(); it != planes->end(); it++) {
            if (PlaneDistance(corners[0], it->point, it->normal) < 0.0001f &&
                PlaneDistance(corners[1], it->point, it->normal) < 0.0001f &&
                PlaneDistance(corners[2], it->point, it->normal) < 0.0001f) {
                return false;
            }
        }
    } else if (previous != 0) {
        CollisionResultIterator it;
        for (it = previous->Begin(); it != previous->End(); it++) {
            SonicteamUSA::System::Collision::CollisionResult *result = *it;
            SonicteamUSA::System::Range::RangeBase *range = result->m_range;
            if (range->field_0x14 == -1) {
                CollisionDetail *detail = result->m_detail;
                if (detail != 0) {
                    const Vector3 *point = &detail->GetPoint();
                    SonicteamUSA::System::Range::RangeTriangle *triangle =
                        static_cast<SonicteamUSA::System::Range::RangeTriangle *>(range);
                    if (PlaneDistance(corners[0], *point, *triangle->fn_80035E2C()) < 0.0001f &&
                        PlaneDistance(corners[1], *point, *triangle->fn_80035E2C()) < 0.0001f &&
                        PlaneDistance(corners[2], *point, *triangle->fn_80035E2C()) < 0.0001f) {
                        return false;
                    }
                }
            } else if (useObjectHits) {
                CollisionDetail *detail = result->m_detail;
                if (detail != 0) {
                    const Vector3 *point = &detail->GetPoint();
                    const Vector3 *hitNormal = &detail->GetNormal();
                    if (PlaneDistance(corners[0], *point, *hitNormal) < 0.0001f &&
                        PlaneDistance(corners[1], *point, *hitNormal) < 0.0001f &&
                        PlaneDistance(corners[2], *point, *hitNormal) < 0.0001f) {
                        return false;
                    }
                }
            }
        }
    }

    if (RwV3dDotProduct(motion, &normal) >= -0.0001f) {
        return false;
    }

    RwV3dSub(&rel, &sphere->center, corners[0]);
    float along = RwV3dDotProduct(&rel, &normal);
    float inverseLength = _rwInvSqrt(RwV3dDotProduct(&normal, &normal));
    if (along * inverseLength <= -radius) {
        return false;
    }
    /* From the centre to the plane. */
    RwV3dScale(&toPlane, &normal, -(along * inverseLength * inverseLength));

    float absDistance = RwRealAbs(along * inverseLength);
    if (absDistance <= 0.001f + radius) {
        /* The sphere already touches the plane. */
        RwV3dAdd(&onPlane, &rel, &toPlane);
        fn_80024AA8(&edge1, &edge2, &onPlane, &normal, &u, &v);
        if (u >= 0.0f && v >= 0.0f && u + v <= 1.0f) {
            if (contact != 0) {
                RwV3dAdd(contact, corners[0], &onPlane);
            }
            if (distance != 0) {
                *distance = RwV3dLength(&toPlane);
            }
            if (kind != 0) {
                *kind = COLLISION_HIT_FACE;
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
        RwV3d step;
        RwV3dScale(&step, &toPlane, k);
        float stepAlong = RwV3dDotProduct(&step, motion);
        float stepSq = RwV3dDotProduct(&step, &step);
        if (stepSq >= 1.0001f * stepAlong) {
            return false;
        }
        float t = stepSq / stepAlong;
        RwV3d moved;
        RwV3dScale(&moved, motion, t);
        touch.x = rel.x + moved.x + (toPlane.x - step.x);
        touch.y = rel.y + moved.y + (toPlane.y - step.y);
        touch.z = rel.z + moved.z + (toPlane.z - step.z);
        fn_80024AA8(&edge1, &edge2, &touch, &normal, &u, &v);
        if (u >= 0.0f && v >= 0.0f && u + v <= 1.0f) {
            if (contact != 0) {
                RwV3dAdd(contact, corners[0], &touch);
            }
            if (distance != 0) {
                *distance = radius;
            }
            if (t < 1.0f) {
                *motion = moved;
            }
            if (kind != 0) {
                *kind = COLLISION_HIT_FACE;
            }
            if (index != 0) {
                *index = 0;
            }
            return true;
        }
    }

    /* The sphere meets the plane outside the triangle: sweep it against the nearest edges. */
    if (u < 0.0f) {
        if (v < 0.0f) {
            /* Corner 0: its two edges. */
            RwV3d savedMotion = *motion;
            RwV3d savedContact;
            float firstDistance;
            float secondDistance;
            CollisionHitKind savedKind;
            bool hitFirst =
                fn_80023B28(&rel, &savedMotion, &edge1, contact, &firstDistance, kind, 0, radius);
            if (hitFirst == true) {
                if (index != 0) {
                    *index = 0;
                }
                if (firstDistance < radius - 0.001f) {
                    if (contact != 0) {
                        RwV3dAdd(contact, contact, corners[0]);
                    }
                    if (distance != 0) {
                        *distance = firstDistance;
                    }
                    *motion = savedMotion;
                    return true;
                }
                if (contact != 0) {
                    savedContact = *contact;
                }
                if (kind != 0) {
                    savedKind = *kind;
                }
            }
            bool hitSecond =
                fn_80023B28(&rel, motion, &edge2, contact, &secondDistance, kind, 0, radius);
            if ((hitSecond && secondDistance < radius - 0.001f) || (!hitFirst && hitSecond)) {
                if (contact != 0) {
                    RwV3dAdd(contact, contact, corners[0]);
                }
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
                if (contact != 0) {
                    RwV3dAdd(contact, contact, corners[0]);
                }
                if (distance != 0) {
                    *distance = firstDistance;
                }
                *motion = savedMotion;
                return true;
            }
            if (RwV3dDotProduct(&savedMotion, &savedMotion) <= RwV3dDotProduct(motion, motion)) {
                *motion = savedMotion;
                if (contact != 0) {
                    RwV3dAdd(contact, &savedContact, corners[0]);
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
                if (contact != 0) {
                    RwV3dAdd(contact, contact, corners[0]);
                }
                if (index != 0) {
                    *index = 1;
                }
            }
            return true;
        } else if (u + v > 1.0f) {
            /* Corner 2: the edges to corners 1 and 0. */
            RwV3d savedMotion = *motion;
            RwV3d savedContact;
            float firstDistance;
            float secondDistance;
            CollisionHitKind savedKind;
            RwV3dSub(&edge1, &edge1, &edge2);
            RwV3dSub(&rel, &rel, &edge2);
            bool hitFirst =
                fn_80023B28(&rel, &savedMotion, &edge1, contact, &firstDistance, kind, 0, radius);
            if (hitFirst == true) {
                if (index != 0) {
                    *index = 2;
                }
                if (firstDistance < radius - 0.001f) {
                    if (contact != 0) {
                        RwV3dAdd(contact, contact, corners[2]);
                    }
                    if (distance != 0) {
                        *distance = firstDistance;
                    }
                    *motion = savedMotion;
                    return true;
                }
                if (contact != 0) {
                    savedContact = *contact;
                }
                if (kind != 0) {
                    savedKind = *kind;
                }
            }
            RwV3dNegate(&edge2, &edge2);
            bool hitSecond =
                fn_80023B28(&rel, motion, &edge2, contact, &secondDistance, kind, 0, radius);
            if ((hitSecond && secondDistance < radius - 0.001f) || (!hitFirst && hitSecond)) {
                if (contact != 0) {
                    RwV3dAdd(contact, contact, corners[2]);
                }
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
                if (contact != 0) {
                    RwV3dAdd(contact, contact, corners[2]);
                }
                if (distance != 0) {
                    *distance = firstDistance;
                }
                *motion = savedMotion;
                return true;
            }
            if (RwV3dDotProduct(&savedMotion, &savedMotion) <= RwV3dDotProduct(motion, motion)) {
                *motion = savedMotion;
                if (contact != 0) {
                    RwV3dAdd(contact, &savedContact, corners[2]);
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
                if (contact != 0) {
                    RwV3dAdd(contact, contact, corners[2]);
                }
                if (index != 0) {
                    *index = 1;
                }
            }
            return true;
        } else {
            /* The edge from corner 0 to corner 2. */
            int end;
            if (fn_80023B28(&rel, motion, &edge2, contact, distance, kind, &end, radius)) {
                if (contact != 0) {
                    RwV3dAdd(contact, contact, corners[0]);
                }
                if (kind != 0 && index != 0) {
                    if (*kind == COLLISION_HIT_CORNER) {
                        *index = end != 0 ? 0 : 2;
                    } else {
                        *index = 1;
                    }
                }
                return true;
            }
            return false;
        }
    } else if (v < 0.0f) {
        if (u + v > 1.0f) {
            /* Corner 1: the edges to corners 2 and 0. */
            RwV3d savedMotion = *motion;
            RwV3d savedContact;
            float firstDistance;
            float secondDistance;
            CollisionHitKind savedKind;
            RwV3dSub(&edge2, &edge2, &edge1);
            RwV3dSub(&rel, &rel, &edge1);
            bool hitFirst =
                fn_80023B28(&rel, &savedMotion, &edge2, contact, &firstDistance, kind, 0, radius);
            if (hitFirst == true) {
                if (index != 0) {
                    *index = 1;
                }
                if (firstDistance < radius - 0.001f) {
                    if (contact != 0) {
                        RwV3dAdd(contact, contact, corners[1]);
                    }
                    if (distance != 0) {
                        *distance = firstDistance;
                    }
                    *motion = savedMotion;
                    return true;
                }
                if (contact != 0) {
                    savedContact = *contact;
                }
                if (kind != 0) {
                    savedKind = *kind;
                }
            }
            RwV3dNegate(&edge1, &edge1);
            bool hitSecond =
                fn_80023B28(&rel, motion, &edge1, contact, &secondDistance, kind, 0, radius);
            if ((hitSecond && secondDistance < radius - 0.001f) || (!hitFirst && hitSecond)) {
                if (contact != 0) {
                    RwV3dAdd(contact, contact, corners[1]);
                }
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
                if (contact != 0) {
                    RwV3dAdd(contact, contact, corners[1]);
                }
                if (distance != 0) {
                    *distance = firstDistance;
                }
                *motion = savedMotion;
                return true;
            }
            if (RwV3dDotProduct(&savedMotion, &savedMotion) <= RwV3dDotProduct(motion, motion)) {
                *motion = savedMotion;
                if (contact != 0) {
                    RwV3dAdd(contact, &savedContact, corners[1]);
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
                if (contact != 0) {
                    RwV3dAdd(contact, contact, corners[1]);
                }
                if (index != 0) {
                    *index = 0;
                }
            }
            return true;
        } else {
            /* The edge from corner 0 to corner 1. */
            int end;
            if (fn_80023B28(&rel, motion, &edge1, contact, distance, kind, &end, radius)) {
                if (contact != 0) {
                    RwV3dAdd(contact, contact, corners[0]);
                }
                if (kind != 0 && index != 0) {
                    if (*kind == COLLISION_HIT_CORNER) {
                        *index = end != 0 ? 0 : 1;
                    } else {
                        *index = 0;
                    }
                }
                return true;
            }
            return false;
        }
    } else if (u + v > 1.0f) {
        /* The edge from corner 1 to corner 2. */
        int end;
        RwV3dSub(&edge2, &edge2, &edge1);
        RwV3dSub(&rel, &rel, &edge1);
        if (fn_80023B28(&rel, motion, &edge2, contact, distance, kind, &end, radius)) {
            if (contact != 0) {
                RwV3dAdd(contact, contact, corners[1]);
            }
            if (kind != 0 && index != 0) {
                if (*kind == COLLISION_HIT_CORNER) {
                    *index = end != 0 ? 1 : 2;
                } else {
                    *index = 2;
                }
            }
            return true;
        }
        return false;
    }
    return false;
}
