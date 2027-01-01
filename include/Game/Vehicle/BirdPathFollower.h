#ifndef GAME_VEHICLE_BIRDPATHFOLLOWER_H
#define GAME_VEHICLE_BIRDPATHFOLLOWER_H

#include "Game/Path/PathCtrl.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

/* The path that a bird (Vehicle::BirdBase::BirdBase) follows and the place that it has reached on
 * it; AirWingCamera reads it as well. The names are inferred (no RTTI record). */
class BirdPathFollower {
  public:
    class Impl {
      public:
        Impl();

        bool AttachNearest(const Vector3 &position);
        bool AttachAtPosition(const Vector3 *position);
        bool Advance(float distance);
        void GetPose(Vector3 *position, Vector3 *forward, Vector3 *up) const;
        bool IsAttached() const;

        /* 0x00 */ Vector3 m_position;
        /* 0x0C */ Vector3 m_forward;
        /* 0x18 */ Vector3 m_up;
        /* 0x24 */ SonicteamUSA::System::PathCtrl m_path;
    };

    /* Allocates Impl into m_impl; callers of forwarding methods require allocation to have
     * succeeded (m_impl is dereferenced without null checks). */
    BirdPathFollower();
    ~BirdPathFollower();

    /* Attaches to the nearest matching path via FindNearestPath; returns false if attachment fails,
     * or the result of Advance(0.0f) if attachment succeeds (so a false return can still leave the
     * follower attached). */
    bool AttachNearest(const Vector3 &position);
    /* Attaches to a path near position via MoveToNearestPoint (name inferred); returns false if
     * attachment fails, or the result of Advance(0.0f) if attachment succeeds (so a false return
     * can still leave the follower attached). */
    bool AttachAtPosition(const Vector3 *position);
    /* Advances along the attached path by distance and updates cached position/basis. Returns
     * false when unattached, or true when AdvanceAlongPath returns false or IsAtStart reports the
     * path end (and false otherwise). */
    bool Advance(float distance);
    /* Copies cached position, forward, and/or up vectors when attached; each output pointer may
     * be null to skip that component. */
    void GetPose(Vector3 *position, Vector3 *forward, Vector3 *up) const;
    bool IsAttached() const;

    /* 0x0 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF_GC(BirdPathFollower::Impl, 0x7C);
CHECK_SIZEOF_PS2(BirdPathFollower::Impl, 0x90);
CHECK_SIZEOF(BirdPathFollower, 0x4);

#endif
