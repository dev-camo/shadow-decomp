/* SonicteamUSA::System::CharaColli::CharaColliBase (USA (GUPE8P) 0x80037358 to 0x800379DC; Japan
 * (GUPJ8P) and PAL (GUPP8P) 0x28 higher): the base class's own virtual functions, its constructor
 * and destructor, and the factory that creates a range from a description.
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
#include "Game/UnkRangeDesc_80037668.h"
#include "Game/fn_8040_vector_types.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

CharaColliBase::CharaColliBase(u16 arg0, u16 arg1)
    : field_0x4(arg0), field_0x6(arg1), field_0x28(1), field_0x29(1), field_0x2A(1), field_0x2C(0) {
}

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
Range::RangeBase *CharaColliBase::fn_80037668(const UnkRangeDesc_80037668 *desc,
                                              const Fn8040Vector3 &position,
                                              const UnkRotation3 &rotation, int arg3) {
    switch (desc->shape.kind) {
    case 0:
        return new Range::RangeSphere(*desc, &position, g_emptyOwner);
    case 1:
        return new Range::RangeBox(*desc, &position, &rotation, arg3, g_emptyOwner);
    case 2:
        return new Range::RangeCapsule(*desc, &position, &rotation, arg3, g_emptyOwner);
    case 3:
        return new Range::RangeCylinder(*desc, &position, &rotation, arg3, g_emptyOwner);
    case 4:
        return new Range::RangePlane(*desc, &position, &rotation, arg3, g_emptyOwner);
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
        range->UnkSlot4(out0, out1, out2);
    } else {
        range = UnkSlot9(selector);
        if (range != NULL) {
            range->UnkSlot4(out0, out1, out2);
        } else {
            return -1;
        }
    }
    return range->field_0x14;
}

void CharaColliBase::SetSize(float x, u32 selector, float y, float z) {
    if (selector == -2) {
        UnkSlot8(0)->UnkSlot8(x, y, z);
    } else {
        Range::RangeBase *range = UnkSlot9(selector);
        if (range != NULL) {
            range->UnkSlot8(x, y, z);
        } else {
            return;
        }
    }
    UnkSlot31();
    field_0x29 = 1;
}

Fn8040Vector3 CharaColliBase::UnkSlot6(u32 selector) {
    Range::RangeBase *range;
    if (selector == -2) {
        range = UnkSlot8(0);
        return range->UnkSlot1();
    }
    range = UnkSlot9(selector);
    if (range != NULL) {
        return range->UnkSlot1();
    }
    return lbl_805E07A0;
}

void CharaColliBase::UnkSlot17(const Fn8040Vector3 *vector, u32 selector) {
    if (selector == -2) {
        UnkSlot8(0)->UnkSlot5(vector);
    } else {
        Range::RangeBase *range = UnkSlot9(selector);
        if (range != NULL) {
            range->UnkSlot5(vector);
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
