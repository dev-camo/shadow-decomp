/* OwnerSet (class, file, method and member names inferred; the class has no RTTI record).
 * Definitions are in reverse address order (deferred inlining emits functions last-defined
 * first). */
#include "Game/Set/OwnerSet.h"

#include "Game/Gadget/Gadget.h"
#include "Game/Set/SetAdapter.h"
#include "Game/Set/SetManager.h"
#include <utility>

OwnerSet::OwnerSet(u16 kind) {
    CollectOwners(kind);
}

OwnerSet::~OwnerSet() {
    m_owners.clear();
}

void OwnerSet::CollectOwners(u16 kind) {
    for (int i = 1; i < 256; ++i) {
        SetAdapter *owner = SetManager::Instance()->GetAdapters(i);
        while (owner) {
            if (kind == owner->GetKind()) {
                m_owners.insert(std::make_pair(static_cast<u8>(i), owner));
            }
            owner = owner->m_next;
        }
    }
}

void OwnerSet::AddOwner(SetAdapter *owner) {
    u8 comId;
    owner->GetComId(&comId);
    m_owners.insert(std::make_pair(comId, owner));
}

bool OwnerSet::RemoveOwner(SetAdapter *owner) {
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
