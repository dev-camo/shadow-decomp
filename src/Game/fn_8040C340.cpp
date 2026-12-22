/* The functions of the plane (the original file name is unknown). Definitions are in reverse
 * address order, because deferred inlining emits the last one first. */
#include "Game/Plane.h"

float Plane::SignedDistance(const Vector3 &position) const {
    return (position - point).Dot(normal);
}

float Plane::Project(const Vector3 &position, Vector3 *nearest) const {
    float distance = SignedDistance(position);
    *nearest = position - normal * distance;
    return distance;
}
