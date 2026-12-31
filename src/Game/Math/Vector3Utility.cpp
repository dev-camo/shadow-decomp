/* The functions of Vector3.h that are not members (file name inferred; it fits the alphabetical
 * order, see Matrix34.cpp). Definitions are in reverse address order, because deferred inlining
 * emits the last one first. */
#include "Game/Math/SineCosine.h"
#include "Game/Math/Geometry.h"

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
