/* Vector and matrix math helpers (behaviour inferred; original names and filename unknown).
 * Definitions are in reverse address order because deferred inlining emits functions last-defined
 * first. */
#include <cmath>

#include "Game/fn_8000A950_near_zero.h"
#include "Game/fn_8004962C.h"
#include "Game/fn_8040_vector_types.h"

extern "C" {

void fn_800498A0(Fn8040Matrix34 *matrix, const Fn8040Vector3 *axis, float angle) {
    float x = axis->x;
    float y = axis->y;
    float z = axis->z;
    float sine = std::sin(angle);
    float cosine = std::cos(angle);
    float oneMinusCosine = 1.0f - cosine;

    *fn_8040C17C(matrix, 0, 0) = oneMinusCosine * (x * x) + cosine;
    *fn_8040C17C(matrix, 1, 0) = oneMinusCosine * (x * y) + z * sine;
    *fn_8040C17C(matrix, 2, 0) = oneMinusCosine * (z * x) - y * sine;
    *fn_8040C17C(matrix, 0, 1) = oneMinusCosine * (x * y) - z * sine;
    *fn_8040C17C(matrix, 1, 1) = oneMinusCosine * (y * y) + cosine;
    *fn_8040C17C(matrix, 2, 1) = oneMinusCosine * (y * z) + x * sine;
    *fn_8040C17C(matrix, 0, 2) = oneMinusCosine * (z * x) + y * sine;
    *fn_8040C17C(matrix, 1, 2) = oneMinusCosine * (y * z) - x * sine;
    *fn_8040C17C(matrix, 2, 2) = oneMinusCosine * (z * z) + cosine;
    *fn_8040C17C(matrix, 0, 3) = 0.0f;
    *fn_8040C17C(matrix, 1, 3) = 0.0f;
    *fn_8040C17C(matrix, 2, 3) = 0.0f;
}

Fn8040Matrix34 fn_80049778(const Fn8040Vector3 &axis, float angle) {
    float x = axis.x;
    float y = axis.y;
    float z = axis.z;
    float sine = std::sin(angle);
    float cosine = std::cos(angle);
    float oneMinusCosine = 1.0f - cosine;

    return Fn8040Matrix34(x * x * oneMinusCosine + cosine, x * y * oneMinusCosine - z * sine,
                          z * x * oneMinusCosine + y * sine, 0.0f,
                          x * y * oneMinusCosine + z * sine, y * y * oneMinusCosine + cosine,
                          y * z * oneMinusCosine - x * sine, 0.0f,
                          z * x * oneMinusCosine - y * sine, y * z * oneMinusCosine + x * sine,
                          z * z * oneMinusCosine + cosine, 0.0f);
}

Fn8040Vector3 fn_800496F8(const Fn8040Matrix34 *matrix) {
    return Fn8040Vector3(fn_8040C168(matrix, 0, 3), fn_8040C168(matrix, 1, 3),
                         fn_8040C168(matrix, 2, 3));
}

void fn_80049690(Fn8040Vector3 *translation, const Fn8040Matrix34 *matrix) {
    translation->x = fn_8040C168(matrix, 0, 3);
    translation->y = fn_8040C168(matrix, 1, 3);
    translation->z = fn_8040C168(matrix, 2, 3);
}

bool fn_8004962C(const Fn8040Vector3 *v) {
    if (fn_8000B044(v->x) && fn_8000B044(v->y) && fn_8000B044(v->z)) {
        return true;
    }
    return false;
}
}
