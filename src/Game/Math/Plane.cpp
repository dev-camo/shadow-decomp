/* The functions of Plane (file name inferred from the class, see Matrix34.cpp). Definitions are in
 * reverse address order, because deferred inlining emits the last one first. */
#include "Game/Math/Plane.h"

float Plane::SignedDistance(const Vector3 &position) const {
    return (position - point).Dot(normal);
}

float Plane::Project(const Vector3 &position, Vector3 *nearest) const {
    float distance = SignedDistance(position);
    *nearest = position - normal * distance;
    return distance;
}
