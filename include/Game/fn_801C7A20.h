#ifndef GAME_FN_801C7A20_H
#define GAME_FN_801C7A20_H

#include "Game/UnkWorldProbe_80021FE4.h"
#include "Game/Geometry.h"

namespace SonicteamUSA {
namespace System {
namespace Camera {
class CameraMode;
} // namespace Camera
} // namespace System
} // namespace SonicteamUSA

extern "C" {
/* Two collision helpers of the camera code that follows the PJSCamera collision processes (USA
 * (GUPE8P) 0x801C7A20 and 0x801C7C70; behaviour inferred from their bodies, parameter names and the
 * bool result inferred).
 *
 * fn_801C7C70 returns the node of the accepted hit nearest to from on the segment from from to to,
 * or null: without a test when the two points are equal, or when there is no accepted hit. It calls
 * fn_80021E24 on the world of ProbeWorldSingleton with the flags 1, CULLING_GROUP_CAMERA and the
 * predicate at 0x801C7D20, which rejects a record when its flags word (0xC) has any bit of
 * 0x00100108 set. Its three callers (fn_801C282C at 0x801C2968, fn_801C7A20 and
 * ProcessDeltaMoveNoLook::fn_801C6A98) manage the returned node with a shared_ptr and
 * checked_deleter. The deleter deletes the node when that shared pointer is destroyed before the
 * caller returns. When the 0x14-byte count block cannot be allocated, the count constructor calls
 * the deleter instead, before the shared pointer's construction completes, and then calls
 * boost::throw_exception with a std::bad_alloc. That function is empty in this build, so the shared
 * pointer keeps the node's address after the deletion, with a null count (for example in
 * fn_801C778C, the count constructor that the shared pointer constructor fn_801C7730 calls: the
 * deleter call at 0x801C77F0 and the throw_exception call at 0x801C7800).
 *
 * fn_801C7A20, with dir the direction from first to the mode's start point normalised by
 * Vector3::Normalized (the zero vector when the two points are too close), tests with fn_801C7C70
 * the segment from first to the start point plus dir * margin. When that returns null it returns 0.
 * Otherwise, with near = the node's hit point - dir * margin and k = |near - first| / |start point
 * - first| (the division has no zero check), it takes c = second + (first - second) * k, normalises
 * c minus the mode's end point in place (Vector3::Normalize) and sets the new start point to c plus
 * that direction times |near - first|. It tests the segment from near to the new start point with
 * fn_801C7C70, replaces the new start point with the hit vector of the node it returns, if any,
 * stores it in the mode and returns 1. */
bool fn_801C7A20(SonicteamUSA::System::Camera::CameraMode *mode, const Vector3 *first,
                 const Vector3 *second, float margin);
SonicteamUSA::System::Collision::CollisionResult *fn_801C7C70(const Vector3 *from,
                                                              const Vector3 *to);
/* Probe predicates: each accepts a record unless its flags word has any bit of its mask set,
 * 0x00100108 for fn_801C7D20 and 0x00050008 for fn_801C7D04. fn_801C7C70's segment query,
 * fn_801C7920's sweep and fn_801C72B8's sweep and slide queries pass fn_801C7D20;
 * StageCameraPostProcess and PJSCamera::CameraModeGeneral's fn_801C2DC8 pass fn_801C7D04 to their
 * segment queries. */
bool fn_801C7D20(const UnkProbeFilterRecord *record);
bool fn_801C7D04(const UnkProbeFilterRecord *record);
/* Whether a sphere of the given radius moved from from to to hits anything (fn_80021934 with
 * fn_801C7D20); false without a test when the two points are equal. */
bool fn_801C7920(const Vector3 *from, const Vector3 *to, float radius);
/* Moves a sphere of the given radius from from towards to and stores in *outPos where it stops,
 * sliding along what it hits; returns whether it hit anything. Preconditions: from, to and outPos
 * must be non-null. When the sweep returns a list, its first node and every node the loop visits
 * must hold a valid hit record, and when the slide query returns a result, that result's hit
 * record must be valid (none of them is checked). */
bool fn_801C72B8(const Vector3 *from, const Vector3 *to, Vector3 *outPos, float radius);
}

#endif
