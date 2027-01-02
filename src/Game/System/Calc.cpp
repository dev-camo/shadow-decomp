/* Geometry helpers: polynomial roots, direction angles and segment distances. They share one
 * .sdata2 literal pool (USA (GUPE8P) 0x805F1AD8 to 0x805F1B20). The file name is inferred from the
 * contents and the link order: most files of this folder are linked in alphabetical order, and this
 * one stands between BlockManage.cpp and Csd.cpp. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). Names and behaviour are inferred from the
 * bodies, except the names of GetAngleXY and GetAngleXZ (see Geometry.h). */
#include <cmath>
#include <dolphin/types.h>

#include "Game/Math/SharedConstants.h"
#include "Game/Math/SafeAcos.h"
#include "Game/Math/Geometry.h"

using Sonicteam::System::Geometry::Line;

float DistanceSquaredToSegment(const Vector3 *point, const Line *segment, Vector3 *closest) {
    Vector3 direction(segment->end - segment->start);
    Vector3 offset(*point - segment->start);
    float projection = Dot(offset, direction);
    if (projection > 0.0f) {
        float lengthSquared = Dot(direction, direction);
        if (projection >= lengthSquared) {
            if (closest) {
                *closest = segment->end;
            }
            return DistanceSquared(*point, segment->end);
        }
        Vector3 nearest(segment->start + direction * (projection / lengthSquared));
        if (closest) {
            *closest = nearest;
        }
        return DistanceSquared(*point, nearest);
    }
    if (closest) {
        *closest = segment->start;
    }
    return offset.LengthSquared();
}

float DistanceToSegment(const Vector3 *point, const Line *segment, Vector3 *closest) {
    return std::sqrt(DistanceSquaredToSegment(point, segment, closest));
}

float DistanceSquaredToLine(const Vector3 *point, const Line *segment, Vector3 *closest) {
    Vector3 direction(segment->end - segment->start);
    Vector3 offset(*point - segment->start);
    float projection = Dot(offset, direction);
    Vector3 nearest(segment->start + direction * (projection / direction.Dot(direction)));
    if (closest) {
        *closest = nearest;
    }
    return DistanceSquared(*point, nearest);
}

float DistanceSquaredBetweenSegments(const Line *a, const Line *b, Vector3 *closestA,
                                     Vector3 *closestB) {
    Vector3 directionA(a->end - a->start);
    Vector3 directionB(b->end - b->start);
    directionA.Normalize();
    directionB.Normalize();
    return DistanceSquaredBetweenSegments(a, b, &directionA, &directionB, closestA, closestB);
}

