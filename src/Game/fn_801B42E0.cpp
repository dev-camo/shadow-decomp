/* PathCtrl Pimpl wrapper (placeholder class/file name; no RTTI record; method and member names
 * inferred). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/PathCtrl.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

extern "C" {
/* Returns true when path has reached its end (behaviour inferred from callers). */
bool fn_80018030(SonicteamUSA::System::PathCtrl *path);
/* Attaches path to the named path entry with initial distance, direction, and output index
 * (behaviour inferred from callers; original signature unrecovered). */
bool fn_80018150(SonicteamUSA::System::PathCtrl *path, const char *name, float distance,
                 const Fn8040Vector3 *direction, int *result);
}

/* Filter callback for fn_8001CDA0 (requires non-null record). */
static bool fn_801B483C(const UnkPathFilterRecord_8001CDA0 *record) {
    return (record->field_0x0 & 0x00410000) != 0;
}

/* Computes rotated forward (-Z) and up (+Y) basis vectors from Euler angles rot (order Y, X, Z;
 * requires non-null forward and up). */
static void fn_801B4724(Fn8040Vector3 *forward, Fn8040Vector3 *up, const UnkRotation3 &rot) {
    *up = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    *up = fn_8040D0AC(*up, rot.y);
    *up = fn_8040D118(*up, rot.x);
    *up = fn_8040D044(*up, rot.z);

    *forward = Fn8040Vector3(0.0f, 0.0f, -1.0f);
    *forward = fn_8040D0AC(*forward, rot.y);
    *forward = fn_8040D118(*forward, rot.x);
    *forward = fn_8040D044(*forward, rot.z);
}

class UnkPathFollower_801B42E0 {
  public:
    class Impl {
      public:
        Impl();

        bool AttachNearest(const Fn8040Vector3 &position);
        bool AttachByName(const char *name);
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
    /* Attaches to the named path via fn_80018150; returns false if attachment fails, or the result
     * of Advance(0.0f) if attachment succeeds (so a false return can still leave the follower
     * attached). */
    bool AttachByName(const char *name);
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

UnkPathFollower_801B42E0::Impl::Impl() {}

bool UnkPathFollower_801B42E0::Impl::AttachNearest(const Fn8040Vector3 &position) {
    if (fn_8001CDA0(fn_8001B494(), &m_path, 0.0f, &position, &lbl_805E07A0, 0, fn_801B483C, 0)) {
        return Advance(0.0f);
    }
    return false;
}

bool UnkPathFollower_801B42E0::Impl::AttachByName(const char *name) {
    if (fn_80018150(&m_path, name, 0.0f, &lbl_805E07A0, 0)) {
        return Advance(0.0f);
    }
    return false;
}

bool UnkPathFollower_801B42E0::Impl::Advance(float distance) {
    UnkCollision_8001B494 *collision = fn_8001B494();
    UnkRotation3 rot;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    bool finished = false;
    if (fn_800ABDCC(&m_path)) {
        finished = !fn_8001C91C(collision, &m_path, 0, &m_position, distance, &rot, 1);
        if (!finished && fn_80018030(&m_path)) {
            finished = true;
        }
        fn_801B4724(&m_forward, &m_up, rot);
    }
    return finished;
}

void UnkPathFollower_801B42E0::Impl::GetPose(Fn8040Vector3 *position, Fn8040Vector3 *forward,
                                             Fn8040Vector3 *up) const {
    /* fn_800ABDCC only reads PathCtrl's weak counter without mutating it. */
    if (fn_800ABDCC(const_cast<SonicteamUSA::System::PathCtrl *>(&m_path))) {
        if (position != 0) {
            *position = m_position;
        }
        if (up != 0) {
            *up = m_up;
        }
        if (forward != 0) {
            *forward = m_forward;
        }
    }
}

bool UnkPathFollower_801B42E0::Impl::IsAttached() const {
    return fn_800ABDCC(const_cast<SonicteamUSA::System::PathCtrl *>(&m_path));
}

UnkPathFollower_801B42E0::UnkPathFollower_801B42E0() : m_impl(new Impl()) {}

UnkPathFollower_801B42E0::~UnkPathFollower_801B42E0() {}

bool UnkPathFollower_801B42E0::AttachNearest(const Fn8040Vector3 &position) {
    return m_impl->AttachNearest(position);
}

bool UnkPathFollower_801B42E0::AttachByName(const char *name) {
    return m_impl->AttachByName(name);
}

bool UnkPathFollower_801B42E0::Advance(float distance) {
    return m_impl->Advance(distance);
}

void UnkPathFollower_801B42E0::GetPose(Fn8040Vector3 *position, Fn8040Vector3 *forward,
                                       Fn8040Vector3 *up) const {
    m_impl->GetPose(position, forward, up);
}

bool UnkPathFollower_801B42E0::IsAttached() const {
    return m_impl->IsAttached();
}
