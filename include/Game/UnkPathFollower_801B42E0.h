#ifndef GAME_UNKPATHFOLLOWER_801B42E0_H
#define GAME_UNKPATHFOLLOWER_801B42E0_H

#include "Game/PathCtrl.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

/* Path-following helper used by AirWing and AirWingCamera (placeholder name; original class name
 * is not present in RTTI). Holds a scoped_ptr to its 0x7C-byte Impl. */
class UnkPathFollower_801B42E0 {
  public:
    class Impl {
      public:
        Impl();

        bool AttachNearest(const Fn8040Vector3 &position);
        bool AttachAtPosition(const Fn8040Vector3 *position);
        bool Advance(float distance);
        void GetPose(Fn8040Vector3 *position, Fn8040Vector3 *forward, Fn8040Vector3 *up) const;
        bool IsAttached() const;

        /* 0x00 */ Fn8040Vector3 m_position;
        /* 0x0C */ Fn8040Vector3 m_forward;
        /* 0x18 */ Fn8040Vector3 m_up;
        /* 0x24 */ SonicteamUSA::System::PathCtrl m_path;
    };

    /* Allocates Impl into m_impl; callers of forwarding methods require allocation to have
     * succeeded (m_impl is dereferenced without null checks). */
    UnkPathFollower_801B42E0();
    ~UnkPathFollower_801B42E0();

    /* Attaches to the nearest matching path via fn_8001CDA0; returns false if attachment fails, or
     * the result of Advance(0.0f) if attachment succeeds (so a false return can still leave the
     * follower attached). */
    bool AttachNearest(const Fn8040Vector3 &position);
    /* Attaches to a path near position via fn_80018150 (name inferred); returns false if
     * attachment fails, or the result of Advance(0.0f) if attachment succeeds (so a false return
     * can still leave the follower attached). */
    bool AttachAtPosition(const Fn8040Vector3 *position);
    /* Advances along the attached path by distance and updates cached position/basis. Returns
     * false when unattached, or true when fn_8001C91C returns false or fn_80018030 reports the
     * path end (and false otherwise). */
    bool Advance(float distance);
    /* Copies cached position, forward, and/or up vectors when attached; each output pointer may
     * be null to skip that component. */
    void GetPose(Fn8040Vector3 *position, Fn8040Vector3 *forward, Fn8040Vector3 *up) const;
    bool IsAttached() const;

    /* 0x0 */ boost::scoped_ptr<Impl> m_impl;
};
CHECK_SIZEOF(UnkPathFollower_801B42E0::Impl, 0x7C);
CHECK_SIZEOF(UnkPathFollower_801B42E0, 0x4);

#endif
