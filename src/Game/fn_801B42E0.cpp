/* PathCtrl Pimpl wrapper (placeholder class/file name; no RTTI record; method and member names
 * inferred). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/UnkPathFollower_801B42E0.h"
#include <dolphin/types.h>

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

UnkPathFollower_801B42E0::Impl::Impl() {}

bool UnkPathFollower_801B42E0::Impl::AttachNearest(const Fn8040Vector3 &position) {
    if (UnkPathManager_8001B494::Instance()->fn_8001CDA0(&m_path, 0.0f, &position, &lbl_805E07A0, 0,
                                                         fn_801B483C, 0)) {
        return Advance(0.0f);
    }
    return false;
}

bool UnkPathFollower_801B42E0::Impl::AttachAtPosition(const Fn8040Vector3 *position) {
    if (m_path.fn_80018150(position, &lbl_805E07A0, 0, 0.0f)) {
        return Advance(0.0f);
    }
    return false;
}

bool UnkPathFollower_801B42E0::Impl::Advance(float distance) {
    UnkPathManager_8001B494 *pathManager = UnkPathManager_8001B494::Instance();
    UnkRotation3 rot;
    rot.x = 0.0f;
    rot.y = 0.0f;
    rot.z = 0.0f;
    bool finished = false;
    if (fn_800ABDCC(&m_path)) {
        finished = !pathManager->fn_8001C91C(&m_path, 0, &m_position, distance, &rot, 1);
        if (!finished && m_path.fn_80018030()) {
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

bool UnkPathFollower_801B42E0::AttachAtPosition(const Fn8040Vector3 *position) {
    return m_impl->AttachAtPosition(position);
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
