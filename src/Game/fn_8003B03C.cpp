/* Geometry helpers: polynomial roots, direction angles and segment distances (original file name
 * unknown; the functions share one .sdata2 literal pool, USA (GUPE8P) 0x805F1AD8 to 0x805F1B20).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). Names and behaviour are inferred from the bodies. */
#include <cmath>

#include "Game/CubeRoot.h"
#include "Game/SharedConstants.h"
#include "Game/fn_80015D68.h"
#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8003B8F4.h"
#include "Game/fn_8040C340.h"
#include "Game/fn_8040_vector_types.h"

extern "C" float fn_8003C660(const Fn8040Vector3 *point, const UnkSegment_80020A20 *segment,
                             Fn8040Vector3 *closest) {
    Fn8040Vector3 direction(segment->end - segment->start);
    Fn8040Vector3 offset(*point - segment->start);
    float projection = fn_8040CF90(offset, direction);
    if (projection > 0.0f) {
        float lengthSquared = fn_8040CF90(direction, direction);
        if (projection >= lengthSquared) {
            if (closest != NULL) {
                *closest = segment->end;
            }
            return fn_8040D180(*point, segment->end);
        }
        Fn8040Vector3 nearest(segment->start + direction * (projection / lengthSquared));
        if (closest != NULL) {
            *closest = nearest;
        }
        return fn_8040D180(*point, nearest);
    }
    if (closest != NULL) {
        *closest = segment->start;
    }
    return fn_8040CF2C(offset);
}

float fn_8003C63C(const Fn8040Vector3 *point, const UnkSegment_80020A20 *segment,
                  Fn8040Vector3 *closest) {
    return std::sqrt(fn_8003C660(point, segment, closest));
}

extern "C" float fn_8003C55C(const Fn8040Vector3 *point, const UnkSegment_80020A20 *segment,
                             Fn8040Vector3 *closest) {
    Fn8040Vector3 direction(segment->end - segment->start);
    Fn8040Vector3 offset(*point - segment->start);
    float projection = fn_8040CF90(offset, direction);
    Fn8040Vector3 nearest(segment->start +
                          direction * (projection / fn_8040CF90(direction, direction)));
    if (closest != NULL) {
        *closest = nearest;
    }
    return fn_8040D180(*point, nearest);
}

extern "C" float fn_8003C4C4(const UnkSegment_80020A20 *a, const UnkSegment_80020A20 *b,
                             Fn8040Vector3 *closestA, Fn8040Vector3 *closestB) {
    Fn8040Vector3 directionA(a->end - a->start);
    Fn8040Vector3 directionB(b->end - b->start);
    fn_8040CE74(&directionA);
    fn_8040CE74(&directionB);
    return fn_8003BC14(a, b, &directionA, &directionB, closestA, closestB);
}

