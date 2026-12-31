#ifndef GAME_VEHICLE_AIRSAUCERPATHFOLLOWER_H
#define GAME_VEHICLE_AIRSAUCERPATHFOLLOWER_H

#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

/* The path follower at 0xA0 of Vehicle::AirSaucer (class name inferred; USA (GUPE8P) constructor
 * 0x803345C4). Like BirdPathFollower, whose code has the same shape, it forwards to an Impl that
 * holds a PathCtrl (AirSaucerPathFollower.cpp). The method names are inferred from that class. The
 * forwarding methods require the allocation in the constructor to have succeeded. */
class AirSaucerPathFollower {
  public:
    class Impl;

    AirSaucerPathFollower();
    ~AirSaucerPathFollower();

    /* Copies the cached position, forward and up vectors when attached; each output pointer may
     * be null (AirSaucer passes null for two of them at USA (GUPE8P) 0x801B187C). */
    void GetPose(Vector3 *position, Vector3 *forward, Vector3 *up) const;
    /* Moves along the attached path by distance and recomputes the pose. Returns false when no
     * path is attached or when AdvanceAlongPath reports the end of the path, and true while the
     * follower is still on it (AirSaucer keeps updating its pose while this is true). */
    bool Advance(float distance);
    /* Attaches to the nearest path near position along direction whose record has bit 0x200 or
     * 0x80000 set. Returns false when none is found, otherwise the result of Advance(0.0f), so a
     * false result can still leave the follower attached. Both pointers must be valid: they are
     * passed on to FindNearestPath without a null test. */
    bool AttachNearest(const Vector3 *position, const Vector3 *direction);

    /* 0x0 */ boost::scoped_ptr<Impl> m_impl;

  private:
    /* Copying is not recovered (declared only, as in C++03). */
    AirSaucerPathFollower(const AirSaucerPathFollower &);
    AirSaucerPathFollower &operator=(const AirSaucerPathFollower &);
};
CHECK_SIZEOF(AirSaucerPathFollower, 0x4);

#endif