float DistanceSquaredBetweenSegments(const Line *a, const Line *b, const Vector3 *directionA,
                                     const Vector3 *directionB, Vector3 *closestA,
                                     Vector3 *closestB) {
    Vector3 vectorA(a->end - a->start);
    Vector3 vectorB(b->end - b->start);
    Vector3 normal(Cross(*directionA, *directionB));
    if (std::fabs(normal.x) < 0.0001f && std::fabs(normal.y) < 0.0001f &&
        std::fabs(normal.z) < 0.0001f) {
        /* Parallel segments: measure b's ends along a. offset is the perpendicular from a's line
         * to b's line, so distanceSquared is the distance of the lines. */
        float startAlong = Dot(*directionA, b->start - a->start);
        Vector3 along(*directionA * startAlong);
        Vector3 offset(b->start - a->start - along);
        float distanceSquared = offset.LengthSquared();
        float lengthA = Dot(vectorA, *directionA);
        if (0.0f <= startAlong && startAlong <= lengthA) {
            if (closestB) {
                *closestB = b->start;
            }
            if (closestA) {
                *closestA = b->start - offset;
            }
            return distanceSquared;
        }
        float endAlong = Dot(*directionA, b->end - a->start);
        if (0.0f <= endAlong && endAlong <= lengthA) {
            if (closestB) {
                *closestB = b->end;
            }
            if (closestA) {
                *closestA = b->end - offset;
            }
            return distanceSquared;
        }
        if (startAlong < endAlong) {
            if (startAlong <= 0.0f && 0.0f <= endAlong) {
                if (closestA) {
                    *closestA = a->start;
                }
                if (closestB) {
                    *closestB = a->start + offset;
                }
                return distanceSquared;
            }
            if (startAlong <= lengthA && lengthA <= endAlong) {
                if (closestA) {
                    *closestA = a->end;
                }
                if (closestB) {
                    *closestB = a->end + offset;
                }
                return distanceSquared;
            }
            if (endAlong < 0.0f) {
                if (closestA) {
                    *closestA = a->start;
                }
                if (closestB) {
                    *closestB = b->end;
                }
                return DistanceSquared(a->start, b->end);
            }
            if (closestA) {
                *closestA = a->end;
            }
            if (closestB) {
                *closestB = b->start;
            }
            return DistanceSquared(a->end, b->start);
        }
        if (endAlong <= 0.0f && 0.0f <= startAlong) {
            if (closestA) {
                *closestA = a->start;
            }
            if (closestB) {
                *closestB = a->start + offset;
            }
            return distanceSquared;
        }
        if (endAlong <= lengthA && lengthA <= startAlong) {
            if (closestA) {
                *closestA = a->end;
            }
            if (closestB) {
                *closestB = a->end + offset;
            }
            return distanceSquared;
        }
        if (startAlong < 0.0f) {
            if (closestA) {
                *closestA = a->start;
            }
            if (closestB) {
                *closestB = b->start;
            }
            return DistanceSquared(a->start, b->start);
        }
        if (closestA) {
            *closestA = a->end;
        }
        if (closestB) {
            *closestB = b->end;
        }
        return DistanceSquared(a->end, b->end);
    }

    /* Skew segments: offset is the common perpendicular from a's line to b's line. normal is then
     * replaced by offset x directionA, the normal of the plane through a's line and offset, and
     * that plane meets b's line at pointB, the point of b's line closest to a's line. When
     * distance is exactly 0 (the lines meet, for example at a shared start point) that normal is
     * the zero vector, s and t are 0 / 0 (NaN), every comparison below fails, and the function
     * returns 0 with NaN closest points. The divisions are otherwise defined: non-parallel unit
     * directions give a non-zero normal, and neither segment has zero length. */
    normal.Normalize();
    float distance = (b->start - a->start).Dot(normal);
    Vector3 offset(normal * distance);
    normal = Cross(offset, *directionA);
    float projectionB = Dot(normal, a->start - b->start);
    float s = projectionB / Dot(normal, vectorB);
    Vector3 pointB(vectorB * s + b->start);
    Vector3 pointA(pointB - offset);
    Vector3 fromStartA(pointA - a->start);
    float projectionA = Dot(vectorA, fromStartA);
    float t = projectionA / Dot(vectorA, vectorA);
    if (t < 0.0f) {
        if (s < 0.0f) {
            if (DistanceSquared(pointA, a->start) < DistanceSquared(pointB, b->start)) {
                if (closestA) {
                    *closestA = a->start;
                }
                return DistanceSquaredToSegment(&a->start, b, closestB);
            }
            if (closestB) {
                *closestB = b->start;
            }
            return DistanceSquaredToSegment(&b->start, a, closestA);
        }
        if (s > 1.0f) {
            if (DistanceSquared(pointA, a->start) < DistanceSquared(pointB, b->end)) {
                if (closestA) {
                    *closestA = a->start;
                }
                return DistanceSquaredToSegment(&a->start, b, closestB);
            }
            if (closestB) {
                *closestB = b->end;
            }
            return DistanceSquaredToSegment(&b->end, a, closestA);
        }
        if (closestA) {
            *closestA = a->start;
        }
        return DistanceSquaredToSegment(&a->start, b, closestB);
    }
    if (t > 1.0f) {
        if (s < 0.0f) {
            if (DistanceSquared(pointA, a->end) < DistanceSquared(pointB, b->start)) {
                if (closestA) {
                    *closestA = a->end;
                }
                return DistanceSquaredToSegment(&a->end, b, closestB);
            }
            if (closestB) {
                *closestB = b->start;
            }
            return DistanceSquaredToSegment(&b->start, a, closestA);
        }
        if (s > 1.0f) {
            if (DistanceSquared(pointA, a->end) < DistanceSquared(pointB, b->end)) {
                if (closestA) {
                    *closestA = a->end;
                }
                return DistanceSquaredToSegment(&a->end, b, closestB);
            }
            if (closestB) {
                *closestB = b->end;
            }
            return DistanceSquaredToSegment(&b->end, a, closestA);
        }
        if (closestA) {
            *closestA = a->end;
        }
        return DistanceSquaredToSegment(&a->end, b, closestB);
    }
    if (s < 0.0f) {
        if (closestB) {
            *closestB = b->start;
        }
        return DistanceSquaredToSegment(&b->start, a, closestA);
    }
    if (s > 1.0f) {
        if (closestB) {
            *closestB = b->end;
        }
        return DistanceSquaredToSegment(&b->end, a, closestA);
    }
    if (closestA) {
        *closestA = pointA;
    }
    if (closestB) {
        *closestB = pointB;
    }
    return distance * distance;
}

