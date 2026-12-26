/* Geometry helpers: polynomial roots, direction angles and segment distances (original file name
 * unknown; the functions share one .sdata2 literal pool, USA (GUPE8P) 0x805F1AD8 to 0x805F1B20).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 * Names and behaviour are inferred from the bodies, except the names of GetAngleXY and GetAngleXZ
 * (see Game/fn_8040_vector_types.h). */
#include <cmath>

#include "Game/CubeRoot.h"
#include "Game/SharedConstants.h"
#include "Game/SafeAcos.h"
#include "Game/fn_8040_vector_types.h"

using Sonicteam::System::Geometry::Line;

float DistanceSquaredToSegment(const Vector3 *point, const Line *segment, Vector3 *closest) {
    Vector3 direction(segment->end - segment->start);
    Vector3 offset(*point - segment->start);
    float projection = Dot(offset, direction);
    if (projection > 0.0f) {
        float lengthSquared = Dot(direction, direction);
        if (projection >= lengthSquared) {
            if (closest != NULL) {
                *closest = segment->end;
            }
            return DistanceSquared(*point, segment->end);
        }
        Vector3 nearest(segment->start + direction * (projection / lengthSquared));
        if (closest != NULL) {
            *closest = nearest;
        }
        return DistanceSquared(*point, nearest);
    }
    if (closest != NULL) {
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
    Vector3 nearest(segment->start + direction * (projection / Dot(direction, direction)));
    if (closest != NULL) {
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
            if (closestB != NULL) {
                *closestB = b->start;
            }
            if (closestA != NULL) {
                *closestA = b->start - offset;
            }
            return distanceSquared;
        }
        float endAlong = Dot(*directionA, b->end - a->start);
        if (0.0f <= endAlong && endAlong <= lengthA) {
            if (closestB != NULL) {
                *closestB = b->end;
            }
            if (closestA != NULL) {
                *closestA = b->end - offset;
            }
            return distanceSquared;
        }
        if (startAlong < endAlong) {
            if (startAlong <= 0.0f && 0.0f <= endAlong) {
                if (closestA != NULL) {
                    *closestA = a->start;
                }
                if (closestB != NULL) {
                    *closestB = a->start + offset;
                }
                return distanceSquared;
            }
            if (startAlong <= lengthA && lengthA <= endAlong) {
                if (closestA != NULL) {
                    *closestA = a->end;
                }
                if (closestB != NULL) {
                    *closestB = a->end + offset;
                }
                return distanceSquared;
            }
            if (endAlong < 0.0f) {
                if (closestA != NULL) {
                    *closestA = a->start;
                }
                if (closestB != NULL) {
                    *closestB = b->end;
                }
                return DistanceSquared(a->start, b->end);
            }
            if (closestA != NULL) {
                *closestA = a->end;
            }
            if (closestB != NULL) {
                *closestB = b->start;
            }
            return DistanceSquared(a->end, b->start);
        }
        if (endAlong <= 0.0f && 0.0f <= startAlong) {
            if (closestA != NULL) {
                *closestA = a->start;
            }
            if (closestB != NULL) {
                *closestB = a->start + offset;
            }
            return distanceSquared;
        }
        if (endAlong <= lengthA && lengthA <= startAlong) {
            if (closestA != NULL) {
                *closestA = a->end;
            }
            if (closestB != NULL) {
                *closestB = a->end + offset;
            }
            return distanceSquared;
        }
        if (startAlong < 0.0f) {
            if (closestA != NULL) {
                *closestA = a->start;
            }
            if (closestB != NULL) {
                *closestB = b->start;
            }
            return DistanceSquared(a->start, b->start);
        }
        if (closestA != NULL) {
            *closestA = a->end;
        }
        if (closestB != NULL) {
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
    float distance = Dot(b->start - a->start, normal);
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
            float distanceB = DistanceSquared(pointB, b->start);
            if (DistanceSquared(pointA, a->start) < distanceB) {
                if (closestA != NULL) {
                    *closestA = a->start;
                }
                return DistanceSquaredToSegment(&a->start, b, closestB);
            }
            if (closestB != NULL) {
                *closestB = b->start;
            }
            return DistanceSquaredToSegment(&b->start, a, closestA);
        }
        if (s > 1.0f) {
            float distanceB = DistanceSquared(pointB, b->end);
            if (DistanceSquared(pointA, a->start) < distanceB) {
                if (closestA != NULL) {
                    *closestA = a->start;
                }
                return DistanceSquaredToSegment(&a->start, b, closestB);
            }
            if (closestB != NULL) {
                *closestB = b->end;
            }
            return DistanceSquaredToSegment(&b->end, a, closestA);
        }
        if (closestA != NULL) {
            *closestA = a->start;
        }
        return DistanceSquaredToSegment(&a->start, b, closestB);
    }
    if (t > 1.0f) {
        if (s < 0.0f) {
            float distanceB = DistanceSquared(pointB, b->start);
            if (DistanceSquared(pointA, a->end) < distanceB) {
                if (closestA != NULL) {
                    *closestA = a->end;
                }
                return DistanceSquaredToSegment(&a->end, b, closestB);
            }
            if (closestB != NULL) {
                *closestB = b->start;
            }
            return DistanceSquaredToSegment(&b->start, a, closestA);
        }
        if (s > 1.0f) {
            float distanceB = DistanceSquared(pointB, b->end);
            if (DistanceSquared(pointA, a->end) < distanceB) {
                if (closestA != NULL) {
                    *closestA = a->end;
                }
                return DistanceSquaredToSegment(&a->end, b, closestB);
            }
            if (closestB != NULL) {
                *closestB = b->end;
            }
            return DistanceSquaredToSegment(&b->end, a, closestA);
        }
        if (closestA != NULL) {
            *closestA = a->end;
        }
        return DistanceSquaredToSegment(&a->end, b, closestB);
    }
    if (s < 0.0f) {
        if (closestB != NULL) {
            *closestB = b->start;
        }
        return DistanceSquaredToSegment(&b->start, a, closestA);
    }
    if (s > 1.0f) {
        if (closestB != NULL) {
            *closestB = b->end;
        }
        return DistanceSquaredToSegment(&b->end, a, closestA);
    }
    if (closestA != NULL) {
        *closestA = pointA;
    }
    if (closestB != NULL) {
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
        if (hit != NULL) {
            float total = startDistance + std::fabs(plane->SignedDistance(segment->end));
            if (std::fabs(total) > 0.0001f) {
                *hit = segment->start + (segment->end - segment->start) * (startDistance / total);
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
        angle += (angle < 0.0f) ? lbl_805FAD38 : -lbl_805FAD38;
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
        angle += (angle < 0.0f) ? lbl_805FAD38 : -lbl_805FAD38;
    }
    *pitch = angle;
}

/* The monic case repeats SolveMonicQuadratic's body instead of calling it: the original has that
 * code here a second time (a call of the static solver gives different code). */
bool SolveQuadratic(float *root0, float *root1, float a, float b, float c) {
    if (std::fabs(a) > 0.0f) {
        c /= a;
        b /= a;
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
