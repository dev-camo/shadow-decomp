#ifndef GAME_EVENT_EVENTPACKLIST_H
#define GAME_EVENT_EVENTPACKLIST_H

#include "Game/Motion/MotionBone.h"
#include <dolphin/types.h>
#include <vector>
#include "Game/System/Singleton.h"
#include "layout_check.h"

/* An entry of EventPackList: the id of a pack that BoneLoadData registered. The member is declared
 * int although BoneLoadData returns unsigned int: ReleaseAll's zero test (USA (GUPE8P) 0x802DFBF0)
 * is cmpwi, and an unsigned member compiles to cmplwi there. The test gives the same result for
 * either type. */
struct EventPackListEntry {
    /* Never written: Add copies its local entry with this word unset, so it holds whatever was
     * on the stack (no reader known). */
    /* 0x0 */ u32 field_0x0;
    /* 0x4 */ int id;
};
CHECK_SIZEOF(EventPackListEntry, 0x8);

/* The ids of the packs that the event scenes register, one for the skeleton of each actor
 * (TPjsEventActionModelMotion::OnBoneLoaded). Names inferred; the class has no RTTI. The only
 * instance is a function-local static of its Singleton accessor (USA (GUPE8P) 0x801702E4). Its .bss
 * slot (0x805801B8) is 0x10 bytes up to the next object; no known code reads or writes the last
 * word, and the instance's destructor (0x80170350) destroys only the vector. */
class EventPackList {
  public:
    /* Reserves room for 64 entries in the USA versions, for 128 in the others. */
    EventPackList();
    /* Destroys the list; defined in PjsEventActionModelMotion.cpp (USA 0x80170350). */
    ~EventPackList();

    /* Does nothing, in the PS2 release (SLUS-21261, 0x5E1170) as well.
     * TPjsEventActionManager::ScanScenes calls it at the start of an event, and the name is
     * inferred from that; so are the empty parameter list and the void return. */
    void Initialize();
    /* Returns the text after the first "EBN" anywhere in name (strstr), or name itself when it
     * has none (name inferred). name must be a valid string. A member: its callers pass the
     * instance and the name, although it reads nothing of the instance. */
    const char *SkipEbn(const char *name);
    /* Registers the bones with BoneLoadData (release callback FreeMemory), appends the returned id
     * and returns it (name inferred; the caller at USA 0x801702C0 stores the result, and the int
     * return type is inferred from the entry's member). bones is passed on unchecked. When the list
     * must grow past the allocator's limit, or the allocation fails, the library prints its message
     * and calls abort. */
    int Add(BoneData *bones);
    /* Passes every nonzero id to BoneUnload and empties the list, erasing the first entry each time
     * (name inferred). The storage is kept. */
    void ReleaseAll();

    /* 0x0 */ std::vector<EventPackListEntry> m_entries;
};
CHECK_SIZEOF(EventPackList, 0xC);

typedef Sonicteam::System::Singleton<EventPackList, Sonicteam::System::CreateStatic<EventPackList> >
    EventPackListSingleton;

#endif
