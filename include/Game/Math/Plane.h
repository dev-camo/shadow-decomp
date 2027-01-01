#ifndef GAME_MATH_PLANE_H
#define GAME_MATH_PLANE_H

#include "Game/Math/Vector3.h"
#include "layout_check.h"

/* A plane, given by one of its points and its normal. The distances are correct when the normal has
 * length 1.
 *
 * The names of the class and its functions are inferred from what they do. In the Xbox version of
 * the game both functions are members (0x30F0D0 and 0x30F100 in the North American release). */
struct Plane {
    Plane(const Vector3 &point_, const Vector3 &normal_) : point(point_), normal(normal_) {}

    /* The distance of a position from the plane, negative behind it. */
    float SignedDistance(const Vector3 &position) const;
    /* Stores the point of the plane that is nearest to position, and returns SignedDistance. */
    float Project(const Vector3 &position, Vector3 *nearest) const;

    /* 0x00 */ Vector3 point;
    /* 0x0C */ Vector3 normal;
};
CHECK_SIZEOF_GC(Plane, 0x18);

#endif
