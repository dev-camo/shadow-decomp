/* ThreadBank, the registry of the game's threads: USA (GUPE8P) 0x803593C8-0x803595E0. Class and
 * file name are inferred from Thread and the North American Xbox release text for Register at
 * 0x42C4C8 (in Japanese, that the bank size is insufficient); the original names are unknown.
 * Definitions are in reverse address order (deferred inlining emits functions last-defined first).
 *
 * That it is a file of its own is inferred from the North American Xbox release, which repeats the
 * constant 0.0001f once per source file, in front of the data that the file's code uses: one copy
 * stands in front of Thread's vtable (0x42C4B0), the next one in front of the text that Register
 * passes to 0xE53B0 there (0x42C4C4), directly before CharCommandManagerTask (0x42C4E0). Thread's
 * functions stand in front of the bank's on both consoles, although the Xbox release has the
 * functions of one file in the opposite order. */
#include "Game/System/ThreadBank.h"
#include <cstring>
#include "Game/System/Thread.h"
#include <dolphin/os.h>

int ThreadBank::Register(SonicteamUSA::System::Thread *thread) {
    BOOL enabled = OSDisableInterrupts();
    OSDisableScheduler();

    int id = m_next;
    m_entries[m_next].thread = thread;
    m_entries[m_next].used = 1;

    int index = m_next;
    do {
        if (++index >= 128) {
            index = 0;
        }
    } while (m_entries[index].used != 0 && index != m_next);
    m_next = index;

    OSEnableScheduler();
    OSRestoreInterrupts(enabled);
    return id;
}

void ThreadBank::Unregister(int id) {
    m_entries[id].thread = 0;
    m_entries[id].used = 0;
}

void ThreadBank::DeleteFinished() {
    OSWakeupThread(&m_queue);

    for (int i = 0; i < 128; i++) {
        const Entry &entry = m_entries[i];
        /* Matching workaround: the original branches twice on one test of the slot's flag (USA
         * (GUPE8P) 0x803594B0 and 0x803594B4), and so does the PS2 release (SLUS-21261, 0x6697C8
         * and 0x6697D0). A single test makes the function one instruction shorter. That the second
         * test belongs to an inline function is possible, but no release has a copy of one. Revisit
         * if the original class is found. */
        if (entry.used) {
            if (entry.used && entry.thread && entry.thread->m_finished) {
                delete entry.thread;
            }
        }
    }
}

ThreadBank::ThreadBank() {
    m_next = 0;
    m_entries = new Entry[128];
    memset(m_entries, 0, sizeof(Entry) * 128);
    OSInitThreadQueue(&m_queue);
}

ThreadBank::~ThreadBank() {
    if (m_entries) {
        delete[] m_entries;
        m_entries = 0;
    }
}
