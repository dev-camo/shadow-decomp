/* CharaColliBody (class described in Game/CharaColliBody.h). File name inferred from the class.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/CharaColliBody.h"
#include "Game/DebugDisp.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionResultPool.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionDetail;
using SonicteamUSA::System::Collision::CollisionFilter;
using SonicteamUSA::System::Collision::CollisionFilterRecord;
using SonicteamUSA::System::Collision::CollisionHitInfo;

using namespace SonicteamUSA::System::CharaColli;
using namespace SonicteamUSA::System::Range;

CharaColliBody::CharaColliBody(const UnkRangeDesc_80037668 *desc, const Vector3 &position,
                               const Angle3 &rotation, RotateOrder order, u16 group, u16 id,
                               boost::weak_ptr<CharInfo> owner)
    : CharaColliBaseCharInfo(group, id, owner), m_position(position), m_rotation(rotation),
      m_rotateOrder(order) {
    m_range = fn_80037668(desc, position, rotation, ROTATE_ORDER_XYZ);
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
    UnkSlot8(0)->UnkSlot7(vector);
    UnkSlot31();
    field_0x29 = 1;
}

void CharaColliBody::UnkSlot29() {
    UnkSlot32();
    UnkSlot33();
}

void CharaColliBody::UnkSlot33() {
    if (field_0x28 != 0) {
        UnkSlot8(0)->UnkSlot18(&m_position, &m_rotation, m_rotateOrder);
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
        CollisionFilterRecord record = {0, range, this, range->flags, context};
        if (!filter(&record)) {
            return 0;
        }
    }

    if (DistanceSquaredToSegment(GetPosition(), segment, 0) > radius * radius) {
        return 0;
    }

    UnkSlot33();
    if (range->UnkSlot10(segment, info)) {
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
        CollisionFilterRecord record = {0, range, this, range->flags, context};
        if (!filter(&record)) {
            return 0;
        }
    }

    if (DistanceSquaredToSegment(GetPosition(), segment, 0) > radius * radius) {
        return 0;
    }

    UnkSlot33();
    if (range->UnkSlot11(segment, info)) {
        return UnkSlot8(0);
    }
    return 0;
}

RangeBase *CharaColliBody::UnkSlot24(const UnkSphere_80021C04 *sphere, CollisionHitInfo *info,
                                     CollisionFilter filter, std::intptr_t context) {
    UnkSlot32();
    RangeBase *range = UnkSlot8(0);
    float radius = field_0x8 + sphere->m_radius;

    if (filter != 0) {
        CollisionFilterRecord record = {0, range, this, range->flags, context};
        if (!filter(&record)) {
            return 0;
        }
    }

    if (DistanceSquared(*GetPosition(), sphere->m_center) > radius * radius) {
        return 0;
    }

    UnkSlot33();
    if (range->UnkSlot12(*sphere, info)) {
        return UnkSlot8(0);
    }
    return 0;
}

RangeBase *CharaColliBody::UnkSlot25(const UnkSphere_80021C04 *sphere, Vector3 *motion,
                                     CollisionHitInfo *info, CollisionFilter filter,
                                     std::intptr_t context) {
    UnkSlot32();
    RangeBase *range = UnkSlot8(0);
    float radius = field_0x8 + sphere->m_radius;

    if (filter != 0) {
        CollisionFilterRecord record = {0, range, this, range->flags, context};
        if (!filter(&record)) {
            return 0;
        }
    }

    /* radius already includes the sphere's radius, which is added a second time here (as in the
     * original). */
    Line path(sphere->m_center, sphere->m_center + *motion);
    if (DistanceSquaredToSegment(GetPosition(), &path, 0) >
        (radius + sphere->m_radius) * (radius + sphere->m_radius)) {
        return 0;
    }

    UnkSlot33();
    if (range->UnkSlot13(sphere, motion, info)) {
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

        int value = mine->field_0x14;
        int otherValue = theirs->field_0x14;

        if (value >= otherValue) {
            first = mine;
            second = theirs;
            wantHit = field_0x2C != 0 && value == 0;
            wantOtherHit = other->field_0x2C != 0 && otherValue == 0;
        } else {
            first = theirs;
            second = mine;
            wantHit = other->field_0x2C != 0 && otherValue == 0;
            wantOtherHit = field_0x2C != 0 && value == 0;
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
            if (first->UnkSlot17(second, infoOut, otherInfoOut)) {
                *range = ownRange;
                *otherRange = theirs;
                if (wantHit) {
                    if (mine->field_0x14 >= theirs->field_0x14) {
                        *detail = new CollisionDetail(theirs, info);
                    } else {
                        *otherDetail = new CollisionDetail(ownRange, info);
                    }
                }
                if (wantOtherHit) {
                    if (mine->field_0x14 >= theirs->field_0x14) {
                        *otherDetail = new CollisionDetail(ownRange, otherInfo);
                    } else {
                        *detail = new CollisionDetail(theirs, otherInfo);
                    }
                }
                return true;
            }
        } else if (first->UnkSlot16(second)) {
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
    if (field_0x8 != m_range->field_0x10) {
        DrawDebugSphere(*GetPosition(), g_defaultDebugColor, field_0x8);
    }
}

void CharaColliBody::UnkSlot31() {
    float rangeRadius = m_range->field_0x10;
    float length = m_range->UnkSlot1().Length();
    field_0x8 = length + rangeRadius;
}

void CharaColliBody::UnkSlot32() {}

void CharaColliBody::UnkSlot21(int arg0, u32 selector) {
    if (selector == m_range->field_0x20) {
        m_range->flags = arg0;
    }
}

void CharaColliBody::UnkSlot20(int arg0, int arg1) {
    m_range->flags = arg0;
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
    if (selector == m_range->field_0x20) {
        return m_range->flags;
    }
    return 0;
}

int CharaColliBody::UnkSlot10(int arg0) const {
    return m_range->flags;
}

RangeBase *CharaColliBody::UnkSlot9(u32 selector) const {
    if (selector == m_range->field_0x20) {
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
