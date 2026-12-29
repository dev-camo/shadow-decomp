/* CharaColliGeneral (class described in Game/CharaColliGeneral.h). File name inferred from the
 * class. Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/CharaColliGeneral.h"
#include "Game/DebugDisp.h"
#include "Game/UnkRangeDesc_80037668.h"
#include "Game/CharaColliManager.h"
#include "Game/CollisionResultPool.h"

using Sonicteam::System::Geometry::Line;
using SonicteamUSA::System::Collision::CollisionFilter;
using SonicteamUSA::System::Collision::CollisionFilterRecord;

using namespace SonicteamUSA::System::CharaColli;
using namespace SonicteamUSA::System::Range;

CharaColliGeneral::CharaColliGeneral(const UnkRangeDesc_80037668 *descs, const Vector3 &position,
                                     const Angle3 &rotation, RotateOrder order, u16 group, u16 id,
                                     boost::weak_ptr<CharInfo> owner)
    : CharaColliBaseCharInfo(group, id, owner), m_position(position), m_rotation(rotation),
      m_rotateOrder(order), m_rangeCount(0) {
    /* descs must end with an entry whose shape.data is null, and must not start with it:
     * UnkSlot31 below reads the first range. fn_80037668 returns null for an unknown shape kind;
     * that null would be stored and counted like a range, and UnkSlot31, called at the end of this
     * constructor, reads every range unchecked. */
    for (; descs->shape.data != 0; descs++) {
        m_ranges.push_back(fn_80037668(descs, position, rotation, order));
        m_rangeCount++;
    }
    UnkSlot29();
    UnkSlot31();
}

CharaColliGeneral::~CharaColliGeneral() {
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        delete *it;
    }
}

void CharaColliGeneral::UnkSlot19(boost::weak_ptr<CharaColliBase> owner) {
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        (*it)->SetOwner(owner);
    }
}

void CharaColliGeneral::UnkSlot20(int arg0, int arg1) {
    std::list<RangeBase *>::iterator it;
    if (arg1 == -1) {
        for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
            (*it)->flags = arg0;
        }
    } else {
        RangeBase *range = UnkSlot8(arg1);
        if (range != 0) {
            range->flags = arg0;
        }
    }
}

void CharaColliGeneral::UnkSlot21(int arg0, u32 selector) {
    RangeBase *range = UnkSlot9(selector);
    if (range != 0) {
        range->flags = arg0;
    }
}

/* In UnkSlot1 and UnkSlot2, the selector test on the range always holds: this class's UnkSlot9
 * only returns a range whose field_0x20 equals selector. */
void CharaColliGeneral::UnkSlot1(u32 selector) {
    if (selector == -1) {
        if (field_0x2A == 0) {
            field_0x2B = 0;
            field_0x2A = 1;
            field_0x28 = 1;
        }
    } else {
        RangeBase *range = UnkSlot9(selector);
        if (range != 0 && selector == range->field_0x20 && range->field_0x19 == 0) {
            field_0x2B = 0;
            range->field_0x19 = 1;
            UnkSlot31();
        }
    }
}

void CharaColliGeneral::UnkSlot2(u32 selector) {
    if (selector == -1) {
        field_0x2B = field_0x2A;
        field_0x2A = 0;
    } else {
        RangeBase *range = UnkSlot9(selector);
        if (range != 0 && selector == range->field_0x20 && range->field_0x19 != 0) {
            field_0x2B = 0;
            range->field_0x19 = 0;
            UnkSlot31();
        }
    }
}

void CharaColliGeneral::UnkSlot15(const Vector3 *vector) {
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        (*it)->UnkSlot7(vector);
    }
    UnkSlot31();
    field_0x29 = 1;
}

void CharaColliGeneral::UnkSlot29() {
    UnkSlot32();
    UnkSlot33();
}

void CharaColliGeneral::UnkSlot33() {
    if (field_0x28 != 0) {
        std::list<RangeBase *>::iterator it;
        for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
            (*it)->UnkSlot18(&m_position, &m_rotation, m_rotateOrder);
        }
        field_0x29 = 1;
        field_0x28 = 0;
    }
}