extern "C" float fn_8003BC14(const UnkSegment_80020A20 *a, const UnkSegment_80020A20 *b,
                             const Fn8040Vector3 *directionA, const Fn8040Vector3 *directionB,
                             Fn8040Vector3 *closestA, Fn8040Vector3 *closestB) {
    Fn8040Vector3 vectorA(a->end - a->start);
    Fn8040Vector3 vectorB(b->end - b->start);
    Fn8040Vector3 normal(fn_8040CFB8(*directionA, *directionB));
    if (fn_8000A980(normal.x) < 0.0001f && fn_8000A980(normal.y) < 0.0001f &&
        fn_8000A980(normal.z) < 0.0001f) {
        /* Parallel segments: measure b's ends along a. offset is the perpendicular from a's line
         * to b's line, so distanceSquared is the distance of the lines. */
        float startAlong = fn_8040CF90(*directionA, b->start - a->start);
        Fn8040Vector3 along(*directionA * startAlong);
        Fn8040Vector3 offset(b->start - a->start - along);
        float distanceSquared = fn_8040CF2C(offset);
        float lengthA = fn_8040CF90(vectorA, *directionA);
        if (0.0f <= startAlong && startAlong <= lengthA) {
            if (closestB != NULL) {
                *closestB = b->start;
            }
            if (closestA != NULL) {
                *closestA = b->start - offset;
            }
            return distanceSquared;
        }
        float endAlong = fn_8040CF90(*directionA, b->end - a->start);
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
                return fn_8040D180(a->start, b->end);
            }
            if (closestA != NULL) {
                *closestA = a->end;
            }
            if (closestB != NULL) {
                *closestB = b->start;
            }
            return fn_8040D180(a->end, b->start);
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
            return fn_8040D180(a->start, b->start);
        }
        if (closestA != NULL) {
            *closestA = a->end;
        }
        if (closestB != NULL) {
            *closestB = b->end;
        }
        return fn_8040D180(a->end, b->end);
    }

    /* Skew segments: offset is the common perpendicular from a's line to b's line. normal is then
     * replaced by offset x directionA, the normal of the plane through a's line and offset, and
     * that plane meets b's line at pointB, the point of b's line closest to a's line. When
     * distance is exactly 0 (the lines meet, for example at a shared start point) that normal is
     * the zero vector, s and t are 0 / 0 (NaN), every comparison below fails, and the function
     * returns 0 with NaN closest points. The divisions are otherwise defined: non-parallel unit
     * directions give a non-zero normal, and neither segment has zero length. */
    fn_8040CE74(&normal);
    float distance = fn_8040CF90(b->start - a->start, normal);
    Fn8040Vector3 offset(normal * distance);
    normal = fn_8040CFB8(offset, *directionA);
    float projectionB = fn_8040CF90(normal, a->start - b->start);
    float s = projectionB / fn_8040CF90(normal, vectorB);
    Fn8040Vector3 pointB(vectorB * s + b->start);
    Fn8040Vector3 pointA(pointB - offset);
    Fn8040Vector3 fromStartA(pointA - a->start);
    float projectionA = fn_8040CF90(vectorA, fromStartA);
    float t = projectionA / fn_8040CF90(vectorA, vectorA);
    if (t < 0.0f) {
        if (s < 0.0f) {
            float distanceB = fn_8040D180(pointB, b->start);
            if (fn_8040D180(pointA, a->start) < distanceB) {
                if (closestA != NULL) {
                    *closestA = a->start;
                }
                return fn_8003C660(&a->start, b, closestB);
            }
            if (closestB != NULL) {
                *closestB = b->start;
            }
            return fn_8003C660(&b->start, a, closestA);
        }
        if (s > 1.0f) {
            float distanceB = fn_8040D180(pointB, b->end);
            if (fn_8040D180(pointA, a->start) < distanceB) {
                if (closestA != NULL) {
                    *closestA = a->start;
                }
                return fn_8003C660(&a->start, b, closestB);
            }
            if (closestB != NULL) {
                *closestB = b->end;
            }
            return fn_8003C660(&b->end, a, closestA);
        }
        if (closestA != NULL) {
            *closestA = a->start;
        }
        return fn_8003C660(&a->start, b, closestB);
    }
    if (t > 1.0f) {
        if (s < 0.0f) {
            float distanceB = fn_8040D180(pointB, b->start);
            if (fn_8040D180(pointA, a->end) < distanceB) {
                if (closestA != NULL) {
                    *closestA = a->end;
                }
                return fn_8003C660(&a->end, b, closestB);
            }
            if (closestB != NULL) {
                *closestB = b->start;
            }
            return fn_8003C660(&b->start, a, closestA);
        }
        if (s > 1.0f) {
            float distanceB = fn_8040D180(pointB, b->end);
            if (fn_8040D180(pointA, a->end) < distanceB) {
                if (closestA != NULL) {
                    *closestA = a->end;
                }
                return fn_8003C660(&a->end, b, closestB);
            }
            if (closestB != NULL) {
                *closestB = b->end;
            }
            return fn_8003C660(&b->end, a, closestA);
        }
        if (closestA != NULL) {
            *closestA = a->end;
        }
        return fn_8003C660(&a->end, b, closestB);
    }
    if (s < 0.0f) {
        if (closestB != NULL) {
            *closestB = b->start;
        }
        return fn_8003C660(&b->start, a, closestA);
    }
    if (s > 1.0f) {
        if (closestB != NULL) {
            *closestB = b->end;
        }
        return fn_8003C660(&b->end, a, closestA);
    }
    if (closestA != NULL) {
        *closestA = pointA;
    }
    if (closestB != NULL) {
        *closestB = pointB;
    }
    return distance * distance;
}

bool fn_8003BADC(const UnkSegment_80020A20 *segment, const UnkBss_80570B50 *record,
                 Fn8040Vector3 *hit) {
    Fn8040Vector3 foot;
    float startDistance = fn_8040C340(record, &segment->start, &foot);
    if (startDistance < -0.0001f) {
        return false;
    }
    if (fn_8040CF90(segment->start - foot, segment->end - foot) < 0.0f) {
        if (hit != NULL) {
            float total = startDistance + fn_8000A980(fn_8040C3AC(record, &segment->end));
            if (fn_8000A980(total) > 0.0001f) {
                *hit = segment->start + (segment->end - segment->start) * (startDistance / total);
            } else {
                *hit = segment->start;
            }
        }
        return true;
    }
    return false;
}

