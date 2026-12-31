#ifndef GAME_MOTION_MOTIONQUAT_H
#define GAME_MOTION_MOTIONQUAT_H

#include "Game/Math/Geometry.h"
#include "Game/Math/Quat.h"

/* The quaternions of the motion library (MotionQuat.cpp). All names here are inferred. */

extern "C" {

void MotionQuatToMatrix(Matrix34 *matrix, const Quat *quaternion);
void MotionMatrixToQuat(Quat *quaternion, const Matrix34 *matrix);

/* The spherical interpolation from b (t = 0) to a (t = 1). It takes the shorter way: when the two
 * point away from each other, it ends at -a. All functions that return a value return 1. */
int MotionQuatSlerp(Quat *result, const Quat *a, const Quat *b, float t);
/* The same without the test for the shorter way. */
int MotionQuatSlerpNoInvert(Quat *result, const Quat *a, const Quat *b, float t);
/* The spherical cubic interpolation from b to a with a control point for each. */
int MotionQuatSquad(Quat *result, const Quat *a, const Quat *controlA, const Quat *b,
                    const Quat *controlB, float t);
/* Changes the sign of the quaternion when it points away from the other one. */
void MotionQuatAlign(Quat *quaternion, const Quat *other);
}

#endif