bool IntersectSegmentPlane(const Line *segment, const Plane *plane, Vector3 *hit) {
    Vector3 foot;
    float startDistance = plane->Project(segment->start, &foot);
    if (startDistance < -0.0001f) {
        return false;
    }
    if (Dot(segment->start - foot, segment->end - foot) < 0.0f) {
        if (hit) {
            float total = startDistance + std::fabs(plane->SignedDistance(segment->end));
            if (std::fabs(total) > 0.0001f) {
                *hit = segment->start + (startDistance / total) * (segment->end - segment->start);
            } else {
                *hit = segment->start;
            }
        }
        return true;
    }
    return false;
}

void GetAngleXY(const Vector3 &direction, float *pitch, float *yaw) {
    float yawAngle = std::atan2(direction.x, direction.z);
    *yaw = yawAngle;

    float trig;
    float angle;
    if (std::fabs(direction.x) > std::fabs(direction.z)) {
        trig = std::sin(yawAngle);
        angle = std::atan2(-direction.y * trig, direction.x);
    } else {
        trig = std::cos(yawAngle);
        angle = std::atan2(-direction.y * trig, direction.z);
    }
    if (trig < 0.0f) {
        angle += (angle < 0.0f) ? g_pi : -g_pi;
    }
    *pitch = angle;
}

void GetAngleXZ(const Vector3 *direction, float *pitch, float *roll) {
    float rollAngle = std::atan2(-direction->x, direction->y);
    *roll = rollAngle;

    float trig;
    float angle;
    if (std::fabs(direction->x) > std::fabs(direction->y)) {
        trig = std::sin(rollAngle);
        angle = std::atan2(direction->z * trig, -direction->x);
    } else {
        trig = std::cos(rollAngle);
        angle = std::atan2(direction->z * trig, direction->y);
    }
    if (trig < 0.0f) {
        angle += (angle < 0.0f) ? g_pi : -g_pi;
    }
    *pitch = angle;
}

/* The monic case repeats SolveMonicQuadratic's body instead of calling it: the original has that
 * code here a second time (a call of the static solver gives different code). */
bool SolveQuadratic(float a, float b, float c, float *root0, float *root1) {
    if (std::fabs(a) > 0.0f) {
        b /= a;
        c /= a;
        if (std::fabs(c) > 0.0f) {
            b *= 0.5f;
            float discriminant = b * b - c;
            if (discriminant > 0.0f) {
                *root0 = (b > 0.0f) ? -b - std::sqrt(discriminant) : -b + std::sqrt(discriminant);
                *root1 = c / *root0;
                return true;
            }
            if (discriminant < 0.0f) {
                return false;
            }
            *root0 = *root1 = -b;
            return true;
        }
        *root0 = -b;
        *root1 = 0.0f;
        return true;
    }
    if (std::fabs(b) > 0.0001f) {
        *root0 = *root1 = -c / b;
        return true;
    }
    return false;
}

