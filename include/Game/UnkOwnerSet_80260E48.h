#ifndef GAME_UNKOWNERSET_80260E48_H
#define GAME_UNKOWNERSET_80260E48_H

#include <dolphin/types.h>
#include <map>
#include "layout_check.h"

class UnkGadgetOwner_800C9CD0;

/* The 0x10-byte object that the ELEC_SECURITY gadget type creates when it is loaded (placeholder
 * name; the class has no RTTI record). Its constructor (0x80260E48) walks the owner lists 1-255 and
 * adds every owner whose kind (fn_800C9D24) equals kind, paired with the id of its list; its
 * destructor (0x80260DF4) clears the map without owning the borrowed UnkGadgetOwner_800C9CD0 *
 * pointers. Method and member names are inferred. */
class UnkOwnerSet_80260E48 {
  public:
    typedef std::multimap<u8, UnkGadgetOwner_800C9CD0 *> OwnerMap;

    /* Constructs the set and populates it via CollectOwners(kind). */
    UnkOwnerSet_80260E48(u16 kind);
    ~UnkOwnerSet_80260E48();

    /* Populates m_owners from owner lists 1-255 with every owner matching kind (behaviour inferred
     * from 0x80260D58). Requires UnkOwnerManager_800C9B84::Instance() to return a live owner
     * manager whose lists hold valid UnkGadgetOwner_800C9CD0 nodes. */
    void CollectOwners(u16 kind);
    /* Removes the first entry matching owner; returns true when an entry was removed and m_owners
     * is empty afterwards, false otherwise (behaviour inferred from 0x80260C18). */
    bool RemoveOwner(UnkGadgetOwner_800C9CD0 *owner);
    /* Inserts owner paired with its com id (fn_800C9E60) without deduplicating (behaviour inferred
     * from 0x80260CE8). Requires non-null owner with a valid record. */
    void AddOwner(UnkGadgetOwner_800C9CD0 *owner);

    /* 0x00 */ OwnerMap m_owners;
};
CHECK_SIZEOF(UnkOwnerSet_80260E48, 0x10);

#endif
