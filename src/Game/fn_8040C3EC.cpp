/* Four-component quaternion helpers and static globals lbl_805E0780 / lbl_805E0790 (behaviour
 * inferred; the original function and file names are unknown). Definitions are in reverse address
 * order because MWCC emits them last-defined first under deferred inlining. */
#include <cmath>

#include "Game/fn_8040C874.h"
#include "Game/fn_8040C908.h"
#include "Game/fn_8040CAB4.h"

Fn8040Vector4 lbl_805E0780(0.0f, 0.0f, 0.0f, 0.0f);
Fn8040Vector4 lbl_805E0790(0.0f, 0.0f, 0.0f, 1.0f);

static const int nextIndex[3] = {1, 2, 0};

/* Matching workaround: inferred 4-component dot-product helper shared across fn_8040C3EC (USA
 * 0x8040C3EC), fn_8040C958, and fn_8040CA84 (analogous to fn_8040CF90 for 3-component vectors).
 * Expanding the inline return in fn_8040C3EC triggers post-allocation scheduling of the entry
 * block and reproduces the original dot-product load / saved-register move interleave (without it,
 * 13 words differ in fn_8040C3EC); fn_8040C958 and fn_8040CA84 remain byte-identical with it.
 * Revisit if the original quaternion interface is recovered. */
static inline float QuatDot(const Fn8040Vector4 *a, const Fn8040Vector4 *b) {
    return a->x * b->x + a->y * b->y + a->z * b->z + a->w * b->w;
}

extern "C" {

void fn_8040CAB4(Fn8040Vector4 *destination, const Fn8040Vector4 *input) {
    destination->x += input->x;
    destination->y += input->y;
    destination->z += input->z;
    destination->w += input->w;
}

float fn_8040CA84(const Fn8040Vector4 *vector) {
    return QuatDot(vector, vector);
}

Fn8040Vector4 fn_8040CA10(const Fn8040Vector4 *left, const Fn8040Vector4 *right) {
    return Fn8040Vector4(
        left->w * right->x + left->x * right->w + left->y * right->z - left->z * right->y,
        left->w * right->y + left->y * right->w + left->z * right->x - left->x * right->z,
        left->w * right->z + left->z * right->w + left->x * right->y - left->y * right->x,
        left->w * right->w - left->x * right->x - left->y * right->y - left->z * right->z);
}

void fn_8040C958(Fn8040Vector4 *value) {
    float squared = QuatDot(value, value);
    if (squared >= 1.0e-5f) {
        float inverse = 1.0f / std::sqrt(squared);
        value->x *= inverse;
        value->y *= inverse;
        value->z *= inverse;
        value->w *= inverse;
    } else {
        value->x = value->y = value->z = value->w = 0.0f;
    }
}

Fn8040Vector4 fn_8040C924(const Fn8040Vector4 *input, float scale) {
    return Fn8040Vector4(input->x * scale, input->y * scale, input->z * scale, input->w * scale);
}

void fn_8040C908(Fn8040Vector4 *result) {
    result->x = 0.0f;
    result->y = 0.0f;
    result->z = 0.0f;
    result->w = 1.0f;
}

Fn8040Vector4 fn_8040C874(const Fn8040Vector3 *axis, float angle) {
    float sine;
    float cosine;
    Fn8040Vector3 unitAxis = fn_8040CEE8(*axis);
    fn_80031568(&sine, &cosine, 0.5f * angle);
    Fn8040Vector4 quaternion(sine * unitAxis.x, sine * unitAxis.y, sine * unitAxis.z, cosine);
    return quaternion;
}

Fn8040Vector4 fn_8040C55C(Fn8040Matrix34 *matrix) {
    float trace = fn_8040C168(matrix, 0, 0) + fn_8040C168(matrix, 1, 1) + fn_8040C168(matrix, 2, 2);
    if (trace > 0.0f) {
        float root = std::sqrt(1.0f + trace);
        float scale = 0.5f / root;
        return Fn8040Vector4(scale * (fn_8040C168(matrix, 2, 1) - fn_8040C168(matrix, 1, 2)),
                             scale * (fn_8040C168(matrix, 0, 2) - fn_8040C168(matrix, 2, 0)),
                             scale * (fn_8040C168(matrix, 1, 0) - fn_8040C168(matrix, 0, 1)),
                             0.5f * root);
    } else {
        int i = 0;
        if (fn_8040C168(matrix, 1, 1) > fn_8040C168(matrix, 0, 0)) {
            i = 1;
        }
        if (fn_8040C168(matrix, 2, 2) > fn_8040C168(matrix, i, i)) {
            i = 2;
        }
        int j = nextIndex[i];
        int k = nextIndex[j];
        float components[3];
        float root = std::sqrt(1.0f + (fn_8040C168(matrix, i, i) -
                                       (fn_8040C168(matrix, j, j) + fn_8040C168(matrix, k, k))));
        components[i] = 0.5f * root;
        if (root != 0.0f) {
            root = 0.5f / root;
        }
        components[j] = root * (fn_8040C168(matrix, i, j) + fn_8040C168(matrix, j, i));
        components[k] = root * (fn_8040C168(matrix, i, k) + fn_8040C168(matrix, k, i));
        return Fn8040Vector4(components[0], components[1], components[2],
                             root * (fn_8040C168(matrix, k, j) - fn_8040C168(matrix, j, k)));
    }
}

Fn8040Vector4 fn_8040C3EC(const Fn8040Vector4 *from, const Fn8040Vector4 *to, float t) {
    float dot = QuatDot(from, to);
    float fromWeight;
    float toWeight = 1.0f;
    if (dot < 0.0f) {
        dot = -dot;
        toWeight = -toWeight;
    }

    if (dot <= 0.99999f) {
        float angle = std::acos(dot);
        float sine = std::sin(angle);
        fromWeight = std::sin((1.0f - t) * angle) / sine;
        toWeight *= std::sin(t * angle) / sine;
    } else {
        fromWeight = 1.0f - t;
        toWeight *= t;
    }

    return Fn8040Vector4(
        fromWeight * from->x + toWeight * to->x, fromWeight * from->y + toWeight * to->y,
        fromWeight * from->z + toWeight * to->z, fromWeight * from->w + toWeight * to->w);
}

} // extern "C"