RangeBase *CharaColliGeneral::UnkSlot22(const Line *segment, UnkProbeHitPart_8001E9E8 *info,
                                        CollisionFilter filter, std::intptr_t context) {
    UnkSlot32();
    if (DistanceSquaredToSegment(GetPosition(), segment, 0) > field_0x8 * field_0x8) {
        return 0;
    }

    UnkSlot33();
    /* Without a hit record, the first range that the filter accepts and that reports a hit is
     * returned. With one, every range is tested and the nearest hit wins: each test that hits
     * writes into info, nearest keeps the hit with the smallest field_0xC (a later equal one
     * replaces it) and hitRange its range, and info gets nearest back at the end when a farther hit
     * overwrote it. UnkSlot23, UnkSlot24 and UnkSlot25 do the same with their own tests. */
    if (info == 0) {
        std::list<RangeBase *>::iterator it;
        for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
            RangeBase *range = *it;
            if (filter != 0) {
                CollisionFilterRecord record = {0, range, this, range->flags, context};
                if (!filter(&record)) {
                    continue;
                }
            }
            if (range->UnkSlot10(segment, info)) {
                return range;
            }
        }
        return 0;
    }

    bool restore = false;
    RangeBase *hitRange = 0;
    UnkProbeHitPart_8001E9E8 nearest;
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        RangeBase *range = *it;
        if (filter != 0) {
            CollisionFilterRecord record = {0, range, this, range->flags, context};
            if (!filter(&record)) {
                continue;
            }
        }
        if (range->UnkSlot10(segment, info)) {
            if (hitRange != 0 && info->m_distance > nearest.m_distance) {
                restore = true;
            }
            if (hitRange == 0 || info->m_distance <= nearest.m_distance) {
                hitRange = range;
                nearest = *info;
            }
        }
    }
    if (restore) {
        *info = nearest;
    }
    return hitRange;
}

RangeBase *CharaColliGeneral::UnkSlot23(const Line *segment, UnkProbeHitPart_8001E9E8 *info,
                                        CollisionFilter filter, std::intptr_t context) {
    UnkSlot32();
    if (DistanceSquaredToSegment(GetPosition(), segment, 0) > field_0x8 * field_0x8) {
        return 0;
    }

    UnkSlot33();
    if (info == 0) {
        std::list<RangeBase *>::iterator it;
        for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
            RangeBase *range = *it;
            if (filter != 0) {
                CollisionFilterRecord record = {0, range, this, range->flags, context};
                if (!filter(&record)) {
                    continue;
                }
            }
            if (range->UnkSlot11(segment, info)) {
                return range;
            }
        }
        return 0;
    }

    bool restore = false;
    RangeBase *hitRange = 0;
    UnkProbeHitPart_8001E9E8 nearest;
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        RangeBase *range = *it;
        if (filter != 0) {
            CollisionFilterRecord record = {0, range, this, range->flags, context};
            if (!filter(&record)) {
                continue;
            }
        }
        if (range->UnkSlot11(segment, info)) {
            if (hitRange != 0 && info->m_distance > nearest.m_distance) {
                restore = true;
            }
            if (hitRange == 0 || info->m_distance <= nearest.m_distance) {
                hitRange = range;
                nearest = *info;
            }
        }
    }
    if (restore) {
        *info = nearest;
    }
    return hitRange;
}

RangeBase *CharaColliGeneral::UnkSlot24(const UnkSphere_80021C04 *sphere,
                                        UnkProbeHitPart_8001E9E8 *info, CollisionFilter filter,
                                        std::intptr_t context) {
    UnkSlot32();
    float radius = field_0x8 + sphere->m_radius;
    if (DistanceSquared(*GetPosition(), sphere->m_center) > radius * radius) {
        return 0;
    }

    UnkSlot33();
    if (info == 0) {
        std::list<RangeBase *>::iterator it;
        for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
            RangeBase *range = *it;
            if (filter != 0) {
                CollisionFilterRecord record = {0, range, this, range->flags, context};
                if (!filter(&record)) {
                    continue;
                }
            }
            if (range->UnkSlot12(*sphere, info)) {
                return range;
            }
        }
        return 0;
    }

    bool restore = false;
    RangeBase *hitRange = 0;
    UnkProbeHitPart_8001E9E8 nearest;
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        RangeBase *range = *it;
        if (filter != 0) {
            CollisionFilterRecord record = {0, range, this, range->flags, context};
            if (!filter(&record)) {
                continue;
            }
        }
        if (range->UnkSlot12(*sphere, info)) {
            if (hitRange != 0 && info->m_distance > nearest.m_distance) {
                restore = true;
            }
            if (hitRange == 0 || info->m_distance <= nearest.m_distance) {
                hitRange = range;
                nearest = *info;
            }
        }
    }
    if (restore) {
        *info = nearest;
    }
    return hitRange;
}

