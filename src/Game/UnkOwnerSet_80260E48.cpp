/* UnkOwnerSet_80260E48 (placeholder name; class has no RTTI record; method and member names
 * inferred). Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include "Game/UnkOwnerSet_80260E48.h"

#include "Game/Gadget.h"
#include "Game/UnkGadgetOwner_800C9CD0.h"
#include "Game/UnkOwnerManager_800C9B84.h"
#include <utility>

UnkOwnerSet_80260E48::UnkOwnerSet_80260E48(u16 kind) {
    CollectOwners(kind);
}

UnkOwnerSet_80260E48::~UnkOwnerSet_80260E48() {
    m_owners.clear();
}

void UnkOwnerSet_80260E48::CollectOwners(u16 kind) {
    for (int i = 1; i < 256; ++i) {
        UnkGadgetOwner_800C9CD0 *owner = fn_800CB560(UnkOwnerManager_800C9B84::Instance(), i);
        while (owner != 0) {
            if (kind == fn_800C9D24(owner)) {
                m_owners.insert(std::make_pair(static_cast<u8>(i), owner));
            }
            owner = owner->m_next;
        }
    }
}

void UnkOwnerSet_80260E48::AddOwner(UnkGadgetOwner_800C9CD0 *owner) {
    u8 comId;
    fn_800C9E60(owner, &comId);
    m_owners.insert(std::make_pair(comId, owner));
}

bool UnkOwnerSet_80260E48::RemoveOwner(UnkGadgetOwner_800C9CD0 *owner) {
    OwnerMap::iterator it;
    for (it = m_owners.begin(); it != m_owners.end(); it++) {
        if (it->second == owner) {
            m_owners.erase(it);
            if (m_owners.size() == 0) {
                return true;
            }
            break;
        }
    }
    return false;
}
