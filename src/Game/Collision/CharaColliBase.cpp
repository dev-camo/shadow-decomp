/* SonicteamUSA::System::CharaColli::CharaColliBase (USA (GUPE8P) 0x80037358 to 0x800379DC; Japan
 * (GUPJ8P) and PAL (GUPP8P) 0x28 higher): the base class's own virtual functions, its constructor
 * and destructor, and CreateRange, which makes a range from its description.
 *
 * Definitions are in reverse address order because MWCC with -inline deferred emits functions
 * last-defined first. */

#include "Game/Collision/CharaColliBase.h"

#include "Game/Collision/RangeBase.h"
#include "Game/Collision/RangeBox.h"
#include "Game/Collision/RangeCapsule.h"
#include "Game/Collision/RangeCylinder.h"
#include "Game/Collision/RangePlane.h"
#include "Game/Collision/RangeSphere.h"
#include "Game/Collision/RangeDesc.h"
#include "Game/Math/Geometry.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {

CharaColliBase::CharaColliBase(u16 group, u16 id)
    : m_group(group), m_id(id), m_transformChanged(true), m_rangesChanged(true), m_enabled(true),
      m_wantsHitInfo(false) {}

CharaColliBase::~CharaColliBase() {}

void CharaColliBase::Enable(u32 selector) {
    if (!m_enabled) {
        m_wasEnabled = false;
        m_enabled = true;
        m_transformChanged = true;
    }
}

void CharaColliBase::Disable(u32 selector) {
    m_wasEnabled = m_enabled;
    m_enabled = false;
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

/* In this function and in SetSize, GetRangeCenter and SetRangeCenter, a selector of -2 stands for
 * the first range: GetRange's result is used without a null check, so the collision object must
 * hold a range then (unchecked). For another selector with no range, this function returns -1,
 * GetRangeCenter the zero vector, and SetSize and SetRangeCenter do nothing. */
int CharaColliBase::GetSize(float *x, float *y, float *z, u32 selector) {
    Range::RangeBase *range;
    if (selector == -2) {
        range = GetRange(0);
        range->GetSize(x, y, z);
    } else {
        range = GetRangeById(selector);
        if (range) {
            range->GetSize(x, y, z);
        } else {
            return -1;
        }
    }
    return range->m_type;
}

void CharaColliBase::SetSize(float x, float y, float z, u32 selector) {
    if (selector == -2) {
        GetRange(0)->SetSize(x, y, z);
    } else {
        Range::RangeBase *range = GetRangeById(selector);
        if (range) {
            range->SetSize(x, y, z);
        } else {
            return;
        }
    }
    UpdateBoundingRadius();
    m_rangesChanged = true;
}

Vector3 CharaColliBase::GetRangeCenter(u32 selector) {
    Range::RangeBase *range;
    if (selector == -2) {
        range = GetRange(0);
        return range->GetCenter();
    }
    range = GetRangeById(selector);
    if (range) {
        return range->GetCenter();
    }
    return g_zeroVector;
}

void CharaColliBase::SetRangeCenter(const Vector3 *center, u32 selector) {
    if (selector == -2) {
        GetRange(0)->SetCenter(center);
    } else {
        Range::RangeBase *range = GetRangeById(selector);
        if (range) {
            range->SetCenter(center);
        } else {
            return;
        }
    }
    UpdateBoundingRadius();
    m_rangesChanged = true;
}

float CharaColliBase::GetBoundingRadius() {
    return m_boundingRadius;
}

} // namespace CharaColli
} // namespace System
} // namespace SonicteamUSA
