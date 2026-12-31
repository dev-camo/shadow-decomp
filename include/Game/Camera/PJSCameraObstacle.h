#ifndef GAME_CAMERA_PJSCAMERAOBSTACLE_H
#define GAME_CAMERA_PJSCAMERAOBSTACLE_H

#include "Game/Collision/CollisionFilter.h"
#include "Game/Collision/CollisionResult.h"
#include "Game/Math/Geometry.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

/* What the cameras run into, and how they keep clear of it. All names are inferred, also the
 * namespace, which is that of the collision processes. Addresses are USA (GUPE8P) ones. */
namespace PJSCamera {
namespace Collision {

/* 0x801C7D20 and 0x801C7D04: filters for the queries of the collision world. An obstacle stops the
 * camera: everything whose flags have none of the bits 0x00100108. An occluder hides what is behind
 * it from the camera: everything whose flags have none of the bits 0x00050008. */
bool IsObstacle(const SonicteamUSA::System::Collision::CollisionFilterRecord *record);
bool IsOccluder(const SonicteamUSA::System::Collision::CollisionFilterRecord *record);

/* 0x801C7C70: returns the obstacle nearest to from on the way to to, or null. Tests only the blocks
 * of the stage, no objects. The caller deletes the result. */
SonicteamUSA::System::Collision::CollisionResult *FindObstacle(const Vector3 &from,
                                                               const Vector3 &to);

/* 0x801C7A20: tests the way from headPoint to the eye of the mode and margin beyond it
 * (FindObstacle). Returns false when nothing is there. Otherwise gives the mode a new eye
 * (CameraView::SetEye) and returns true, even when the new eye is where the old one was.
 *
 * The way is free up to margin in front of the obstacle. The difference headPoint - targetPosition
 * is scaled by the length of the free part divided by the distance from headPoint to the eye. The
 * new eye stands behind targetPosition plus the scaled difference, seen from the look point, as far
 * from there as the free part is long. A second test goes from the end of the free part to the new
 * eye. If something is there, the eye goes to the point of the hit.
 *
 * The modes FixLook, FixLook2 and FixLookChar pass their target with the head offset added as
 * headPoint and the target itself as targetPosition, so the difference is the head offset.
 * Vehicle::TVehicleCamera passes the position that it looks at and the eye itself. With that pair
 * an ordinary hit leaves the new eye where the old one was, apart from rounding, and only the
 * second test moves it. A hit at the very end of the tested way can make targetPosition plus the
 * scaled difference coincide with the look point: then Vector3::Normalize gives the zero vector and
 * the look point is the new eye, unless the second test moves it. */
bool PullEyeBeforeObstacle(SonicteamUSA::System::Camera::CameraMode *mode, const Vector3 &headPoint,
                           const Vector3 &targetPosition, float margin);

/* The last two test the objects of the stage as well.
 * 0x801C7920: whether a sphere meets an obstacle on the way. */
bool IsPathBlocked(const Vector3 &from, const Vector3 &to, float radius);
/* 0x801C72B8: moves a sphere towards to and stores in *result where it stops. It slides along what
 * it meets for the rest of the way. Returns whether it met anything. */
bool SlideAlongObstacles(const Vector3 &from, const Vector3 &to, float radius, Vector3 *result);

} // namespace Collision
} // namespace PJSCamera

#endif
