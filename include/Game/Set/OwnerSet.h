#ifndef GAME_SET_OWNERSET_H
#define GAME_SET_OWNERSET_H

#include <dolphin/types.h>
#include <map>
#include "layout_check.h"

class SetAdapter;

/* The 0x10-byte object that the ELEC_SECURITY gadget type creates when it is loaded (class, file,
 * method and member names inferred; the class has no RTTI record). Its constructor (USA (GUPE8P)
 * 0x80260E48) walks the com-id lists 1-255 and adds every owner whose kind (SetAdapter::GetKind)
 * equals kind, paired with the id of its list; its destructor (0x80260DF4) clears the map without
 * owning the borrowed SetAdapter pointers. */
class OwnerSet {
  public:
    typedef std::multimap<u8, SetAdapter *> OwnerMap;

    /* Constructs the set and populates it via CollectOwners(kind). */
    OwnerSet(u16 kind);
    ~OwnerSet();

    /* Populates m_owners from com-id lists 1-255 with every owner matching kind (behaviour
     * inferred from USA (GUPE8P) 0x80260D58). The lists come from SetManager::GetAdapters. */
    void CollectOwners(u16 kind);
    /* Removes the first entry matching owner; returns true when an entry was removed and m_owners
     * is empty afterwards, false otherwise (behaviour inferred from 0x80260C18). */
    bool RemoveOwner(SetAdapter *owner);
    /* Inserts owner paired with its com id (SetAdapter::GetComId) without deduplicating (behaviour
     * inferred from 0x80260CE8). Requires non-null owner with a valid record. */
    void AddOwner(SetAdapter *owner);

    /* 0x00 */ OwnerMap m_owners;
};
CHECK_SIZEOF(OwnerSet, 0x10);

#endif
