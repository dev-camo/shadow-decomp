#ifndef GAME_COMMON_ATTACKHITLIST_H
#define GAME_COMMON_ATTACKHITLIST_H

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

/* A list of the attack objects that hit recently, each with a count (class and member names are
 * inferred from the bodies and the callers; the original class name is unknown). Its code is in
 * AttackHitList.cpp (USA (GUPE8P) 0x8035511C..0x80355D0C). HeatEffect
 * (PlayerBarrierHeatEffect.cpp), Vehicle::TVehicleCarMove and Vehicle::Walker each keep one.
 *
 * Its only member is a std::list of Entry records. */
class AttackHitList {
  public:
    /* One attack object and its count (name inferred). */
    struct Entry {
        /* 0x803556FC. */
        Entry(const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack_,
              int count_);
        ~Entry();

        /* 0x0 */ boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> attack;
        /* 0x8 */ int count;
    };

    /* 0x803555CC: constructs the empty list. */
    AttackHitList();
    /* 0x80355478: destroys the list and its nodes. */
    ~AttackHitList();

    /* Whether an entry refers to the same attack object as attack: both weak pointers are locked
     * and the results compared (0x803553E8). */
    bool
    Contains(const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack);
    /* Adds one to attack's count when it is in the list, otherwise adds it with a count of 5
     * (0x803552DC). */
    void Add(const boost::weak_ptr<SonicteamUSA::System::CharaColli::CharaColliAttack> &attack);
    /* Subtracts step from every entry's count (0x80355260). */
    void Decrement(int step);
    /* Removes the entries whose count is not positive or whose attack object no longer exists
     * (0x8035511C). */
    void RemoveExpired();

  private:
    /* Reconstruction safeguard: the list's copy behaviour is not recovered, and the implicit
     * copy would leave two objects owning the same nodes. */
    AttackHitList(const AttackHitList &);
    AttackHitList &operator=(const AttackHitList &);

    /* 0x0 */ std::list<Entry> m_entries;
};
CHECK_SIZEOF(AttackHitList, 0xC);

#endif
