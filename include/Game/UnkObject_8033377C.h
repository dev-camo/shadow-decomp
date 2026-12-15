#ifndef GAME_UNKOBJECT_8033377C_H
#define GAME_UNKOBJECT_8033377C_H

#include "Game/CollisionEffect.h"
#include "Game/TVehicleBase.h"
#include "Game/UnkBitFlags_80014E04.h"
#include "Game/fn_800979E8.h"
#include "Game/fn_8040_vector_types.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The 0x28-byte object that Vehicle::AirSaucer and Vehicle::Walker allocate in their constructors
 * and keep at 0x9C and 0xA8 (placeholder name; USA (GUPE8P) constructor 0x8033377C, which
 * receives the vehicle, and destructor 0x8033372C; defined in Game/fn_80333098.cpp). It moves a
 * vehicle's collision sphere through the world and keeps the result. Method names follow their
 * addresses; the behaviour in the comments is from their bodies. */
class UnkObject_8033377C {
  public:
    explicit UnkObject_8033377C(Vehicle::TVehicleBase *vehicle);
    ~UnkObject_8033377C();

    /* Flag bit 1: set by a move with landing checks when fn_801BFB70 reports the segment from the
     * start position to the swept position (before ResolveOverlap), cleared by one where it does
     * not; moves without landing checks leave it unchanged. */
    bool fn_803334F0();
    /* Flag bit 0: set by a move with landing checks whose sweep met ground, cleared by one whose
     * sweep did not and by fn_80333568; moves without landing checks leave it unchanged. */
    bool fn_80333518();
    /* Flag bit 2: cleared by every move; set by a move with landing checks whose sweep met ground
     * while bit 0 was clear. */
    bool fn_80333540();
    /* Clears flag bit 0. */
    void fn_80333568();
    /* Sweeps the collision sphere from *position along *movement (both updated) and pushes it out
     * of the world's surfaces. With checkLanding set it also updates the ground flags and tells
     * the vehicle about the ground it stands on. ignored lists collision objects to pass through
     * (or null). Returns whether the sweep met ground at any point (see SweepSphere in
     * Game/fn_80333098.cpp), not whether the final position is on ground. */
    bool fn_80333590(Fn8040Vector3 *position, Fn8040Vector3 *movement, bool checkLanding,
                     const UnkContainer_80097D98 *ignored);
    /* Turns the collision effect on or off for later moves. */
    void fn_80333700(bool value);
    void fn_80333708(float dt);

    /* 0x00 */ Fn8040Vector3 field_0x0; /* cleared by the constructor; no reader known */
    /* 0x0C */ Fn8040Vector3 field_0xC; /* the ground normal of the last move */
    /* 0x18 */ Vehicle::TVehicleBase *m_vehicle;
    /* 0x1C */ UnkBitFlags_80014E04 m_flags;
    /* 0x20 */ CollisionEffect m_effect;
    /* 0x24 */ bool m_effectEnabled;

  private:
    /* Copying is not recovered (declared only, as in C++03). */
    UnkObject_8033377C(const UnkObject_8033377C &);
    UnkObject_8033377C &operator=(const UnkObject_8033377C &);
};
CHECK_SIZEOF(UnkObject_8033377C, 0x28);

#endif
