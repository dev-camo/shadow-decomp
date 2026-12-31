#ifndef GAME_COLLISION_COLLISIONEFFECT_H
#define GAME_COLLISION_COLLISIONEFFECT_H

#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

/* The implementation object that CollisionEffect forwards to (class name inferred). Defined in
 * CollisionEffect.cpp. */
class CollisionEffectImpl;

/* Original RTTI name (from the RTTI of the counted block that holds it). Each method below
 * forwards to a function of the implementation object that m_impl holds (IsActive, USA (GUPE8P)
 * 0x803444B0, returns the implementation object's first byte); they are called through
 * EnemyWalkerCommon, TVehicleCarMove and VehicleCharaColli.cpp, and their names and parameter
 * spellings are inferred from those calls. m_impl is a boost::scoped_ptr: its destructor (USA
 * (GUPE8P) 0x80344598) passes the pointer to checked_delete (0x803445E4), which calls the
 * implementation's deleting destructor (0x80344B7C with 1). It also makes the class non-copyable. */
class CollisionEffect {
  public:
    /* Returns whether a continuous effect is active (name inferred). */
    bool IsActive();
    /* Stops the active effect (name inferred); Vehicle::TVehicleCarMove calls it in place of
     * PlayContinuous when there is nothing to show. */
    void Stop();
    /* Requests the continuous ground effect for the surface kind at position, oriented along
     * direction (name inferred; attr is the surface attribute and is not used). */
    void PlayContinuous(const Vector3 *position, const Vector3 *direction, int attr,
                        unsigned int kind);
    /* Starts the one-shot ground effect for the surface kind at position, oriented along direction
     * (name inferred; attr is the surface attribute and is not used). */
    void PlayOneShot(const Vector3 *position, const Vector3 *direction, int attr,
                     unsigned int kind);
    /* Advances the active effect and stops a continuous one when a frame passes without a
     * request (name inferred). */
    void Update(float dt);

    /* Creates the implementation object with new (USA (GUPE8P) 0x80344608). */
    CollisionEffect();
    /* Deletes the implementation object through the scoped pointer (USA (GUPE8P) 0x8034454C). */
    ~CollisionEffect();

    /* 0x0 */ boost::scoped_ptr<CollisionEffectImpl> m_impl;
};
CHECK_SIZEOF(CollisionEffect, 0x4);

/* Sets (SetStageCollisionEffect) or restores (ResetStageCollisionEffect) entry 14 of the
 * collision effects' table and of the player's (names inferred; behaviour from their bodies). */
void SetStageCollisionEffect();
void ResetStageCollisionEffect();

#endif
