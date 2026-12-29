#ifndef GAME_FN_8026EE9C_H
#define GAME_FN_8026EE9C_H

#include "Game/CollisionFilter.h"
#include "Game/CollisionResultList.h"
#include "Game/Geometry.h"

extern "C" {
/* Moves a sphere of the given radius from start towards position, sliding along the land and the
 * collision objects that it meets, and stores where it ends up in position (behaviour and names
 * inferred; the original names are unknown). It passes velocity, a copy of start, position - start,
 * filter, context and radius to SlideSphereThroughCollision and returns that function's byte
 * result. filter decides what the sphere can meet and receives context in its records;
 * ElecSecurityCode passes its character info's velocity. */
bool MoveSphereThroughCollision(Vector3 *position, const Vector3 *start, Vector3 *velocity,
                                SonicteamUSA::System::Collision::CollisionFilter filter,
                                std::intptr_t context, float radius);
/* The correction for a list of hits, or the zero vector for a null or empty list (behaviour
 * inferred): the sum, over the hits whose fn_80099080 word is 1 and whose float at 0x10 of the
 * part at 0xC is negative, of the hit's vector at 0x20 times minus that float, plus the mean over
 * all hits of that vector times 0.02. */
Vector3 ComputeSphereCollisionPush(SonicteamUSA::System::Collision::CollisionResultList *hits);
/* Starts from motion and, for each hit whose vector at 0x20 has a dot product with it that is not
 * above 0, sets blocked to true and subtracts that vector times the dot product; from velocity it
 * subtracts the same vector times its dot product with velocity. Returns what is left of motion
 * (behaviour inferred). */
Vector3 ClipSphereSlideMotion(Vector3 *velocity, const Vector3 *motion,
                              SonicteamUSA::System::Collision::CollisionResultList *hits,
                              bool *blocked);
/* Moves a sphere of the given radius from position by motion in at most five steps (behaviour
 * inferred). Each step asks the collision manager (FindHitsAlongMotion) for what the sphere meets
 * on the way, moves by the step and by ComputeSphereCollisionPush's correction, and continues with
 * what ClipSphereSlideMotion leaves of the motion that the step did not cover; it stops when
 * nothing was met or when the squared length of that rest is below 0.0001. position receives where
 * the sphere ends up and motion how far it came; the result is the flag that ClipSphereSlideMotion
 * sets. */
bool SlideSphereThroughCollision(Vector3 *velocity, Vector3 *position, Vector3 *motion,
                                 SonicteamUSA::System::Collision::CollisionFilter filter,
                                 std::intptr_t context, float radius);
}

#endif
