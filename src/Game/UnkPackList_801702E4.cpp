/* UnkPackList_801702E4 (placeholder name; no RTTI): the list of the packs made from single
 * entries. File name inferred from the class. Definitions are in reverse address order
 * (deferred inlining emits functions last-defined first). */
#include "Game/UnkPackList_801702E4.h"
#include "Game/UnkFileManager_800371D8.h"
#include <cstring>

static const char *s_ebn = "EBN";

UnkPackList_801702E4::UnkPackList_801702E4() {
    /* USA (GUPE8P) reserves room for 64 entries, Japan (GUPJ8P) and PAL (GUPP8P) for 128. */
#if defined(VERSION_GUPE8P)
    m_entries.reserve(64);
#else
    m_entries.reserve(128);
#endif
}

void UnkPackList_801702E4::fn_802DFC78() {}

void UnkPackList_801702E4::ReleaseAll() {
    std::vector<UnkPackListEntry_801702E4>::iterator it = m_entries.begin();

    while (it != m_entries.end()) {
        if (it->id != 0) {
            fn_804107EC(it->id);
        }
        it = m_entries.erase(it);
    }
}

int UnkPackList_801702E4::Add(PackEntry *entry) {
    UnkPackListEntry_801702E4 item;

    item.id = fn_804109C4(entry, fn_80049B34);
    m_entries.push_back(item);
    return item.id;
}

const char *UnkPackList_801702E4::SkipEbn(const char *name) {
    const char *found = strstr(name, s_ebn);

    if (found == 0) {
        return name;
    }
    return found + strlen(s_ebn);
}
