/* The path follower that Vehicle::AirSaucer keeps at 0xA0 (AirSaucerPathFollower; file, class and
 * filter names inferred, no RTTI record). It has the shape of BirdPathFollower, and its method and
 * member names are inferred from that class. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Vehicle/AirSaucerPathFollower.h"
#include "Game/Path/PathCtrl.h"
#include "Game/Math/Geometry.h"
#include "boost/scoped_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The 0x80-byte object that AirSaucerPathFollower owns (USA (GUPE8P) constructor 0x803348C8). */
class AirSaucerPathFollower::Impl {
  public:
    Impl();

    bool AttachNearest(const Vector3 *position, const Vector3 *direction);
    bool Advance(float distance);
    void GetPose(Vector3 *position, Vector3 *forward, Vector3 *up);
    /* Recomputes m_forward and m_up from the path's rotation angles (order Y, X, Z). */
    void UpdateBasis(const Angle3 &rot);

    /* 0x00 */ Vector3 m_position;
    /* 0x0C */ Vector3 m_forward;
    /* 0x18 */ Vector3 m_up;
    /* 0x24 */ SonicteamUSA::System::PathCtrl m_path;
    /* The direction that FindNearestPath reports when attaching; AdvanceAlongPath gets it, and the
     * backward one turns the forward vector from -Z to +Z. */
    /* 0x7C */ PathDirection m_direction;
};
CHECK_SIZEOF_GC(AirSaucerPathFollower::Impl, 0x80);
CHECK_SIZEOF_PS2(AirSaucerPathFollower::Impl, 0x90);

/* The path filter of the Air Saucer: it slides along rails (name inferred). */
static bool IsAirSaucerPath(const PathFilterRecord *record) {
    return (record->flags & (PATH_FLAG_GRIND | PATH_FLAG_GRIND_DAMAGE)) != 0;
}

AirSaucerPathFollower::Impl::Impl() {}

bool AirSaucerPathFollower::Impl::AttachNearest(const Vector3 *position, const Vector3 *direction) {
    if (PathManager::Instance()->FindNearestPath(&m_path, position, 0.0f, direction, &m_direction,
                                                 IsAirSaucerPath, 0)) {
        return Advance(0.0f);
    }
    return false;
}

bool AirSaucerPathFollower::Impl::Advance(float distance) {
    bool onPath = false;
    if (m_path.IsValid()) {
        PathManager *pathManager = PathManager::Instance();
        Angle3 rot;
        onPath =
            !pathManager->AdvanceAlongPath(&m_path, distance, m_direction, &m_position, &rot, true);
        UpdateBasis(rot);
    }
    return onPath;
}

void AirSaucerPathFollower::Impl::GetPose(Vector3 *position, Vector3 *forward, Vector3 *up) {
    if (m_path.IsValid()) {
        if (position) {
            *position = m_position;
        }
        if (up) {
            *up = m_up;
        }
        if (forward) {
            *forward = m_forward;
        }
    }
}

void AirSaucerPathFollower::Impl::UpdateBasis(const Angle3 &rot) {
    m_up = Vector3(0.0f, 1.0f, 0.0f);
    m_up = RotateY(m_up, rot.y);
    m_up = RotateX(m_up, rot.x);
    m_up = RotateZ(m_up, rot.z);

    m_forward = Vector3(0.0f, 0.0f, m_direction == PATH_DIRECTION_BACKWARD ? 1.0f : -1.0f);
    m_forward = RotateY(m_forward, rot.y);
    m_forward = RotateX(m_forward, rot.x);
    m_forward = RotateZ(m_forward, rot.z);
}

AirSaucerPathFollower::AirSaucerPathFollower() : m_impl(new Impl()) {}

AirSaucerPathFollower::~AirSaucerPathFollower() {}

bool AirSaucerPathFollower::AttachNearest(const Vector3 *position, const Vector3 *direction) {
    return m_impl->AttachNearest(position, direction);
}

bool AirSaucerPathFollower::Advance(float distance) {
    return m_impl->Advance(distance);
}

void AirSaucerPathFollower::GetPose(Vector3 *position, Vector3 *forward, Vector3 *up) const {
    m_impl->GetPose(position, forward, up);
}
