/* The path follower of the birds (BirdPathFollower; file, class and function names inferred, no
 * RTTI record). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/BirdPathFollower.h"
#include <dolphin/types.h>

/* The path filter of the birds (name inferred). */
static bool IsBirdPath(const PathFilterRecord *record) {
    return (record->flags & (PATH_FLAG_AIR_WING | PATH_FLAG_USER_1)) != 0;
}

/* Turns the forward (-Z) and the up (+Y) vector by rot (ROTATE_ORDER_YXZ). forward and up must not
 * be null. */
static void GetForwardAndUp(Vector3 *forward, Vector3 *up, const Angle3 &rot) {
    *up = Vector3(0.0f, 1.0f, 0.0f);
    *up = RotateY(*up, rot.y);
    *up = RotateX(*up, rot.x);
    *up = RotateZ(*up, rot.z);

    *forward = Vector3(0.0f, 0.0f, -1.0f);
    *forward = RotateY(*forward, rot.y);
    *forward = RotateX(*forward, rot.x);
    *forward = RotateZ(*forward, rot.z);
}

BirdPathFollower::Impl::Impl() {}

bool BirdPathFollower::Impl::AttachNearest(const Vector3 &position) {
    if (PathManager::Instance()->FindNearestPath(&m_path, &position, 0.0f, &g_zeroVector, 0,
                                                 IsBirdPath, 0)) {
        return Advance(0.0f);
    }
    return false;
}

bool BirdPathFollower::Impl::AttachAtPosition(const Vector3 *position) {
    if (m_path.MoveToNearestPoint(position, &g_zeroVector, 0, 0.0f)) {
        return Advance(0.0f);
    }
    return false;
}

bool BirdPathFollower::Impl::Advance(float distance) {
    PathManager *pathManager = PathManager::Instance();
    Angle3 rot;
    bool finished = false;
    if (m_path.IsValid()) {
        finished = !pathManager->AdvanceAlongPath(&m_path, distance, PATH_DIRECTION_FORWARD,
                                                  &m_position, &rot, true);
        if (!finished && m_path.IsAtStart()) {
            finished = true;
        }
        GetForwardAndUp(&m_forward, &m_up, rot);
    }
    return finished;
}

void BirdPathFollower::Impl::GetPose(Vector3 *position, Vector3 *forward, Vector3 *up) const {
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

bool BirdPathFollower::Impl::IsAttached() const {
    return m_path.IsValid();
}

BirdPathFollower::BirdPathFollower() : m_impl(new Impl()) {}

BirdPathFollower::~BirdPathFollower() {}

bool BirdPathFollower::AttachNearest(const Vector3 &position) {
    return m_impl->AttachNearest(position);
}

bool BirdPathFollower::AttachAtPosition(const Vector3 *position) {
    return m_impl->AttachAtPosition(position);
}

bool BirdPathFollower::Advance(float distance) {
    return m_impl->Advance(distance);
}

void BirdPathFollower::GetPose(Vector3 *position, Vector3 *forward, Vector3 *up) const {
    m_impl->GetPose(position, forward, up);
}

bool BirdPathFollower::IsAttached() const {
    return m_impl->IsAttached();
}
