/* Collision-move record and pose sampling (CharaColliMoveRecord, operator==, operator!=, and
 * CharaColliMovePose::Sample; USA (GUPE8P) 0x80333098..0x803334F0; file, class and method names
 * and translation unit boundary inferred from CharaColliMoveArgs, bodies, and the separate
 * placement in the North American Xbox release at 0x156D80..0x1571F2 with Sample at 0x157040,
 * separate from SweepSphere at 0x24E780 and ResolveOverlap at 0x24F430).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Collision/CharaColliMoveRecord.h"

#include "Game/Common/CharInfo.h"
#include "Game/Collision/CharaColliBase.h"
#include "Game/Collision/CharaColliMoveArgs.h"
#include "Game/Collision/RangeBase.h"
#include "boost/shared_ptr.hpp"

using SonicteamUSA::System::CharaColli::CharaColliBase;
using SonicteamUSA::System::Range::RangeBase;

CharaColliMoveRecord::CharaColliMoveRecord() : m_useRange(0), m_range(NULL) {}

CharaColliMoveRecord::~CharaColliMoveRecord() {}

bool CharaColliMoveRecord::IsValid() const {
    if (m_useRange && m_colli.expired()) {
        return false;
    }
    return !m_charInfo.expired();
}

void CharaColliMoveRecord::Set(const boost::weak_ptr<CharInfo> &info) {
    m_charInfo = info;
    m_colli.reset();
    m_range = NULL;
    m_useRange = 0;
}

void CharaColliMoveRecord::Set(const boost::weak_ptr<CharInfo> &info,
                               const boost::weak_ptr<CharaColliBase> &colli, RangeBase *range) {
    m_charInfo = info;
    m_colli = colli;
    m_range = range;
    m_useRange = 1;
}

void CharaColliMoveRecord::ClearTarget() {
    m_charInfo.reset();
    m_range = NULL;
    m_useRange = 1;
}

bool operator==(const CharaColliMoveRecord &left, const CharaColliMoveRecord &right) {
    if (left.m_charInfo.lock() != right.m_charInfo.lock()) {
        return false;
    }
    if (left.m_useRange != right.m_useRange) {
        return false;
    }
    if (left.m_useRange) {
        if (left.m_colli.lock() != right.m_colli.lock()) {
            return false;
        }
        if (left.m_range != right.m_range) {
            return false;
        }
    }
    return true;
}

bool operator!=(const CharaColliMoveRecord &left, const CharaColliMoveRecord &right) {
    return !(left == right);
}

void CharaColliMovePose::Sample(const CharaColliMoveRecord &record) {
    if (record.m_useRange) {
        if (!record.m_colli.expired()) {
            record.m_range->UpdateOwnerTransform();
            m_position = *record.m_range->GetPosition();
            m_rotation = record.m_range->GetWorldRotation();
            m_rotateOrder = record.m_range->GetOwnerRotateOrder();
        }
    } else if (!record.m_charInfo.expired()) {
        boost::shared_ptr<CharInfo> info = record.m_charInfo.lock();
        m_position = info->m_position;
        m_rotation = info->m_rotation;
        m_rotateOrder = info->m_rotateOrder;
    }
}
