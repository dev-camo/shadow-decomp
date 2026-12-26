/* SonicteamUSA::System::Range::RangePlane (USA (GUPE8P) 0x800348D4 to 0x80034AD4): the plane
 * range, a RangeBox with its own table of tests.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/RangePlane.h"

#include "Game/RangeCapsule.h"
#include "Game/RangeCylinder.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

namespace {

bool TestSphere(RangeBase *range, RangeBase *other);
bool TestBox(RangeBase *range, RangeBase *other);
bool TestCapsule(RangeBase *range, RangeBase *other);
bool TestCylinder(RangeBase *range, RangeBase *other);
bool TestPlane(RangeBase *range, RangeBase *other);

/* The tests of UnkSlot16, by the other range's kind (RangeBase's word at 0x14). The names are
 * placeholders, inferred from the kinds they test against. */
bool (*s_tests[])(RangeBase *range, RangeBase *other) = {TestSphere, TestBox, TestCapsule,
                                                         TestCylinder, TestPlane};

} // namespace

RangePlane::RangePlane(const UnkRangeDesc_80037668 &desc, const Vector3 *position,
                       const UnkRotation3 *rotation, RotateOrder order,
                       boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : RangeBox(desc, position, rotation, order, owner) {
    field_0x14 = 4;
    UnkSlot18(position, rotation, order);
    UnkSlot20();
}

RangePlane::~RangePlane() {}

bool RangePlane::UnkSlot16(RangeBase *other) {
    return s_tests[other->field_0x14](this, other);
}

namespace {

/* The plane is tested with the box's tests, and the capsule's and the cylinder's tests against a
 * box with the plane as their other range. */
bool TestSphere(RangeBase *range, RangeBase *other) {
    return RangeBox::TestSphere(range, other);
}

bool TestBox(RangeBase *range, RangeBase *other) {
    return RangeBox::TestBox(range, other);
}

bool TestCapsule(RangeBase *range, RangeBase *other) {
    return RangeCapsule::TestBox(other, range);
}

bool TestCylinder(RangeBase *range, RangeBase *other) {
    return RangeCylinder::TestBox(other, range);
}

bool TestPlane(RangeBase *range, RangeBase *other) {
    return RangeBox::TestBox(range, other);
}

} // namespace

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
