/* CharaColliGeneralBone (class described in CharaColliGeneralBone.h). File name inferred
 * from the class. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/Collision/CharaColliGeneralBone.h"
#include "Game/System/AllocateMemory.h"

using SonicteamUSA::System::Range::RangeDesc;

using namespace SonicteamUSA::System::CharaColli;
using namespace SonicteamUSA::System::Range;

CharaColliGeneralBone::CharaColliGeneralBone(boost::weak_ptr<CharInfo> owner,
                                             const RangeDesc *descs, _stMtnPlayWork *motion,
                                             u16 group, u16 id)
    : CharaColliGeneralCharInfo(owner, descs, group, id) {
    /* The allocation's result is used without a null check. */
    m_transforms = static_cast<MotionTransform **>(
        AllocateMemory(m_rangeCount * sizeof(MotionTransform *), HEAP_ETC));

    MotionTransform **transform = m_transforms;
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++, transform++) {
        *transform = stMtnGetNodeTransform(motion, (*it)->m_id);
    }
    UpdateBoneTransforms();
}

CharaColliGeneralBone::~CharaColliGeneralBone() {
    if (m_transforms) {
        FreeMemory(m_transforms);
    }
}

void CharaColliGeneralBone::UpdateBoneTransforms() {
    MotionTransform **transform = m_transforms;
    std::list<RangeBase *>::iterator it;
    for (it = m_ranges.begin(); it != m_ranges.end(); it++, transform++) {
        if (*transform) {
            (*it)->SetTransform(&(*transform)->matrix);
        }
    }
    m_rangesChanged = true;
}

void CharaColliGeneralBone::UpdateTransform() {
    FollowOwner();
}

void CharaColliGeneralBone::FollowOwner() {
    CharaColliGeneralCharInfo::FollowOwner();
    UpdateRangeTransforms();
    UpdateBoneTransforms();
    UpdateBoundingRadius();
}

/* As CharaColliGeneral's UpdateBoundingRadius, but the distance is that of the range's position
 * from this object's position. The list must not be empty (the first range is read unchecked).
 * Matching workaround: the differences are bound to const references. The original passes each
 * temporary to Vector3::Length in place and reads the range's bounding radius between the
 * subtraction and that call (USA (GUPE8P) 0x800C38BC-0x800C38C8); the difference written inside the
 * call reads the radius after it, and a named copy adds a copy. Revisit if another form gives the
 * same order. */
void CharaColliGeneralBone::UpdateBoundingRadius() {
    std::list<RangeBase *>::iterator it = m_ranges.begin();
    RangeBase *range = *it;
    const Vector3 &offset = range->m_position - *GetPosition();
    float rangeRadius = range->m_boundingRadius;
    float length = offset.Length();
    float radius = length + rangeRadius;
    for (; it != m_ranges.end(); it++) {
        range = *it;
        if (range->m_enabled) {
            const Vector3 &rangeOffset = range->m_position - *GetPosition();
            rangeRadius = range->m_boundingRadius;
            length = rangeOffset.Length();
            if (radius < length + rangeRadius) {
                radius = length + rangeRadius;
            }
        }
    }
    m_boundingRadius = radius;
}
