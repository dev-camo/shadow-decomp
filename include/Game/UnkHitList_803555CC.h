#ifndef GAME_UNKHITLIST_803555CC_H
#define GAME_UNKHITLIST_803555CC_H

#include "boost/weak_ptr.hpp"
#include <list>
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
namespace CharaColli {
class CharaColliAttack;
}
} // namespace System
} // namespace SonicteamUSA

/* A list of the attack objects that hit recently, each with a count (placeholder name; the
 * original class name is unknown). Its code is in Game/UnkHitList_803555CC.cpp (USA (GUPE8P)
 * 0x8035511C..0x80355D0C); the member functions are named after their addresses, with behaviour
 * inferred from their bodies. HeatEffect (Game/PlayerBarrierHeatEffect.cpp) and
 * Vehicle::TVehicleCarMove each keep one.
 *
 * Its only member is a std::list of Entry records. */
class UnkHitList_803555CC {
  public:
    /* One attack object and its count (placeholder name). */
    struct Entry {
        /* 0x803556FC. */
        Entry(const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack_,
              int count_);
        ~Entry();

        /* 0x0 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack;
        /* 0x8 */ int count;
    };

    /* 0x803555CC: constructs the empty list. */
    UnkHitList_803555CC();
    /* 0x80355478: destroys the list and its nodes. */
    ~UnkHitList_803555CC();

    /* Whether an entry refers to the same attack object as attack: both weak pointers are locked
     * and the results compared (0x803553E8). */
    bool
    fn_803553E8(const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack);
    /* Adds one to attack's count when it is in the list, otherwise adds it with a count of 5
     * (0x803552DC). */
    void
    fn_803552DC(const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack);
    /* Subtracts step from every entry's count (0x80355260). */
    void fn_80355260(int step);
    /* Removes the entries whose count is not positive or whose attack object no longer exists
     * (0x8035511C). */
    void fn_8035511C();

  private:
    /* Reconstruction safeguard: the list's copy behaviour is not recovered, and the implicit
     * copy would leave two objects owning the same nodes. */
    UnkHitList_803555CC(const UnkHitList_803555CC &);
    UnkHitList_803555CC &operator=(const UnkHitList_803555CC &);

    /* 0x0 */ std::list<Entry> m_entries;
};
CHECK_SIZEOF(UnkHitList_803555CC, 0xC);

#endif
