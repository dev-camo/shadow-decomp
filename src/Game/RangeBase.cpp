/* SonicteamUSA::System::Range::RangeBase (USA (GUPE8P) 0x80028C94 to 0x80029378): the base of the
 * range classes, followed in the link by RangeBox's file. Besides the class's own functions it
 * keeps the out-of-line copies of the shared and weak pointer functions for CharaColliBase that
 * its owner tests use, and of CharaColliBase::UnkSlot7.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first.
 *
 * Not matching: every function has the original instruction words in USA (GUPE8P), Japan (GUPJ8P)
 * and PAL (GUPP8P), but the three bytes that UnkSlot21 ORs into the byte at 0x18 (2, 4 and 8)
 * sit first in this file's .sdata2 and the original's sit last, after 0.0f and 0.001f (USA
 * 0x805F19C8). This compiler creates a declared array, static or not, local or at file scope,
 * while it parses the file, and the float literals when it generates code, so the array comes
 * first; the original's bytes were created with the literals (a string literal "\x02\x04\x08"
 * gives the original order). The source keeps the array until the original form is known. */

#include "Game/RangeBase.h"

#include "Game/CharaColliBase.h"
#include "boost/shared_ptr.hpp"

namespace SonicteamUSA {
namespace System {
namespace Range {

RangeBase::RangeBase(s32 arg0, const Fn8040Vector3 &vector, u32 flags, u32 arg3,
                     boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : field_0x4(vector), field_0x14(arg0), field_0x19(1), flags(flags), field_0x20(arg3),
      field_0x24(owner) {}

RangeBase::~RangeBase() {}

void RangeBase::UnkSlot21() {
    /* The bits for the x, y and z components of slot 2's vector. */
    static const u8 axisBits[3] = {2, 4, 8};

    const Fn8040Vector3 &vector = UnkSlot1();
    if (0.0f == vector.x && 0.0f == vector.y && 0.0f == vector.z) {
        field_0x18 = 0;
    } else {
        field_0x18 = 1;
    }

    const Fn8040Vector3 *axes = UnkSlot2();
    if (0.0f != axes->x) {
        field_0x18 |= axisBits[0];
    }
    if (0.0f != axes->y) {
        field_0x18 |= axisBits[1];
    }
    if (0.0f != axes->z) {
        field_0x18 |= axisBits[2];
    }
}

bool RangeBase::fn_80029118(const RangeBase *other) const {
    float radius = 0.001f + (field_0x10 + other->field_0x10);
    return fn_8040D180(field_0x4, other->field_0x4) <= radius * radius;
}

bool RangeBase::fn_80028F64(const Fn8040Vector3 *point, const UnkSegment_80020A20 *segment,
                            float radius, Fn8040Vector3 *closest, float *distanceSq) {
    float radiusSq = radius * radius;
    float dx = point->x - segment->start.x;
    float dz = point->z - segment->start.z;
    float dxSq = dx * dx;
    float dzSq = dz * dz;
    float horizontalSq = dxSq + dzSq;
    if (horizontalSq > radiusSq) {
        return false;
    }

    Fn8040Vector3 direction = segment->end - segment->start;
    Fn8040Vector3 offset = *point - segment->start;
    float along = fn_8040CF90(offset, direction);
    if (along > 0.0f) {
        if (along >= fn_8040CF90(direction, direction)) {
            if (closest != 0) {
                *closest = segment->end;
            }
            float endSq = fn_8040D180(*point, segment->end);
            if (distanceSq != 0) {
                *distanceSq = endSq;
            }
            return endSq <= radiusSq;
        }
        if (closest != 0) {
            closest->Set(segment->start.x, point->y, segment->start.z);
        }
        if (distanceSq != 0) {
            *distanceSq = horizontalSq;
        }
        return true;
    }

    if (closest != 0) {
        *closest = segment->start;
    }
    float startSq = fn_8040CF2C(offset);
    if (distanceSq != 0) {
        *distanceSq = startSq;
    }
    return startSq <= radiusSq;
}

int RangeBase::fn_80028ECC() {
    boost::shared_ptr<CharaColli::CharaColliBase> owner = field_0x24.lock();
    if (owner) {
        return owner->UnkSlot7();
    }
    return 0;
}

void RangeBase::fn_80028CA4() {
    boost::shared_ptr<CharaColli::CharaColliBase> owner = field_0x24.lock();
    if (owner) {
        owner->UnkSlot29();
        /* The original destroys owner on this path before its own exit, as this return does. */
        return;
    }
}

void RangeBase::UnkSlot15() {}

void RangeBase::UnkSlot14() {}

int RangeBase::UnkSlot3() {
    return 0;
}

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
