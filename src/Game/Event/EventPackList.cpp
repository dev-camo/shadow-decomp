/* The packs that the event scenes register: EventPackList (USA (GUPE8P) 0x802DFAB4-0x802E0514). The
 * names of the class and the file are inferred: the North American Xbox release links the file
 * (0x227420) between those of EventMovieManager (0x226CB0) and TPjsEventActionData (0x227950), and
 * the files of a folder in alphabetical order. Definitions are in reverse address order (deferred
 * inlining emits functions last-defined first). */
#include "Game/Event/EventPackList.h"
#include "Game/System/AllocateMemory.h"
#include <cstring>

static const char *s_ebn = "EBN";

EventPackList::EventPackList() {
    /* USA (GUPE8P) reserves room for 64 entries, Japan (GUPJ8P) and PAL (GUPP8P) for 128. */
#if defined(VERSION_GUPE8P)
    m_entries.reserve(64);
#else
    m_entries.reserve(128);
#endif
}

void EventPackList::Initialize() {}

void EventPackList::ReleaseAll() {
    std::vector<EventPackListEntry>::iterator it = m_entries.begin();

    while (it != m_entries.end()) {
        if (it->id != 0) {
            BoneUnload(it->id);
        }
        it = m_entries.erase(it);
    }
}

int EventPackList::Add(BoneData *bones) {
    EventPackListEntry item;

    item.id = BoneLoadData(bones, FreeMemory);
    m_entries.push_back(item);
    return item.id;
}

const char *EventPackList::SkipEbn(const char *name) {
    const char *found = strstr(name, s_ebn);

    if (found == 0) {
        return name;
    }
    return found + strlen(s_ebn);
}
