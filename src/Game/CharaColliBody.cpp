/* CharaColliBody (class described in Game/CharaColliBody.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/CharaColliBody.h"
#include "Game/DebugDisp.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionResultPool.h"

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
    UnkSlot29();
    UnkSlot31();
}

CharaColliBody::~CharaColliBody() {
    delete m_range;
}

void CharaColliBody::UnkSlot19(boost::weak_ptr<CharaColliBase> owner) {
    m_range->SetOwner(owner);
}

void CharaColliBody::UnkSlot15(const Vector3 *vector) {
    UnkSlot8(0)->Scale(vector);
    UnkSlot31();
    field_0x29 = 1;
}

void CharaColliBody::UnkSlot29() {
    UnkSlot32();
    UnkSlot33();
}

void CharaColliBody::UnkSlot33() {
    if (field_0x28 != 0) {
        UnkSlot8(0)->SetTransform(&m_position, &m_rotation, m_rotateOrder);
        field_0x29 = 1;
        field_0x28 = 0;
    }
}

RangeBase *CharaColliBody::UnkSlot22(const Line *segment, CollisionHitInfo *info,
                                     CollisionFilter filter, std::intptr_t context) {
    UnkSlot32();
    RangeBase *range = UnkSlot8(0);
    float radius = field_0x8;

    if (filter != 0) {
        CollisionFilterRecord record = {0, range, this, range->m_flags, context};
        if (!filter(&record)) {
            return 0;
        }
    }

    if (DistanceSquaredToSegment(GetPosition(), segment, 0) > radius * radius) {
        return 0;
    }

    UnkSlot33();
    if (range->TestLine(segment, info)) {
        return UnkSlot8(0);
    }
    return 0;
}

RangeBase *CharaColliBody::UnkSlot23(const Line *segment, CollisionHitInfo *info,
                                     CollisionFilter filter, std::intptr_t context) {
    UnkSlot32();
    RangeBase *range = UnkSlot8(0);
    float radius = field_0x8;

    if (filter != 0) {
        CollisionFilterRecord record = {0, range, this, range->m_flags, context};
        if (!filter(&record)) {
            return 0;
        }
    }

    if (DistanceSquaredToSegment(GetPosition(), segment, 0) > radius * radius) {
        return 0;
    }

    UnkSlot33();
    if (range->TestVerticalLine(segment, info)) {
        return UnkSlot8(0);
    }
    return 0;
}

RangeBase *CharaColliBody::UnkSlot24(const Sphere *sphere, CollisionHitInfo *info,
                                     CollisionFilter filter, std::intptr_t context) {
    UnkSlot32();
    RangeBase *range = UnkSlot8(0);
    float radius = field_0x8 + sphere->radius;

    if (filter != 0) {
        CollisionFilterRecord record = {0, range, this, range->m_flags, context};
        if (!filter(&record)) {
            return 0;
        }
    }

    if (DistanceSquared(*GetPosition(), sphere->center) > radius * radius) {
        return 0;
    }

    UnkSlot33();
    if (range->TestSphere(*sphere, info)) {
        return UnkSlot8(0);
    }
    return 0;
}

RangeBase *CharaColliBody::UnkSlot25(const Sphere *sphere, Vector3 *motion, CollisionHitInfo *info,
                                     CollisionFilter filter, std::intptr_t context) {
    UnkSlot32();
    RangeBase *range = UnkSlot8(0);
    float radius = field_0x8 + sphere->radius;

    if (filter != 0) {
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

    UnkSlot33();
    if (range->SweepSphere(sphere, motion, info)) {
        return UnkSlot8(0);
    }
    return 0;
}

bool CharaColliBody::UnkSlot30(CharaColliBase *other, RangeBase **range, RangeBase **otherRange,
                               CollisionDetail **detail, CollisionDetail **otherDetail) {
    /* Slot 8 returns m_range in this class; the original reads both. */
    RangeBase *mine = UnkSlot8(0);
    RangeBase *ownRange = m_range;

    for (int i = 0; i < other->UnkSlot0(); i++) {
        RangeBase *theirs = other->UnkSlot8(i);
        RangeBase *first;
        RangeBase *second;
        bool wantHit;
        bool wantOtherHit;

        int type = mine->m_type;
        int otherType = theirs->m_type;

        if (type >= otherType) {
            first = mine;
            second = theirs;
            wantHit = field_0x2C != 0 && type == RANGE_SPHERE;
            wantOtherHit = other->field_0x2C != 0 && otherType == RANGE_SPHERE;
        } else {
            first = theirs;
            second = mine;
            wantHit = other->field_0x2C != 0 && otherType == RANGE_SPHERE;
            wantOtherHit = field_0x2C != 0 && type == RANGE_SPHERE;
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
            if (detail != 0) {
                *detail = 0;
            }
            if (otherDetail != 0) {
                *otherDetail = 0;
            }
            return true;
        }
    }
    return false;
}

void CharaColliBody::UnkSlot18(const ColorARGB &) {
    /* Matching workaround: slot 8 is called on its own and its result is unused (USA (GUPE8P)
     * 0x800C0A3C), as CharaColliGeneral's UnkSlot18 reads each of its ranges and uses none; the
     * source form behind the call is unknown. Revisit with CharaColliGeneral's UnkSlot18. */
    UnkSlot8(0);
}

void CharaColliBody::DrawDebug() {
    UnkSlot29();
    UnkSlot8(0)->DrawDebug();
}

void CharaColliBody::UnkSlot27() {
    UnkSlot29();
    UnkSlot8(0)->UnkSlot15();
    if (field_0x8 != m_range->m_boundingRadius) {
        DrawDebugSphere(*GetPosition(), g_defaultDebugColor, field_0x8);
    }
}

void CharaColliBody::UnkSlot31() {
    float rangeRadius = m_range->m_boundingRadius;
    float length = m_range->GetCenter().Length();
    field_0x8 = length + rangeRadius;
}

void CharaColliBody::UnkSlot32() {}

void CharaColliBody::UnkSlot21(int arg0, u32 selector) {
    if (selector == m_range->m_id) {
        m_range->m_flags = arg0;
    }
}

void CharaColliBody::UnkSlot20(int arg0, int arg1) {
    m_range->m_flags = arg0;
}

void CharaColliBody::SetRotation(const Angle3 &rotation) {
    m_rotation = rotation;
    field_0x28 = 1;
}

void CharaColliBody::SetPosition(const Vector3 &position) {
    m_position = position;
    field_0x28 = 1;
}

int CharaColliBody::UnkSlot11(u32 selector) const {
    if (selector == m_range->m_id) {
        return m_range->m_flags;
    }
    return 0;
}

int CharaColliBody::UnkSlot10(int arg0) const {
    return m_range->m_flags;
}

RangeBase *CharaColliBody::UnkSlot9(u32 selector) const {
    if (selector == m_range->m_id) {
        return m_range;
    }
    return 0;
}

RangeBase *CharaColliBody::UnkSlot8(int index) const {
    return m_range;
}

RotateOrder CharaColliBody::GetRotateOrder() {
    return m_rotateOrder;
}

const Angle3 *CharaColliBody::UnkSlot4() {
    return &m_rotation;
}

const Vector3 *CharaColliBody::GetPosition() {
    return &m_position;
}

u16 CharaColliBody::UnkSlot0() {
    return 1;
}