/* Solves t * t + b * t + c = 0 like SolveQuadratic with a = 1. When there are two roots, root0 is
 * the one of larger magnitude (no cancellation) and root1 = c / root0, which is safe because
 * |root0| is at least the square root of the positive discriminant. */
static bool SolveMonicQuadratic(float *root0, float *root1, float b, float c) {
    if (std::fabs(c) > 0.0f) {
        b *= 0.5f;
        float discriminant = b * b - c;
        if (discriminant > 0.0f) {
            *root0 = (b > 0.0f) ? -b - std::sqrt(discriminant) : -b + std::sqrt(discriminant);
            *root1 = c / *root0;
            return true;
        }
        if (discriminant < 0.0f) {
            return false;
        }
        *root0 = *root1 = -b;
        return true;
    }
    *root0 = -b;
    *root1 = 0.0f;
    return true;
}

/* Returns the cube root of x (name inferred). This is the algorithm of newlib's sf_cbrt.c (float
 * version of fdlibm's s_cbrt.c, converted by Ian Lance Taylor, Cygnus Support), which carries this
 * notice:
 *
 * ====================================================
 * Copyright (C) 1993 by Sun Microsystems, Inc. All rights reserved.
 *
 * Developed at SunPro, a Sun Microsystems, Inc. business.
 * Permission to use, copy, modify, and distribute this
 * software is freely granted, provided that this notice
 * is preserved.
 * ====================================================
 *
 * The PS2 release (SLUS-21261) has it between SolveCubic and SolveMonicQuadratic (0x45EAB0) and
 * calls it. The GameCube expands it three times in SolveCubic (the infinity tests are at USA
 * (GUPE8P) 0x8003B37C, 0x8003B464 and 0x8003B560), and its linker removes the copy. Each word
 * access goes through its own union, as fdlibm's GET_FLOAT_WORD and SET_FLOAT_WORD macros do, which
 * gives every access the separate stack slot the expansions have; the subnormal estimate divides
 * unsigned (divwu) and the normal one signed (divw). The constants are plain locals, so they fold
 * into literals and the pool holds C, G, F, E and D in the order of their use. */
static float CubeRoot(float x) {
    const u32 B1 = 709958130;           /* (84 + 2/3 - 0.03306235651) * 2**23 */
    const u32 B2 = 642849266;           /* (76 + 2/3 - 0.03306235651) * 2**23 */
    const float C = 5.4285717010e-01f;  /* 19/35 */
    const float D = -7.0530611277e-01f; /* -864/1225 */
    const float E = 1.4142856598e+00f;  /* 99/70 */
    const float F = 1.6071428061e+00f;  /* 45/28 */
    const float G = 3.5714286566e-01f;  /* 5/14 */
    s32 hx;
    u32 sign;
    u32 high;
    float r;
    float s;
    float t;

    {
        union {
            float value;
            s32 word;
        } u;
        u.value = x;
        hx = u.word;
    }
    sign = hx & 0x80000000;
    hx ^= sign;
    if (hx >= 0x7F800000) {
        return x + x; /* NaN and infinity are their own cube roots */
    }
    if (hx == 0) {
        return x; /* so is zero */
    }
    {
        union {
            float value;
            s32 word;
        } u;
        u.word = hx;
        x = u.value; /* x = |x| */
    }
    /* First estimate, good to about 5 bits. */
    if (hx < 0x00800000) {
        /* Subnormal: scale by 2**24 first. */
        {
            union {
                float value;
                s32 word;
            } u;
            u.word = 0x4B800000;
            t = u.value;
        }
        t *= x;
        {
            union {
                float value;
                u32 word;
            } u;
            u.value = t;
            high = u.word;
        }
        {
            union {
                float value;
                u32 word;
            } u;
            u.word = high / 3 + B2;
            t = u.value;
        }
    } else {
        union {
            float value;
            s32 word;
        } u;
        u.word = hx / 3 + B1;
        t = u.value;
    }
    /* One rational step brings it to about 23 bits. */
    r = t * t / x;
    s = C + r * t;
    t *= G + F / (s + E + D / s);
    /* Put the sign back. */
    {
        union {
            float value;
            u32 word;
        } u;
        u.value = t;
        high = u.word;
    }
    {
        union {
            float value;
            u32 word;
        } u;
        u.word = high | sign;
        t = u.value;
    }
    return t;
}

