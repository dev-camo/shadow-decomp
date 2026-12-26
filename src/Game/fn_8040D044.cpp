/* Functions of three-component vectors that are not members (the original file name is unknown).
 * Definitions are in reverse address order, because deferred inlining emits the last one first. */
#include "Game/SineCosine.h"
#include "Game/fn_8040_vector_types.h"

float Distance(const Vector3 &left, const Vector3 &right) {
    return (left - right).Length();
}

float DistanceSquared(const Vector3 &left, const Vector3 &right) {
    return (left - right).LengthSquared();
}

Vector3 RotateX(const Vector3 &vector, float angle) {
    float sine;
    float cosine;
    GetSineCosine(&sine, &cosine, angle);

    return Vector3(vector.x, vector.y * cosine - vector.z * sine,
                   vector.y * sine + vector.z * cosine);
}

Vector3 RotateY(const Vector3 &vector, float angle) {
    float sine;
    float cosine;
    GetSineCosine(&sine, &cosine, angle);

    return Vector3(vector.x * cosine + vector.z * sine, vector.y,
                   -vector.x * sine + vector.z * cosine);
}

Vector3 RotateZ(const Vector3 &vector, float angle) {
    float sine;
    float cosine;
    GetSineCosine(&sine, &cosine, angle);

    return Vector3(vector.x * cosine - vector.y * sine, vector.x * sine + vector.y * cosine,
                   vector.z);
}
