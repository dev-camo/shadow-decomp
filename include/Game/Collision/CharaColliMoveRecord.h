#ifndef GAME_COLLISION_CHARACOLLIMOVERECORD_H
#define GAME_COLLISION_CHARACOLLIMOVERECORD_H

#include "boost/weak_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

class CharInfo;

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliBase;
} // namespace CharaColli
namespace Range {
class RangeBase;
} // namespace Range
} // namespace System
} // namespace SonicteamUSA

/* The 0x18-byte riding-surface record shared by Player::CharaColliMove and Vehicle::CharaColliMove
 * (class, method, field and translation unit names inferred from bodies and callers; defined in
 * CharaColliMoveRecord.cpp, USA (GUPE8P) 0x80333098..0x803334F0, where the separate placement
 * in the North American Xbox release at 0x156D80..0x1571F2, with Sample at 0x157040, supports the
 * inferred file boundary). Holds a mode flag (m_useRange), a weak pointer to the ridden CharInfo,
 * a weak pointer to the hit CharaColliBase, and the hit RangeBase pointer. When m_useRange is
 * non-zero, CharaColliMovePose::Sample samples m_range while m_colli is live; otherwise it samples
 * m_charInfo. In the North American Xbox release, the constructor (0x156E40), destructor
 * (0x156D80), IsValid (0x156E60), Set(info) (0x156EA0), Set(info, colli, range) (0x156DE0), and
 * ClearTarget (0x156EF0) pass this in ecx, while operator== (0x156F10) and operator!= (0x157020)
 * are free functions. */
class CharaColliMoveRecord {
  public:
    /* Clears m_useRange, default-constructs both weak pointers, and clears m_range (USA (GUPE8P)
     * 0x803334A4). */
    CharaColliMoveRecord();
    /* Destroys m_colli and m_charInfo (USA (GUPE8P) 0x80333448). */
    ~CharaColliMoveRecord();

    /* False when m_useRange is set and m_colli has expired; otherwise whether m_charInfo has not
     * expired (USA (GUPE8P) 0x803333E8). */
    bool IsValid() const;
    /* Tracks info directly: copies info into m_charInfo, resets m_colli, and clears m_range and
     * m_useRange (USA (GUPE8P) 0x803333A4). */
    void Set(const boost::weak_ptr<CharInfo> &info);
    /* Tracks a range on a hit collider: copies info and colli, stores range, and sets m_useRange
     * to 1 (USA (GUPE8P) 0x80333354). */
    void Set(const boost::weak_ptr<CharInfo> &info,
             const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> &colli,
             SonicteamUSA::System::Range::RangeBase *range);
    /* Clears m_charInfo and m_range and sets m_useRange to 1, leaving m_colli intact (USA (GUPE8P)
     * 0x80333314). CharaColliMovePose::Sample dereferences m_range whenever m_useRange is set and
     * m_colli is live, so a record cleared here needs a new range via Set before sampling. */
    void ClearTarget();

    /* 0x00 */ u8 m_useRange;
    /* 0x04 */ boost::weak_ptr<CharInfo> m_charInfo;
    /* 0x0C */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliBase> m_colli;
    /* 0x14 */ SonicteamUSA::System::Range::RangeBase *m_range;
};
CHECK_SIZEOF(CharaColliMoveRecord, 0x18);

/* Whether two records refer to the same CharInfo and, when m_useRange is set, the same collider
 * and range (USA (GUPE8P) 0x803331DC and 0x803331B0; free functions in Xbox at 0x156F10 and
 * 0x157020). */
bool operator==(const CharaColliMoveRecord &left, const CharaColliMoveRecord &right);
bool operator!=(const CharaColliMoveRecord &left, const CharaColliMoveRecord &right);

#endif
