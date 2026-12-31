#ifndef GAME_MATH_NEARZERO_H
#define GAME_MATH_NEARZERO_H

#include <cmath>

#include "Game/Math/Vector2.h"
#include "Game/Math/Vector3.h"

/* Tests whether a value counts as 0 and whether two values count as equal (names inferred,
 * behaviour from the bodies).
 *
 * The game C++ flags (-inline level=1) do not expand a function whose body calls another inline
 * function. So the tests of floats and every IsNearEqual are called, every file that uses one also
 * compiles a weak copy of it, and the link keeps the first copy. In PoleHolder, the 0.0001 literal
 * of that copy puts the file's .sdata2 literals in the original order (measured), and Geometry.cpp
 * has the literal of its copy in .rodata. The two tests of a vector's length are expanded
 * everywhere; the PS2 release (SLUS-21261) has a copy of both. */

/* Whether the absolute value is below 0.0001. */
inline bool IsNearZero(float value) {
    return std::fabs(value) < 0.0001f;
}

/* The same test again. They are two functions: the game has a copy of both (USA (GUPE8P) 0x8000A950
 * and 0x8000B044, PS2 release 0x31AFB0 and 0x2F3570), and ChaoHolder calls both. */
inline bool IsZero(float value) {
    return std::fabs(value) < 0.0001f;
}

/* Whether IsZero accepts each component. The function is in MatrixUtility.cpp. */
bool IsZero(const Vector3 &v);

/* Whether the squared length is below 0.0001 (PS2 release 0x2B2CD0). */
inline bool IsNearZero(const Vector3 &v) {
    return v.x * v.x + v.y * v.y + v.z * v.z < 0.0001f;
}

/* Whether the squared length is below 0.0001 (PS2 release 0x549490). */
inline bool IsNearZero(const Vector2 &v) {
    return v.x * v.x + v.y * v.y < 0.0001f;
}

/* Whether a and b differ by less than 0.0001. */
inline bool IsNearEqual(float a, float b) {
    return IsNearZero(a - b);
}

/* Whether the squared distance between a and b is below 0.0001. */
inline bool IsNearEqual(const Vector3 &a, const Vector3 &b) {
    return IsNearZero(a - b);
}
inline bool IsNearEqual(const Vector2 &a, const Vector2 &b) {
    return IsNearZero(a - b);
}

#endif
