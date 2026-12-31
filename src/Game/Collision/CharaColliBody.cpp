/* CharaColliBody (class described in CharaColliBody.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Collision/CharaColliBody.h"
#include "Game/Debug/DebugDisp.h"
#include "Game/Collision/CharaColliManager.h"
#include "Game/Collision/CollisionResultPool.h"

using Sonicteam::System::Geometry::Line;
using Sonicteam::System::Geometry::Sphere;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilter;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionHitInfo;
using SonicteamUSA::System::Range::RangeDesc;

using namespace SonicteamUSA::System::CharaColli;
using namespace SonicteamUSA::System::Range;

CharaColliBody::CharaColliBody(const RangeDesc *desc, const Vector3 &position,
                               const Angle3 &rotation, RotateOrder order, u16 group, u16 id,
                               boost::weak_ptr<CharInfo> owner)
    : CharaColliBaseCharInfo(group, id, owner), m_position(position), m_rotation(rotation),
      m_rotateOrder(order) {
    m_range = CreateRange(desc, position, rotation, ROTATE_ORDER_XYZ);
    UpdateTransform();
    UpdateBoundingRadius();
}

CharaColliBody::~CharaColliBody() {
    delete m_range;
}

void CharaColliBody::SetRangeOwner(boost::weak_ptr<CharaColliBase> owner) {
    m_range->SetOwner(owner);
}

void CharaColliBody::Scale(const Vector3 *scale) {
    GetRange(0)->Scale(scale);
    UpdateBoundingRadius();
    m_rangesChanged = true;
}

void CharaColliBody::UpdateTransform() {
    FollowOwner();
    UpdateRangeTransforms();
}

void CharaColliBody::UpdateRangeTransforms() {
    if (!m_transformChanged) {
        return;
    }

    GetRange(0)->SetTransform(&m_position, &m_rotation, m_rotateOrder);
    m_rangesChanged = true;
    m_transformChanged = false;
}

RangeBase *CharaColliBody::TestLine(const Line *segment, CollisionHitInfo *info,
                                    CollisionFilter filter, std::intptr_t context) {
    FollowOwner();
    RangeBase *range = GetRange(0);
    float radius = m_boundingRadius;

    if (filter) {
        CollisionFilterRecord record = {0, range, this, range->m_flags, context};
        if (!filter(&record)) {
            return 0;
        }
    }

    if (DistanceSquaredToSegment(GetPosition(), segment, 0) > radius * radius) {
        return 0;
    }

    UpdateRangeTransforms();
    if (range->TestLine(segment, info)) {
        return GetRange(0);
    }
    return 0;
}

RangeBase *CharaColliBody::TestVerticalLine(const Line *segment, CollisionHitInfo *info,
                                            CollisionFilter filter, std::intptr_t context) {
    FollowOwner();
    RangeBase *range = GetRange(0);
    float radius = m_boundingRadius;

    if (filter) {
        CollisionFilterRecord record = {0, range, this, range->m_flags, context};
        if (!filter(&record)) {
            return 0;
        }
    }

    if (DistanceSquaredToSegment(GetPosition(), segment, 0) > radius * radius) {
        return 0;
    }

    UpdateRangeTransforms();
    if (range->TestVerticalLine(segment, info)) {
        return GetRange(0);
    }
    return 0;
}

RangeBase *CharaColliBody::TestSphere(const Sphere *sphere, CollisionHitInfo *info,
                                      CollisionFilter filter, std::intptr_t context) {
    FollowOwner();
    RangeBase *range = GetRange(0);
    float radius = m_boundingRadius + sphere->radius;

    if (filter) {
        CollisionFilterRecord record = {0, range, this, range->m_flags, context};
        if (!filter(&record)) {
            return 0;
        }
    }

    if (DistanceSquared(*GetPosition(), sphere->center) > radius * radius) {
        return 0;
    }

    UpdateRangeTransforms();
    if (range->TestSphere(*sphere, info)) {
        return GetRange(0);
    }
    return 0;
}

RangeBase *CharaColliBody::SweepSphere(const Sphere *sphere, Vector3 *motion,
                                       CollisionHitInfo *info, CollisionFilter filter,
                                       std::intptr_t context) {
    FollowOwner();
    RangeBase *range = GetRange(0);
    float radius = m_boundingRadius + sphere->radius;

    if (filter) {
        CollisionFilterRecord record = {0, range, this, range->m_flags, context};
        if (!filter(&record)) {
            return 0;
        }
    }

    /* radius already includes the sphere's radius, which is added a second time here (as in the
     * original). */
    Line path(sphere->center, sphere->center + *motion);
    if (DistanceSquaredToSegment(GetPosition(), &path, 0) >
        (radius + sphere->radius) * (radius + sphere->radius)) {
        return 0;
    }

    UpdateRangeTransforms();
    if (range->SweepSphere(sphere, motion, info)) {
        return GetRange(0);
    }
    return 0;
}