RangeBase *CharaColliGeneral::UnkSlot25(const UnkSphere_80021C04 *sphere, Vector3 *motion,
                                        UnkProbeHitPart_8001E9E8 *info, CollisionFilter filter,
                                        std::intptr_t context) {
    UnkSlot32();
    float radius = field_0x8 + sphere->m_radius;

    /* radius already includes the sphere's radius, which is added a second time here (as in
     * CharaColliBody). */
    Line path(sphere->m_center, sphere->m_center + *motion);
    if (DistanceSquaredToSegment(GetPosition(), &path, 0) >
        (radius + sphere->m_radius) * (radius + sphere->m_radius)) {
        return 0;
    }

    UnkSlot33();
    if (info == 0) {
        std::list<RangeBase *>::iterator it;
        for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
            RangeBase *range = *it;
            if (filter != 0) {
                CollisionFilterRecord record = {0, range, this, range->flags, context};
                if (!filter(&record)) {
                    continue;
                }
            }
            if (range->UnkSlot13(sphere, motion, info)) {
                return range;
            }
        }
        return 0;
    }

    bool restore = false;
    RangeBase *hitRange = 0;
    UnkProbeHitPart_8001E9E8 nearest;
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        RangeBase *range = *it;
        if (filter != 0) {
            CollisionFilterRecord record = {0, range, this, range->flags, context};
            if (!filter(&record)) {
                continue;
            }
        }
        if (range->UnkSlot13(sphere, motion, info)) {
            if (hitRange != 0 && info->m_distance > nearest.m_distance) {
                restore = true;
            }
            if (hitRange == 0 || info->m_distance <= nearest.m_distance) {
                hitRange = range;
                nearest = *info;
            }
        }
    }
    if (restore) {
        *info = nearest;
    }
    return hitRange;
}

/* The contract is CharaColliBase's (see UnkSlot30 there). Both sides are walked by index through
 * slot 8, from 0 to their slot 0 count; ranges whose byte at 0x19 is 0 are skipped, and every
 * range is read unchecked, so neither list may hold a null range. */
bool CharaColliGeneral::UnkSlot30(CharaColliBase *other, RangeBase **range, RangeBase **otherRange,
                                  UnkProbeHit_8001E9BC **hit, UnkProbeHit_8001E9BC **otherHit) {
    for (int i = 0; i < UnkSlot0(); i++) {
        RangeBase *mine = UnkSlot8(i);
        if (mine->field_0x19 == 0) {
            continue;
        }

        for (int j = 0; j < other->UnkSlot0(); j++) {
            RangeBase *theirs = other->UnkSlot8(j);
            if (theirs->field_0x19 == 0) {
                continue;
            }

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
                UnkProbeHitPart_8001E9E8 info;
                UnkProbeHitPart_8001E9E8 otherInfo;

                UnkProbeHitPart_8001E9E8 *infoOut = 0;
                UnkProbeHitPart_8001E9E8 *otherInfoOut = 0;
                if (wantHit) {
                    infoOut = &info;
                }
                if (wantOtherHit) {
                    otherInfoOut = &otherInfo;
                }
                if (first->UnkSlot17(second, infoOut, otherInfoOut)) {
                    *range = mine;
                    *otherRange = theirs;
                    if (wantHit) {
                        if (mine->field_0x14 >= theirs->field_0x14) {
                            *hit = new UnkProbeHit_8001E9BC(theirs, info);
                        } else {
                            *otherHit = new UnkProbeHit_8001E9BC(mine, info);
                        }
                    }
                    if (wantOtherHit) {
                        if (mine->field_0x14 >= theirs->field_0x14) {
                            *otherHit = new UnkProbeHit_8001E9BC(mine, otherInfo);
                        } else {
                            *hit = new UnkProbeHit_8001E9BC(theirs, otherInfo);
                        }
                    }
                    return true;
                }
            } else if (first->UnkSlot16(second)) {
                *range = mine;
                *otherRange = theirs;
                if (hit != 0) {
                    *hit = 0;
                }
                if (otherHit != 0) {
                    *otherHit = 0;
                }
                return true;
            }
        }
    }
    return false;
}

