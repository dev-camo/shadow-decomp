/* SonicteamUSA::System::Range::RangePlane (USA (GUPE8P) 0x800348D4 to 0x80034AD4): the plane
 * range, a RangeBox with its own table of tests.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/Collision/RangePlane.h"

#include "Game/Collision/RangeCapsule.h"
#include "Game/Collision/RangeCylinder.h"

namespace SonicteamUSA {
namespace System {
namespace Range {

namespace {

bool TestRangeSphere(RangeBase *range, RangeBase *other);
bool TestRangeBox(RangeBase *range, RangeBase *other);
bool TestRangeCapsule(RangeBase *range, RangeBase *other);
bool TestRangeCylinder(RangeBase *range, RangeBase *other);
bool TestRangePlane(RangeBase *range, RangeBase *other);

/* The tests of DetectIntersectionByMyMethods, by the type of the other range (names inferred). */
bool (*s_tests[])(RangeBase *range, RangeBase *other) = {
    TestRangeSphere, TestRangeBox, TestRangeCapsule, TestRangeCylinder, TestRangePlane};

} // namespace

RangePlane::RangePlane(const RangeDesc &desc, const Vector3 *position, const Angle3 *rotation,
                       RotateOrder order, boost::weak_ptr<CharaColli::CharaColliBase> owner)
    : RangeBox(desc, position, rotation, order, owner) {
    m_type = RANGE_PLANE;
    SetTransform(position, rotation, order);
    UpdateBoundingRadius();
}

RangePlane::~RangePlane() {}

bool RangePlane::DetectIntersectionByMyMethods(RangeBase *other) {
    return s_tests[other->m_type](this, other);
}

namespace {

/* The plane is tested with the box's tests, and the capsule's and the cylinder's tests against a
 * box with the plane as their other range. */
bool TestRangeSphere(RangeBase *range, RangeBase *other) {
    return RangeBox::TestRangeSphere(range, other);
}

bool TestRangeBox(RangeBase *range, RangeBase *other) {
    return RangeBox::TestRangeBox(range, other);
}

bool TestRangeCapsule(RangeBase *range, RangeBase *other) {
    return RangeCapsule::TestRangeBox(other, range);
}

bool TestRangeCylinder(RangeBase *range, RangeBase *other) {
    return RangeCylinder::TestRangeBox(other, range);
}

bool TestRangePlane(RangeBase *range, RangeBase *other) {
    return RangeBox::TestRangeBox(range, other);
}

} // namespace

} // namespace Range
} // namespace System
} // namespace SonicteamUSA
