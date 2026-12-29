/* SonicteamUSA::System::CharaColli::CharaColliBase (USA (GUPE8P) 0x80037358 to 0x800379DC; Japan
 * (GUPJ8P) and PAL (GUPP8P) 0x28 higher): the base class's own virtual functions, its constructor
 * and destructor, and CreateRange, which makes a range from its description.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/CharaColliBase.h"

#include "Game/RangeBase.h"
#include "Game/RangeBox.h"
#include "Game/RangeCapsule.h"
#include "Game/RangeCylinder.h"
#include "Game/RangePlane.h"
#include "Game/RangeSphere.h"
#include "Game/RangeDesc.h"
#include "Game/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

CharaColliBase::CharaColliBase(u16 group, u16 id)
    : m_group(group), m_id(id), field_0x28(1), field_0x29(1), field_0x2A(1), field_0x2C(0) {}

CharaColliBase::~CharaColliBase() {}

void CharaColliBase::UnkSlot1(u32 selector) {
    if (field_0x2A == 0) {
        field_0x2B = 0;
        field_0x2A = 1;
        field_0x28 = 1;
    }
}

void CharaColliBase::UnkSlot2(u32 selector) {
    field_0x2B = field_0x2A;
    field_0x2A = 0;
}

/* The new range gets no owner yet (an empty weak pointer made from g_emptyOwner). An allocation
 * failure returns null. desc must not be null (unchecked). */
Range::RangeBase *CharaColliBase::CreateRange(const Range::RangeDesc *desc, const Vector3 &position,
                                              const Angle3 &rotation, RotateOrder order) {
    switch (desc->shape.type) {
    case RANGE_SPHERE:
        return new Range::RangeSphere(*desc, &position, g_emptyOwner);
    case RANGE_BOX:
        return new Range::RangeBox(*desc, &position, &rotation, order, g_emptyOwner);
    case RANGE_CAPSULE:
        return new Range::RangeCapsule(*desc, &position, &rotation, order, g_emptyOwner);
    case RANGE_CYLINDER:
        return new Range::RangeCylinder(*desc, &position, &rotation, order, g_emptyOwner);
    case RANGE_PLANE:
        return new Range::RangePlane(*desc, &position, &rotation, order, g_emptyOwner);
    default:
        return NULL;
    }
}

/* In this function and in SetSize, UnkSlot6 and UnkSlot17, a selector of -2 stands for the first
 * range: slot 8's result is used without a null check, so the probe must hold a range then
 * (unchecked). For another selector with no range, this function returns -1, UnkSlot6 the zero
 * vector, and SetSize and UnkSlot17 do nothing. */
int CharaColliBase::UnkSlot5(float *out0, float *out1, float *out2, u32 selector) {
    Range::RangeBase *range;
    if (selector == -2) {
        range = UnkSlot8(0);
        range->GetSize(out0, out1, out2);
    } else {
        range = UnkSlot9(selector);
        if (range != NULL) {
            range->GetSize(out0, out1, out2);
        } else {
            return -1;
        }
    }
    return range->m_type;
}

void CharaColliBase::SetSize(float x, u32 selector, float y, float z) {
    if (selector == -2) {
        UnkSlot8(0)->SetSize(x, y, z);
    } else {
        Range::RangeBase *range = UnkSlot9(selector);
        if (range != NULL) {
            range->SetSize(x, y, z);
        } else {
            return;
        }
    }
    UnkSlot31();
    field_0x29 = 1;
}

Vector3 CharaColliBase::UnkSlot6(u32 selector) {
    Range::RangeBase *range;
    if (selector == -2) {
        range = UnkSlot8(0);
        return range->GetCenter();
    }
    range = UnkSlot9(selector);
    if (range != NULL) {
        return range->GetCenter();
    }
    return g_zeroVector;
}

void CharaColliBase::UnkSlot17(const Vector3 *vector, u32 selector) {
    if (selector == -2) {
        UnkSlot8(0)->SetCenter(vector);
    } else {
        Range::RangeBase *range = UnkSlot9(selector);
        if (range != NULL) {
            range->SetCenter(vector);
        } else {
            return;
        }
    }
    UnkSlot31();
    field_0x29 = 1;
}

float CharaColliBase::UnkSlot12() {
    return field_0x8;
}

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA
