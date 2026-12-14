/* CharaColliGeneralBone (class described in Game/CharaColliGeneralBone.h). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/CharaColliGeneralBone.h"
#include "Game/UnkFileManager_800371D8.h"

using namespace SonicteamUSA::System::CharaColli;
using namespace SonicteamUSA::System::Range;

CharaColliGeneralBone::CharaColliGeneralBone(boost::weak_ptr<CharInfo> owner,
                                             const UnkRangeDesc_80037668 *descs,
                                             _stMtnPlayWork *motion, u16 arg0, s16 arg1)
    : CharaColliGeneralCharInfo(owner, descs, arg0, arg1) {
    /* The allocation's result is used without a null check. */
    m_transforms =
        static_cast<MotionTransform **>(fn_80049B90(m_rangeCount * sizeof(MotionTransform *), 2));

    MotionTransform **transform = m_transforms;
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++, transform++) {
        *transform = fn_80415E70(motion, (*it)->field_0x20);
    }
    UnkSlot34();
}

CharaColliGeneralBone::~CharaColliGeneralBone() {
    if (m_transforms != 0) {
        fn_80049B34(m_transforms);
    }
}

void CharaColliGeneralBone::UnkSlot34() {
    MotionTransform **transform = m_transforms;
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++, transform++) {
        if (*transform != 0) {
            (*it)->UnkSlot19(&(*transform)->matrix);
        }
    }
    field_0x29 = 1;
}

void CharaColliGeneralBone::UnkSlot29() {
    UnkSlot32();
}

void CharaColliGeneralBone::UnkSlot32() {
    CharaColliGeneralCharInfo::UnkSlot32();
    UnkSlot33();
    UnkSlot34();
    UnkSlot31();
}

/* As CharaColliGeneral's UnkSlot31, but each range's extent is measured from this object's
 * position to the range's vector at 0x4 instead of slot 1's vector. The list must not be empty
 * (the first range is read unchecked).
 * Matching workaround: the differences are bound to const references. The original passes each
 * temporary to fn_8040CF50 in place and reads the range's float at 0x10 between the subtraction
 * and that call (USA (GUPE8P) 0x800C38BC-0x800C38C8); the difference written inside the call
 * reads the float after it, and a named copy adds a copy. Revisit if another form gives the
 * same order. */
void CharaColliGeneralBone::UnkSlot31() {
    std::list<RangeBase *>::iterator it = m_ranges.begin();
    RangeBase *range = *it;
    const Fn8040Vector3 &offset = range->field_0x4 - *GetPosition();
    float rangeRadius = range->field_0x10;
    float length = fn_8040CF50(offset);
    float radius = length + rangeRadius;
    for (; it != m_ranges.end(); it++) {
        range = *it;
        if (range->field_0x19 != 0) {
            const Fn8040Vector3 &rangeOffset = range->field_0x4 - *GetPosition();
            rangeRadius = range->field_0x10;
            length = fn_8040CF50(rangeOffset);
            if (radius < length + rangeRadius) {
                radius = length + rangeRadius;
            }
        }
    }
    field_0x8 = radius;
}
