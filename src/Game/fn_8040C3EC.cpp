/* Four-component quaternion helpers and globals lbl_805E0780 / lbl_805E0790 (behaviour
 * inferred; the original function and file names are unknown). Definitions are in reverse address
 * order because MWCC emits them last-defined first under deferred inlining. */
#include <cmath>

#include "Game/fn_8040C874.h"
#include "Game/fn_8040C908.h"
#include "Game/fn_8040CAB4.h"

Quat lbl_805E0780(0.0f, 0.0f, 0.0f, 0.0f);
Quat lbl_805E0790(0.0f, 0.0f, 0.0f, 1.0f);

static const int nextIndex[3] = {1, 2, 0};

/* Matching workaround: inferred 4-component dot-product helper shared across fn_8040C3EC (USA
 * 0x8040C3EC), fn_8040C958, and fn_8040CA84 (analogous to fn_8040CF90 for 3-component vectors).
 * Expanding the inline return in fn_8040C3EC triggers post-allocation scheduling of the entry
 * block and reproduces the original dot-product load / saved-register move interleave (without it,
 * 13 words differ in fn_8040C3EC); fn_8040C958 and fn_8040CA84 remain byte-identical with it.
 * Revisit if the original quaternion interface is recovered. */
static inline float QuatDot(const Quat *a, const Quat *b) {
    return a->x * b->x + a->y * b->y + a->z * b->z + a->w * b->w;
}

extern "C" {

void fn_8040CAB4(Quat *destination, const Quat *input) {
    destination->x += input->x;
    destination->y += input->y;
    destination->z += input->z;
    destination->w += input->w;
}

float fn_8040CA84(const Quat *vector) {
    return QuatDot(vector, vector);
}

Quat fn_8040CA10(const Quat *left, const Quat *right) {
    return Quat(left->w * right->x + left->x * right->w + left->y * right->z - left->z * right->y,
                left->w * right->y + left->y * right->w + left->z * right->x - left->x * right->z,
                left->w * right->z + left->z * right->w + left->x * right->y - left->y * right->x,
                left->w * right->w - left->x * right->x - left->y * right->y - left->z * right->z);
}

void fn_8040C958(Quat *value) {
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

Quat fn_8040C924(const Quat *input, float scale) {
    return Quat(input->x * scale, input->y * scale, input->z * scale, input->w * scale);
}

void fn_8040C908(Quat *result) {
    result->x = 0.0f;
    result->y = 0.0f;
    result->z = 0.0f;
    result->w = 1.0f;
}

Quat fn_8040C874(const Vector3 *axis, float angle) {
    float sine;
    float cosine;
    Vector3 unitAxis = axis->Normalized();
    fn_80031568(&sine, &cosine, 0.5f * angle);
    return Quat(sine * unitAxis.x, sine * unitAxis.y, sine * unitAxis.z, cosine);
}

Quat fn_8040C55C(const Matrix34 *matrix) {
    float trace = matrix->At(0, 0) + matrix->At(1, 1) + matrix->At(2, 2);
    if (trace > 0.0f) {
        float root = std::sqrt(1.0f + trace);
        float scale = 0.5f / root;
        return Quat(scale * (matrix->At(2, 1) - matrix->At(1, 2)),
                    scale * (matrix->At(0, 2) - matrix->At(2, 0)),
                    scale * (matrix->At(1, 0) - matrix->At(0, 1)), 0.5f * root);
    } else {
        int i = 0;
        if (matrix->At(1, 1) > matrix->At(0, 0)) {
            i = 1;
        }
        if (matrix->At(2, 2) > matrix->At(i, i)) {
            i = 2;
        }
        int j = nextIndex[i];
        int k = nextIndex[j];
        float components[3];
        float root = std::sqrt(1.0f + (matrix->At(i, i) - (matrix->At(j, j) + matrix->At(k, k))));
        components[i] = 0.5f * root;
        if (root != 0.0f) {
            root = 0.5f / root;
        }
        components[j] = root * (matrix->At(i, j) + matrix->At(j, i));
        components[k] = root * (matrix->At(i, k) + matrix->At(k, i));
        return Quat(components[0], components[1], components[2],
                    root * (matrix->At(k, j) - matrix->At(j, k)));
    }
}

Quat fn_8040C3EC(const Quat *from, const Quat *to, float t) {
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

    return Quat(fromWeight * from->x + toWeight * to->x, fromWeight * from->y + toWeight * to->y,
                fromWeight * from->z + toWeight * to->z, fromWeight * from->w + toWeight * to->w);
}

} // extern "C"
