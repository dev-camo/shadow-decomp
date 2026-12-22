#include "Game/fn_8040_vector_types.h"

extern "C" float fn_8040D180(const Vector3 &a, const Vector3 &b) {
    const Vector3 &difference = a - b;
    return fn_8040CF2C(difference);
}