/* Stores a real root of t * t * t + a * t * t + b * t + c = 0 (Cardano's method, or the
 * trigonometric form when there are three real roots) and returns true. With t = y - a / 3 the
 * cubic becomes y * y * y + 3 * p * y + 2 * q = 0. The trigonometric branch runs only when the
 * discriminant is negative, which needs p < 0, so its square roots and its division are defined;
 * SafeAcos handles an arccosine argument outside [-1, 1]. */
static bool SolveCubic(float *root, float a, float b, float c) {
    const float third = 1.0f / 3.0f;
    a *= third; /* a now holds the shift a / 3 */
    float p = -a * a + third * b;
    float q = 0.5f * c + (a * a * a - 0.5f * a * b);
    float discriminant = p * p * p + q * q;
    if (discriminant > 0.0f) {
        float root2 = std::sqrt(discriminant);
        *root = CubeRoot(-q + root2) + CubeRoot(-q - root2) - a;
    } else if (discriminant == 0.0f) {
        *root = 2.0f * CubeRoot(-q) - a;
    } else {
        float angle = third * SafeAcos(-q / std::sqrt(p * (-p * p)));
        float scale = 2.0f * std::sqrt(-p);
        *root = scale * std::cos(angle) - a;
    }
    return true;
}

bool SolveQuartic(float *root0, float *root1, float *root2, float *root3, float b, float c, float d,
                  float e) {
    /* Substituting t = y - b / 4 (b now holds b / 4) gives y * y * y * y + p * y * y + q * y +
     * r = 0, which factors into two quadratics through a root z of the resolvent cubic. The
     * square roots u of 2 * z - p and v of z * z - r are taken unchecked, and MSL's sqrtf returns
     * NaN when rounding makes one of these numbers negative. The function still returns true then:
     * a NaN u makes the first root of each pair NaN, and a NaN v fails SolveMonicQuadratic's test
     * whether its c differs from 0, so that each pair becomes the two roots for c = 0. */
    b *= 0.25f;
    float p = -6.0f * b * b + c;
    float q = d + (8.0f * b * b * b - 2.0f * b * c);
    float r = e + (-3.0f * b * b * b * b + b * b * c - b * d);
    float z;
    SolveCubic(&z, 0.5f * -p, -r, 0.125f * (4.0f * r * p - q * q));
    bool found01;
    bool found23;
    if (q >= 0.0f) {
        float u = std::sqrt(2.0f * z - p);
        float v = std::sqrt(z * z - r);
        found01 = SolveMonicQuadratic(root0, root1, u, z - v);
        if (found01) {
            *root0 -= b;
            *root1 -= b;
        }
        found23 = SolveMonicQuadratic(root2, root3, -u, z + v);
        if (found23) {
            *root2 -= b;
            *root3 -= b;
            if (!found01) {
                *root0 = *root2;
                *root1 = *root3;
            }
        } else if (found01) {
            *root2 = *root0;
            *root3 = *root1;
        } else {
            return false;
        }
    } else {
        float u = std::sqrt(2.0f * z - p);
        float v = std::sqrt(z * z - r);
        found01 = SolveMonicQuadratic(root0, root1, u, z + v);
        if (found01) {
            *root0 -= b;
            *root1 -= b;
        }
        found23 = SolveMonicQuadratic(root2, root3, -u, z - v);
        if (found23) {
            *root2 -= b;
            *root3 -= b;
            if (!found01) {
                *root0 = *root2;
                *root1 = *root3;
            }
        } else if (found01) {
            *root2 = *root0;
            *root3 = *root1;
        } else {
            return false;
        }
    }
    return true;
}