bool CharaColliBody::DetectIntersection(CharaColliBase *other, RangeBase **range,
                                        RangeBase **otherRange, CollisionDetail **detail,
                                        CollisionDetail **otherDetail) {
    /* GetRange returns m_range in this class; the original reads both. */
    RangeBase *mine = GetRange(0);
    RangeBase *ownRange = m_range;

    for (int i = 0; i < other->GetRangeCount(); i++) {
        RangeBase *theirs = other->GetRange(i);
        RangeBase *first;
        RangeBase *second;
        bool wantHit;
        bool wantOtherHit;

        int type = mine->m_type;
        int otherType = theirs->m_type;

        if (type >= otherType) {
            first = mine;
            second = theirs;
            wantHit = m_wantsHitInfo && type == RANGE_SPHERE;
            wantOtherHit = other->m_wantsHitInfo && otherType == RANGE_SPHERE;
        } else {
            first = theirs;
            second = mine;
            wantHit = other->m_wantsHitInfo && otherType == RANGE_SPHERE;
            wantOtherHit = m_wantsHitInfo && type == RANGE_SPHERE;
        }

        if (wantHit || wantOtherHit) {
            CollisionHitInfo info;
            CollisionHitInfo otherInfo;

            CollisionHitInfo *infoOut = 0;
            CollisionHitInfo *otherInfoOut = 0;
            if (wantHit) {
                infoOut = &info;
            }
            if (wantOtherHit) {
                otherInfoOut = &otherInfo;
            }
            if (first->DetectIntersectionByMyMethods(second, infoOut, otherInfoOut)) {
                *range = ownRange;
                *otherRange = theirs;
                if (wantHit) {
                    if (mine->m_type >= theirs->m_type) {
                        *detail = new CollisionDetail(theirs, info);
                    } else {
                        *otherDetail = new CollisionDetail(ownRange, info);
                    }
                }
                if (wantOtherHit) {
                    if (mine->m_type >= theirs->m_type) {
                        *otherDetail = new CollisionDetail(ownRange, otherInfo);
                    } else {
                        *detail = new CollisionDetail(theirs, otherInfo);
                    }
                }
                return true;
            }
        } else if (first->DetectIntersectionByMyMethods(second)) {
            *range = ownRange;
            *otherRange = theirs;
            if (detail) {
                *detail = 0;
            }
            if (otherDetail) {
                *otherDetail = 0;
            }
            return true;
        }
    }
    return false;
}

void CharaColliBody::SetDebugColor(const ColorARGB &) {
    /* Matching workaround: GetRange is called on its own and its result is unused (USA (GUPE8P)
     * 0x800C0A3C), as CharaColliGeneral's SetDebugColor reads each of its ranges and uses none; the
     * source form behind the call is unknown. Revisit with CharaColliGeneral's SetDebugColor. */
    GetRange(0);
}

void CharaColliBody::DrawDebug() {
    UpdateTransform();
    GetRange(0)->DrawDebug();
}

void CharaColliBody::UnkSlot27() {
    UpdateTransform();
    GetRange(0)->UnkSlot15();
    if (m_boundingRadius != m_range->m_boundingRadius) {
        DrawDebugSphere(*GetPosition(), m_boundingRadius, g_defaultDebugColor);
    }
}

void CharaColliBody::UpdateBoundingRadius() {
    float rangeRadius = m_range->m_boundingRadius;
    float length = m_range->GetCenter().Length();
    m_boundingRadius = length + rangeRadius;
}

void CharaColliBody::FollowOwner() {}

void CharaColliBody::SetRangeFlagsById(int flags, u32 selector) {
    if (selector == m_range->m_id) {
        m_range->m_flags = flags;
    }
}

void CharaColliBody::SetRangeFlags(int flags, int index) {
    m_range->m_flags = flags;
}

void CharaColliBody::SetRotation(const Angle3 &rotation) {
    m_rotation = rotation;
    m_transformChanged = true;
}

void CharaColliBody::SetPosition(const Vector3 &position) {
    m_position = position;
    m_transformChanged = true;
}

int CharaColliBody::GetRangeFlagsById(u32 selector) const {
    if (selector == m_range->m_id) {
        return m_range->m_flags;
    }
    return 0;
}

int CharaColliBody::GetRangeFlags(int index) const {
    return m_range->m_flags;
}

RangeBase *CharaColliBody::GetRangeById(u32 selector) const {
    if (selector == m_range->m_id) {
        return m_range;
    }
    return 0;
}

RangeBase *CharaColliBody::GetRange(int index) const {
    return m_range;
}

RotateOrder CharaColliBody::GetRotateOrder() {
    return m_rotateOrder;
}

const Angle3 *CharaColliBody::GetRotation() {
    return &m_rotation;
}

const Vector3 *CharaColliBody::GetPosition() {
    return &m_position;
}

u16 CharaColliBody::GetRangeCount() {
    return 1;
}
