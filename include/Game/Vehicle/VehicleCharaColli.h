#ifndef GAME_VEHICLE_VEHICLECHARACOLLI_H
#define GAME_VEHICLE_VEHICLECHARACOLLI_H

#include "Game/Collision/CharaColliList.h"
#include "Game/Collision/CollisionEffect.h"
#include "Game/Vehicle/VehicleBase.h"
#include "Game/System/BitSet.h"
#include "Game/Math/Geometry.h"
#include <dolphin/types.h>
#include "layout_check.h"

/* The 0x28-byte object that Vehicle::AirSaucer and Vehicle::Walker allocate in their constructors
 * and keep as m_charaColli (class, method, flag, and member names inferred from bodies and
 * callers; USA (GUPE8P) constructor 0x8033377C, which receives the vehicle, and destructor
 * 0x8033372C; defined in VehicleCharaColli.cpp). It moves a vehicle's collision sphere
 * through the world and keeps the result. */
class VehicleCharaColli {
  public:
    /* Bits of m_flags (names inferred from Move and callers). */
    enum Flag { FLAG_ON_GROUND = 0, FLAG_HIT_DEAD_SURFACE = 1, FLAG_JUST_LANDED = 2 };

    explicit VehicleCharaColli(Vehicle::TVehicleBase *vehicle);
    ~VehicleCharaColli();

    /* FLAG_HIT_DEAD_SURFACE: set by a move with landing checks when HitsDeadSurface reports the
     * segment from the start position to the swept position (before ResolveOverlap), cleared by one
     * where it does not; moves without landing checks leave it unchanged (USA (GUPE8P) 0x803334F0).
     * AirSaucer and Walker call TVehicleBase::KillDriver (DeadCommand) when set. */
    bool HitDeadSurface();
    /* FLAG_ON_GROUND: set by a move with landing checks whose sweep met ground, cleared by one
     * whose sweep did not and by ClearOnGround; moves without landing checks leave it unchanged
     * (USA (GUPE8P) 0x80333518). */
    bool IsOnGround();
    /* FLAG_JUST_LANDED: cleared by every move; set by a move with landing checks whose sweep met
     * ground while FLAG_ON_GROUND was clear (USA (GUPE8P) 0x80333540). */
    bool IsJustLanded();
    /* Clears FLAG_ON_GROUND (USA (GUPE8P) 0x80333568). */
    void ClearOnGround();
    /* Sweeps the collision sphere from *position along *movement (both updated) and pushes it out
     * of the world's surfaces. With checkLanding set it also updates the ground flags and tells
     * the vehicle about the ground it stands on. ignored lists collision objects to pass through
     * (or null). Returns whether the sweep met ground at any point (see SweepSphere in
     * VehicleCharaColli.cpp), not whether the final position is on ground (USA (GUPE8P)
     * 0x80333590). */
    bool Move(Vector3 *position, Vector3 *movement, bool checkLanding,
              const CharaColliList *ignored);
    /* Turns the collision effect on or off for later moves (USA (GUPE8P) 0x80333700). */
    void SetEffectEnabled(bool enabled);
    /* Advances m_effect by dt (USA (GUPE8P) 0x80333708). */
    void UpdateEffect(float dt);

    /* 0x00 */ Vector3 field_0x0;      /* cleared by the constructor; no reader known */
    /* 0x0C */ Vector3 m_groundNormal; /* the ground normal of the last move */
    /* 0x18 */ Vehicle::TVehicleBase *m_vehicle;
    /* 0x1C */ BitSet32 m_flags;
    /* 0x20 */ CollisionEffect m_effect;
    /* 0x24 */ bool m_effectEnabled;

  private:
    /* Copying is not recovered (declared only, as in C++03). */
    VehicleCharaColli(const VehicleCharaColli &);
    VehicleCharaColli &operator=(const VehicleCharaColli &);
};
CHECK_SIZEOF_GC(VehicleCharaColli, 0x28);
CHECK_SIZEOF_PS2(VehicleCharaColli, 0x30);

#endif
