/* The path follower that Vehicle::AirSaucer keeps at 0xA0 (UnkObject_803345C4; placeholder class
 * and file name, no RTTI record). It has the shape of UnkPathFollower_801B42E0 (fn_801B42E0.cpp),
 * and its method and member names are inferred from that class. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first). */
#include "Game/AirSaucer.h"
#include "Game/PathCtrl.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/scoped_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

/* The 0x80-byte object that UnkObject_803345C4 owns (USA (GUPE8P) constructor 0x803348C8). */
class UnkObject_803345C4::Impl {
  public:
    Impl();

    bool AttachNearest(const Fn8040Vector3 *position, const Fn8040Vector3 *direction);
    bool Advance(float distance);
    void GetPose(Fn8040Vector3 *position, Fn8040Vector3 *forward, Fn8040Vector3 *up);
    /* Recomputes m_forward and m_up from the path's rotation angles (order Y, X, Z). */
    void UpdateBasis(const UnkRotation3 &rot);

    /* 0x00 */ Fn8040Vector3 m_position;
    /* 0x0C */ Fn8040Vector3 m_forward;
    /* 0x18 */ Fn8040Vector3 m_up;
    /* 0x24 */ SonicteamUSA::System::PathCtrl m_path;
    /* The direction that fn_8001CDA0 reports when attaching; passed to fn_8001C91C as its
     * reversed argument, and 1 turns the forward vector from -Z to +Z. */
    /* 0x7C */ int m_reversed;
};
CHECK_SIZEOF(UnkObject_803345C4::Impl, 0x80);

/* Filter callback for fn_8001CDA0 (requires a non-null record). */
static bool fn_803348FC(const UnkPathFilterRecord_8001CDA0 *record) {
    return (record->field_0x0 & 0x00080200) != 0;
}

UnkObject_803345C4::Impl::Impl() {}

bool UnkObject_803345C4::Impl::AttachNearest(const Fn8040Vector3 *position,
                                             const Fn8040Vector3 *direction) {
    if (UnkPathManager_8001B494::Instance()->fn_8001CDA0(&m_path, 0.0f, position, direction,
                                                         &m_reversed, fn_803348FC, 0)) {
        return Advance(0.0f);
    }
    return false;
}

bool UnkObject_803345C4::Impl::Advance(float distance) {
    bool onPath = false;
    if (fn_800ABDCC(&m_path)) {
        UnkPathManager_8001B494 *pathManager = UnkPathManager_8001B494::Instance();
        UnkRotation3 rot;
        rot.x = 0.0f;
        rot.y = 0.0f;
        rot.z = 0.0f;
        onPath = !pathManager->fn_8001C91C(&m_path, m_reversed, &m_position, distance, &rot, 1);
        UpdateBasis(rot);
    }
    return onPath;
}

void UnkObject_803345C4::Impl::GetPose(Fn8040Vector3 *position, Fn8040Vector3 *forward,
                                       Fn8040Vector3 *up) {
    if (fn_800ABDCC(&m_path)) {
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

void UnkObject_803345C4::Impl::UpdateBasis(const UnkRotation3 &rot) {
    m_up = Fn8040Vector3(0.0f, 1.0f, 0.0f);
    m_up = fn_8040D0AC(m_up, rot.y);
    m_up = fn_8040D118(m_up, rot.x);
    m_up = fn_8040D044(m_up, rot.z);

    m_forward = Fn8040Vector3(0.0f, 0.0f, m_reversed == 1 ? 1.0f : -1.0f);
    m_forward = fn_8040D0AC(m_forward, rot.y);
    m_forward = fn_8040D118(m_forward, rot.x);
    m_forward = fn_8040D044(m_forward, rot.z);
}

UnkObject_803345C4::UnkObject_803345C4() : m_impl(new Impl()) {}

UnkObject_803345C4::~UnkObject_803345C4() {}

bool UnkObject_803345C4::AttachNearest(const Fn8040Vector3 *position,
                                       const Fn8040Vector3 *direction) {
    return m_impl->AttachNearest(position, direction);
}

bool UnkObject_803345C4::Advance(float distance) {
    return m_impl->Advance(distance);
}

void UnkObject_803345C4::GetPose(Fn8040Vector3 *position, Fn8040Vector3 *forward,
                                 Fn8040Vector3 *up) const {
    m_impl->GetPose(position, forward, up);
}
