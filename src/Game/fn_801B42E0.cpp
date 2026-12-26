/* PathCtrl Pimpl wrapper (placeholder class/file name; no RTTI record; method and member names
 * inferred). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/UnkPathFollower_801B42E0.h"
#include <dolphin/types.h>

/* Filter callback for FindNearestPath (requires non-null record). */
static bool fn_801B483C(const UnkPathFilterRecord_8001CDA0 *record) {
    return (record->field_0x0 & 0x00410000) != 0;
}

/* Computes rotated forward (-Z) and up (+Y) basis vectors from the rotation rot (ROTATE_ORDER_YXZ;
 * requires non-null forward and up). */
static void fn_801B4724(Vector3 *forward, Vector3 *up, const UnkRotation3 &rot) {
    *up = Vector3(0.0f, 1.0f, 0.0f);
    *up = RotateY(*up, rot.y);
    *up = RotateX(*up, rot.x);
    *up = RotateZ(*up, rot.z);

    *forward = Vector3(0.0f, 0.0f, -1.0f);
    *forward = RotateY(*forward, rot.y);
    *forward = RotateX(*forward, rot.x);
    *forward = RotateZ(*forward, rot.z);
}

UnkPathFollower_801B42E0::Impl::Impl() {}

bool UnkPathFollower_801B42E0::Impl::AttachNearest(const Vector3 &position) {
    if (UnkPathManager_8001B494::Instance()->FindNearestPath(&m_path, 0.0f, &position,
                                                             &lbl_805E07A0, 0, fn_801B483C, 0)) {
        return Advance(0.0f);
    }
    return false;
}

bool UnkPathFollower_801B42E0::Impl::AttachAtPosition(const Vector3 *position) {
    if (m_path.FindNearestOnLink(position, &lbl_805E07A0, 0, 0.0f)) {
        return Advance(0.0f);
    }
    return false;
}

bool UnkPathFollower_801B42E0::Impl::Advance(float distance) {
    UnkPathManager_8001B494 *pathManager = UnkPathManager_8001B494::Instance();
    UnkRotation3 rot;
    bool finished = false;
    if (m_path.IsValid()) {
        finished = !pathManager->AdvanceAlongPath(&m_path, 0, &m_position, distance, &rot, 1);
        if (!finished && m_path.IsAtStart()) {
            finished = true;
        }
        fn_801B4724(&m_forward, &m_up, rot);
    }
    return finished;
}

void UnkPathFollower_801B42E0::Impl::GetPose(Vector3 *position, Vector3 *forward,
                                             Vector3 *up) const {
    if (m_path.IsValid()) {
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
    return m_path.IsValid();
}

UnkPathFollower_801B42E0::UnkPathFollower_801B42E0() : m_impl(new Impl()) {}

UnkPathFollower_801B42E0::~UnkPathFollower_801B42E0() {}

bool UnkPathFollower_801B42E0::AttachNearest(const Vector3 &position) {
    return m_impl->AttachNearest(position);
}

bool UnkPathFollower_801B42E0::AttachAtPosition(const Vector3 *position) {
    return m_impl->AttachAtPosition(position);
}

bool UnkPathFollower_801B42E0::Advance(float distance) {
    return m_impl->Advance(distance);
}

void UnkPathFollower_801B42E0::GetPose(Vector3 *position, Vector3 *forward, Vector3 *up) const {
    m_impl->GetPose(position, forward, up);
}

bool UnkPathFollower_801B42E0::IsAttached() const {
    return m_impl->IsAttached();
}
