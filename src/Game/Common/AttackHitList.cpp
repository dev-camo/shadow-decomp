/* AttackHitList (described in AttackHitList.h), USA (GUPE8P) 0x8035511C-0x80355D0C. File name
 * inferred from the class name. Definitions are in reverse address order (deferred inlining emits
 * functions last-defined first). */
#include "Game/Common/AttackHitList.h"
#include "boost/shared_ptr.hpp"
#include "boost/weak_ptr.hpp"
#include <list>

using SonicteamUSA::System::CharaColli::CharaColliAttack;

AttackHitList::Entry::Entry(const boost::weak_ptr<CharaColliAttack> &attack_, int count_)
    : attack(attack_), count(count_) {}

AttackHitList::Entry::~Entry() {}

/* Whether a and b refer to the same attack object, compared through locked copies (0x8035562C;
 * name inferred). */
static bool IsSameAttack(const boost::weak_ptr<CharaColliAttack> &a,
                         const boost::weak_ptr<CharaColliAttack> &b) {
    return a.lock() == b.lock();
}

AttackHitList::AttackHitList() {}

AttackHitList::~AttackHitList() {}

bool AttackHitList::Contains(const boost::weak_ptr<CharaColliAttack> &attack) {
    for (std::list<Entry>::iterator it = m_entries.begin(); it != m_entries.end(); it++) {
        if (IsSameAttack(it->attack, attack)) {
            return true;
        }
    }
    return false;
}

void AttackHitList::Add(const boost::weak_ptr<CharaColliAttack> &attack) {
    for (std::list<Entry>::iterator it = m_entries.begin(); it != m_entries.end(); it++) {
        if (IsSameAttack(it->attack, attack)) {
            it->count++;
            return;
        }
    }
    m_entries.push_back(Entry(attack, 5));
}

void AttackHitList::Decrement(int step) {
    for (std::list<Entry>::iterator it = m_entries.begin(); it != m_entries.end(); it++) {
        it->count -= step;
    }
}

void AttackHitList::RemoveExpired() {
    std::list<Entry>::iterator it = m_entries.begin();
    while (it != m_entries.end()) {
        if (it->count <= 0 || (*it).attack.expired()) {
            it = m_entries.erase(it);
        } else {
            it++;
        }
    }
}
