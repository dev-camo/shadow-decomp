/* UnkHitList_803555CC (described in Game/UnkHitList_803555CC.h), USA (GUPE8P)
 * 0x8035511C-0x80355D0C. File name after the class's placeholder name. Definitions are in reverse
 * address order (deferred inlining emits functions last-defined first).
 *
 * Not matching: the original emits Entry's implicit destructor after IsSameAttack and
 * operator==, just before Entry's constructor; this source emits it right after push_back, which
 * moves fn_803553E8 and the functions up to operator==. The code of every function is the
 * original's. */
#include "Game/UnkHitList_803555CC.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <list>

using SonicteamUSA::System::CharaColli::CharaColliAttack;

UnkHitList_803555CC::Entry::Entry(const boost::weak_ptr<CharaColliAttack> &attack_, int count_)
    : attack(attack_), count(count_) {}

/* Whether a and b refer to the same attack object, compared through locked copies (0x8035562C;
 * name inferred). */
static bool IsSameAttack(const boost::weak_ptr<CharaColliAttack> &a,
                         const boost::weak_ptr<CharaColliAttack> &b) {
    return a.lock() == b.lock();
}

UnkHitList_803555CC::UnkHitList_803555CC() {}

UnkHitList_803555CC::~UnkHitList_803555CC() {}

bool UnkHitList_803555CC::fn_803553E8(const boost::weak_ptr<CharaColliAttack> &attack) {
    for (std::list<Entry>::iterator it = m_entries.begin(); it != m_entries.end(); it++) {
        if (IsSameAttack(it->attack, attack)) {
            return true;
        }
    }
    return false;
}

void UnkHitList_803555CC::fn_803552DC(const boost::weak_ptr<CharaColliAttack> &attack) {
    for (std::list<Entry>::iterator it = m_entries.begin(); it != m_entries.end(); it++) {
        if (IsSameAttack(it->attack, attack)) {
            it->count++;
            return;
        }
    }
    m_entries.push_back(Entry(attack, 5));
}

void UnkHitList_803555CC::fn_80355260(int step) {
    for (std::list<Entry>::iterator it = m_entries.begin(); it != m_entries.end(); it++) {
        it->count -= step;
    }
}

void UnkHitList_803555CC::fn_8035511C() {
    std::list<Entry>::iterator it = m_entries.begin();
    while (it != m_entries.end()) {
        if (it->count <= 0 || it->attack.expired()) {
            it = m_entries.erase(it);
        } else {
            it++;
        }
    }
}
