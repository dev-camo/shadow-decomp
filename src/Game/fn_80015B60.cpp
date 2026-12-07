/* Two- and three-joint IK solvers, angle helpers, and matrix/vector conversions (behaviour
 * inferred). Definitions are in reverse address order (deferred inlining emits last-defined
 * first). */
#include "Game/fn_80015B60.h"

#include <cmath>

#include "Game/SharedConstants.h"
#include "rw/rwcore.h"

extern "C" {
/* Arc tangent of x returning float (behaviour inferred). */
float fn_8000F3F8(float x);

/* Copies RwMatrix right/up/at/pos into a row-major Fn8040Matrix34 (both pointers must be
 * non-null). */
void fn_80016414(Fn8040Matrix34 *dst, const RwMatrix *src);
/* Copies a row-major Fn8040Matrix34 into RwMatrix right/up/at/pos without modifying flags/pad
 * words (both pointers must be non-null). */
void fn_80016390(RwMatrix *dst, const Fn8040Matrix34 *src);
/* Law-of-cosines angle between sides a and b opposite side c (a * b must be non-zero; original
 * performs an unchecked division). */
float fn_800162AC(float a, float b, float c, int flip);
/* Aims out from frame towards target and returns the distance (or 0.0f when < 0.0001f); all
 * pointers must be non-null. */
float fn_80016104(Fn8040Matrix34 *out, const Fn8040Vector3 *target, const Fn8040Matrix34 *frame,
                  bool flip);
}

extern "C" void fn_80016414(Fn8040Matrix34 *dst, const RwMatrix *src) {
    dst->values[0][0] = src->right.x;
    dst->values[1][0] = src->right.y;
    dst->values[2][0] = src->right.z;
    dst->values[0][1] = src->up.x;
    dst->values[1][1] = src->up.y;
    dst->values[2][1] = src->up.z;
    dst->values[0][2] = src->at.x;
    dst->values[1][2] = src->at.y;
    dst->values[2][2] = src->at.z;
    dst->values[0][3] = src->pos.x;
    dst->values[1][3] = src->pos.y;
    dst->values[2][3] = src->pos.z;
}

extern "C" void fn_800163F4(Fn8040Matrix34 *destination, const Fn8040Matrix34 *source) {
    fn_8040C148(destination, source);
}

extern "C" void fn_80016390(RwMatrix *dst, const Fn8040Matrix34 *src) {
    dst->right.x = src->values[0][0];
    dst->right.y = src->values[1][0];
    dst->right.z = src->values[2][0];
    dst->up.x = src->values[0][1];
    dst->up.y = src->values[1][1];
    dst->up.z = src->values[2][1];
    dst->at.x = src->values[0][2];
    dst->at.y = src->values[1][2];
    dst->at.z = src->values[2][2];
    dst->pos.x = src->values[0][3];
    dst->pos.y = src->values[1][3];
    dst->pos.z = src->values[2][3];
}

extern "C" void fn_80016370(Fn8040Matrix34 *destination, const Fn8040Matrix34 *source) {
    fn_8040C148(destination, source);
}

extern "C" void fn_80016350(Fn8040Vector3 *destination, const Fn8040Vector3 *source) {
    *destination = *source;
}

extern "C" float fn_800162AC(float a, float b, float c, int flip) {
    float aSq = a * a;
    float bSq = b * b;
    float cSq = c * c;
    float cosAngle = (aSq + bSq - cSq) / (2.0f * (a * b));
    if (cosAngle > 1.0f) {
        cosAngle = 1.0f;
    } else if (cosAngle < -1.0f) {
        cosAngle = -1.0f;
    }
    float sinAngle = std::sqrt(1.0f - cosAngle * cosAngle);
    if (flip != 0) {
        sinAngle = -sinAngle;
        cosAngle = -cosAngle;
    }
    return fn_80016260(sinAngle, cosAngle);
}

extern "C" Fn8040Vector3 fn_80016284(const Fn8040Vector3 &vector) {
    return Fn8040Vector3(-vector.x, -vector.y, -vector.z);
}

extern "C" float fn_80016260(float y, float x) {
    return atan2(y, x);
}

extern "C" float fn_80016104(Fn8040Matrix34 *out, const Fn8040Vector3 *target,
                             const Fn8040Matrix34 *frame, bool flip) {
    Fn8040Vector3 origin;
    origin.x = frame->values[0][3];
    origin.y = frame->values[1][3];
    origin.z = frame->values[2][3];

    Fn8040Vector3 diff;
    diff = fn_8040CD74(target, &origin);

    Fn8040Matrix34 inv;
    fn_8040B4D0(&inv, frame);
    diff = fn_8040B618(inv, diff);
    if (flip) {
        diff = fn_80016284(diff);
    }

    float ySq = diff.y * diff.y;
    float xSq = diff.x * diff.x;
    float zSq = diff.z * diff.z;
    float dist = std::sqrt(zSq + (xSq + ySq));
    if (dist < 0.0001f) {
        return 0.0f;
    }

    fn_8040C148(out, frame);
    fn_8040B884(out, fn_80016260(-diff.y, diff.z));
    float yz = std::sqrt(ySq + zSq);
    fn_8040B848(out, fn_80016260(diff.x, yz));
    return dist;
}

