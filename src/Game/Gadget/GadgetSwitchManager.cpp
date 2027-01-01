/* SwitchManager. The file name is inferred from the class and the link order: most files of this
 * folder are linked in alphabetical order, and this one stands between GadgetStageData.cpp and
 * GadgetUtility.cpp. Definitions are in reverse address order (deferred inlining emits functions
 * last-defined first). */
#include <cstdio>

#include "Game/System/BitSet.h"
#include "Game/Gadget/GadgetSwitchManager.h"

void SwitchManager::Initialize() {
    m_entries = new Entry[ENTRY_MAX];

    /* Nothing uses the texts; the E3 2005 prototype (G9SJ8P) has the same loop. */
    for (int i = 0; i < ENTRY_MAX; ++i) {
        char text[32];
        sprintf(text, "%i : ", i);
    }
}

void SwitchManager::Finalize() {
    if (m_entries) {
        delete[] m_entries;
        m_entries = 0;
    }
}

void SwitchManager::Restart() {
    if (m_entries) {
        for (int i = 0; i < ENTRY_MAX; ++i) {
            Entry &entry = m_entries[i];
            entry.state = 0;
            entry.flags.Clear();
        }
    }
}

void SwitchManager::Continue() {
    if (m_entries) {
        for (int i = 0; i < ENTRY_MAX; ++i) {
            if (!m_entries[i].flags.Test(Entry::FLAG_SAVED)) {
                Entry &entry = m_entries[i];
                entry.state = 0;
                entry.flags.Clear();
            }
        }
    }
}

void SwitchManager::Save() {
    if (m_entries) {
        for (int i = 0; i < ENTRY_MAX; ++i) {
            if (m_entries[i].flags.Test(Entry::FLAG_KEEP)) {
                m_entries[i].flags.Set(Entry::FLAG_SAVED);
            }
        }
    }
}

void SwitchManager::SetState(int comId, u32 state) {
    if (m_entries && 0 <= comId && comId < ENTRY_MAX) {
        m_entries[comId].state = state;
    }
}

void SwitchManager::SetStateAndKeep(int comId, u32 state) {
    if (m_entries && 0 <= comId && comId < ENTRY_MAX) {
        m_entries[comId].state = state;
        m_entries[comId].flags.Set(Entry::FLAG_KEEP);
    }
}

u32 SwitchManager::GetState(int comId) const {
    if (m_entries && 0 <= comId && comId < ENTRY_MAX) {
        return m_entries[comId].state;
    }
    return 0;
}