extern "C" void fn_8003B9E8(const Fn8040Vector3 *direction, float *pitch, float *yaw) {
    float yawAngle = fn_80016260(direction->x, direction->z);
    *yaw = yawAngle;

    float trig;
    float angle;
    if (fn_8000A980(direction->x) > fn_8000A980(direction->z)) {
        trig = std::sin(yawAngle);
        angle = fn_80016260(-direction->y * trig, direction->x);
    } else {
        trig = std::cos(yawAngle);
        angle = fn_80016260(-direction->y * trig, direction->z);
    }
    if (trig < 0.0f) {
        angle += (angle < 0.0f) ? lbl_805FAD38 : -lbl_805FAD38;
    }
    *pitch = angle;
}

void fn_8003B8F4(const Fn8040Vector3 *direction, float *pitch, float *roll) {
    float rollAngle = fn_80016260(-direction->x, direction->y);
    *roll = rollAngle;

    float trig;
    float angle;
    if (fn_8000A980(direction->x) > fn_8000A980(direction->y)) {
        trig = std::sin(rollAngle);
        angle = fn_80016260(direction->z * trig, -direction->x);
    } else {
        trig = std::cos(rollAngle);
        angle = fn_80016260(direction->z * trig, direction->y);
    }
    if (trig < 0.0f) {
        angle += (angle < 0.0f) ? lbl_805FAD38 : -lbl_805FAD38;
    }
    *pitch = angle;
}

/* The monic case repeats fn_8003B6C4's body instead of calling it: the original has that code
 * here a second time (a call of the static solver gives different code). */
extern "C" bool fn_8003B7AC(float *root0, float *root1, float a, float b, float c) {
    if (fn_8000A980(a) > 0.0f) {
        c /= a;
        b /= a;
        if (fn_8000A980(c) > 0.0f) {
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
    if (fn_8000A980(b) > 0.0001f) {
        *root0 = *root1 = -c / b;
        return true;
    }
    return false;
}

/* Solves t * t + b * t + c = 0 like fn_8003B7AC with a = 1. When there are two roots, root0 is
 * the one of larger magnitude (no cancellation) and root1 = c / root0, which is safe because
 * |root0| is at least the square root of the positive discriminant. */
static bool fn_8003B6C4(float *root0, float *root1, float b, float c) {
    if (fn_8000A980(c) > 0.0f) {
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
 * fn_80015D68 handles an arccosine argument outside [-1, 1]. */
static bool fn_8003B304(float *root, float a, float b, float c) {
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
        float angle = third * fn_80015D68(-q / std::sqrt(p * (-p * p)));
        float scale = 2.0f * std::sqrt(-p);
        *root = scale * std::cos(angle) - a;
    }
    return true;
}

extern "C" bool fn_8003B03C(float *root0, float *root1, float *root2, float *root3, float b,
                            float c, float d, float e) {
    /* Substituting t = y - b / 4 (b now holds b / 4) gives y * y * y * y + p * y * y + q * y +
     * r = 0, which factors into two quadratics through a root z of the resolvent cubic. The
     * square roots of 2 * z - p and z * z - r are taken unchecked: when either is negative, MSL's
     * sqrtf returns NaN and the roots it feeds are NaN. */
    b *= 0.25f;
    float p = -6.0f * b * b + c;
    float q = d + (8.0f * b * b * b - 2.0f * b * c);
    float r = e + (-3.0f * b * b * b * b + b * b * c - b * d);
    float z;
    fn_8003B304(&z, 0.5f * -p, -r, 0.125f * (4.0f * r * p - q * q));
    bool found01;
    bool found23;
    if (q >= 0.0f) {
        float u = std::sqrt(2.0f * z - p);
        float v = std::sqrt(z * z - r);
        found01 = fn_8003B6C4(root0, root1, u, z - v);
        if (found01) {
            *root0 -= b;
            *root1 -= b;
        }
        found23 = fn_8003B6C4(root2, root3, -u, z + v);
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
        found01 = fn_8003B6C4(root0, root1, u, z + v);
        if (found01) {
            *root0 -= b;
            *root1 -= b;
        }
        found23 = fn_8003B6C4(root2, root3, -u, z - v);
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