extern "C" float fn_80015EC8(Fn8040Matrix34 *first, Fn8040Matrix34 *second, Fn8040Matrix34 *third,
                             const Fn8040Vector3 *target, const Fn8040Matrix34 *frame,
                             float length0, float length1, float length2, bool bendPositive) {
    float dist = fn_80016104(first, target, frame, false);
    if (dist < 0.0001f) {
        return 0.0f;
    }
    if (dist > length2 + (length0 + length1)) {
        fn_8040C148(second, first);
        fn_8040B52C(second, 0.0f, 0.0f, length0);
        fn_8040C148(third, second);
        fn_8040B52C(third, 0.0f, 0.0f, length1);
        return dist;
    }

    float diff = length2 - length0;
    float sum = length0 + length2;
    float a = 4.0f * length0 * length2;
    float c = diff * diff;
    c += length1 * length1 - dist * dist;
    float b = length1 * sum;
    float disc = b * b - a * c;
    if (disc < 0.0f) {
        return 0.0f;
    }

    float cosTheta = (std::sqrt(disc) - b) / a;
    float theta = fn_80015D68(cosTheta);
    float alpha = fn_8000F3F8((diff * std::sin(theta)) / (cosTheta * sum + length1));
    fn_8040B884(first, bendPositive ? (alpha + theta) : -(alpha + theta));

    fn_8040C148(second, first);
    fn_8040B52C(second, 0.0f, 0.0f, length0);
    fn_8040B884(second, bendPositive ? -theta : theta);

    fn_8040C148(third, second);
    fn_8040B52C(third, 0.0f, 0.0f, length1);
    fn_8040B884(third, bendPositive ? -theta : theta);
    return dist;
}

extern "C" float fn_80015DE0(Fn8040Matrix34 *first, Fn8040Matrix34 *second, float length0,
                             float length1, const Fn8040Vector3 &target,
                             const Fn8040Matrix34 *node) {
    float dist = fn_80016104(first, &target, node, false);
    if (dist < 0.0001f) {
        return 0.0f;
    }
    fn_8040B884(first, fn_800162AC(length0, dist, length1, 0));
    fn_8040C148(second, first);
    fn_8040B52C(second, 0.0f, 0.0f, length0);
    fn_8040B884(second, fn_800162AC(length0, length1, dist, 1));
    return dist;
}

extern "C" float fn_80015DBC(Fn8040Matrix34 *first, Fn8040Matrix34 *second, Fn8040Matrix34 *third,
                             const Fn8040Vector3 *target, const Fn8040Matrix34 *frame,
                             float length0, float length1, float length2) {
    return fn_80015EC8(first, second, third, target, frame, length0, length1, length2, false);
}

extern "C" float fn_80015D68(float value) {
    if (value > 1.0f) {
        return 0.0f;
    }
    if (value < -1.0f) {
        return 0.5f * lbl_805FAD38;
    }
    return acos(value);
}

extern "C" float fn_80015B60(Fn8040Matrix34 *first, Fn8040Matrix34 *second, Fn8040Matrix34 *third,
                             const Fn8040Vector3 *target, const Fn8040Matrix34 *frame,
                             float length0, float length1, float length2) {
    float dist = fn_80016104(first, target, frame, true);
    if (dist < 0.0001f) {
        return 0.0f;
    }
    if (dist > length2 + (length0 + length1)) {
        fn_8040C148(second, first);
        fn_8040B52C(second, 0.0f, 0.0f, -length0);
        fn_8040C148(third, second);
        fn_8040B52C(third, 0.0f, 0.0f, -length1);
        return dist;
    }

    float a = 4.0f * length0 * length2;
    float b = length1 * (length0 + length2);
    float c = (length2 - length0) * (length2 - length0);
    c += length1 * length1 - dist * dist;
    float disc = b * b - a * c;
    if (disc < 0.0f) {
        return 0.0f;
    }

    float cosTheta = (std::sqrt(disc) - b) / a;
    float theta = fn_80015D68(cosTheta);
    float alpha = fn_8000F3F8(((length2 - length0) * std::sin(theta)) /
                              (cosTheta * (length0 + length2) + length1));
    fn_8040B884(first, alpha + theta);

    fn_8040C148(second, first);
    fn_8040B52C(second, 0.0f, 0.0f, -length0);
    fn_8040B884(second, -theta);

    fn_8040C148(third, second);
    fn_8040B52C(third, 0.0f, 0.0f, -length1);
    fn_8040B884(third, -theta);
    return dist;
}