RangeBase *CharaColliGeneral::UnkSlot8(int index) const {
    std::list<RangeBase *>::const_iterator it;
    /* Unsigned: the original compares the count with index as unsigned words (cmplw, USA
     * (GUPE8P) 0x800C20F4; UnkSlot10's at 0x800C1FA8). The bytes do not show whether the counter
     * or the index was unsigned; the index keeps CharaColliBase's int. A negative index matches
     * no range. */
    u32 i = 0;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        if (i == index) {
            return *it;
        }
        i++;
    }
    return 0;
}

RangeBase *CharaColliGeneral::UnkSlot9(u32 selector) const {
    std::list<RangeBase *>::const_iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        if (selector == (*it)->field_0x20) {
            return *it;
        }
    }
    return 0;
}

int CharaColliGeneral::UnkSlot10(int arg0) const {
    std::list<RangeBase *>::const_iterator it;
    u32 i = 0;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        if (i == arg0) {
            return (*it)->flags;
        }
        i++;
    }
    return 0;
}

int CharaColliGeneral::UnkSlot11(u32 selector) const {
    std::list<RangeBase *>::const_iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        if (selector == (*it)->field_0x20) {
            return (*it)->flags;
        }
    }
    return 0;
}

void CharaColliGeneral::UnkSlot18(const ColorARGB &) {
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        /* Matching workaround: the original calls the iterator's dereference operator for each
         * range and discards the result (USA (GUPE8P) 0x800C1CF0: the operator returns the node
         * address + 8, and the pointer stored there is never loaded); it uses neither the range
         * nor color, as CharaColliBody's UnkSlot18 calls slot 8 and ignores the result. The
         * source form behind the call, probably a call of an inline function that is empty in
         * this build, is unknown. Revisit when that function is found. */
        (void)*it;
    }
}

void CharaColliGeneral::DrawDebug() {
    UnkSlot29();
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        (*it)->DrawDebug();
    }
}

void CharaColliGeneral::UnkSlot27() {
    UnkSlot29();
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++) {
        (*it)->UnkSlot15();
    }
    DrawDebugSphere(*GetPosition(), g_defaultDebugColor, field_0x8);
}

/* Sets field_0x8 to the largest extent of the ranges: the length of a range's slot 1 vector plus
 * its float at 0x10. The first range always counts, whether or not its byte at 0x19 is set, and
 * the loop visits it again. The list must not be empty (the first range is read unchecked). */
void CharaColliGeneral::UnkSlot31() {
    std::list<RangeBase *>::iterator it = m_ranges.begin();
    RangeBase *range = *it;
    float rangeRadius = range->field_0x10;
    float length = range->UnkSlot1().Length();
    float radius = length + rangeRadius;
    for (; it != m_ranges.end(); it++) {
        range = *it;
        if (range->field_0x19 != 0) {
            rangeRadius = range->field_0x10;
            length = range->UnkSlot1().Length();
            if (radius < length + rangeRadius) {
                radius = length + rangeRadius;
            }
        }
    }
    field_0x8 = radius;
}

void CharaColliGeneral::UnkSlot32() {}

void CharaColliGeneral::SetRotation(const Angle3 &rotation) {
    m_rotation = rotation;
    field_0x28 = 1;
}

void CharaColliGeneral::SetPosition(const Vector3 &position) {
    m_position = position;
    field_0x28 = 1;
}

RotateOrder CharaColliGeneral::GetRotateOrder() {
    return m_rotateOrder;
}

const Angle3 *CharaColliGeneral::UnkSlot4() {
    return &m_rotation;
}

const Vector3 *CharaColliGeneral::GetPosition() {
    return &m_position;
}

u16 CharaColliGeneral::UnkSlot0() {
    return m_rangeCount;
}
