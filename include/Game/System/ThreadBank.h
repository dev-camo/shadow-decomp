#ifndef GAME_SYSTEM_THREADBANK_H
#define GAME_SYSTEM_THREADBANK_H

#include <dolphin/os/OSThread.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
class Thread;
} // namespace System
} // namespace SonicteamUSA

/* The registry of the game's threads (class and file name inferred from Thread and the North
 * American Xbox release text for Register at 0x42C4C8, which says in Japanese that the bank size
 * is insufficient; reached through Sonicteam::System::Singleton). It has 128 slots; a thread
 * registers itself on construction and unregisters on destruction. GameSystem calls DeleteFinished
 * once per frame after start-up (not on the frame that starts the game). Defined in
 * ThreadBank.cpp. */
class ThreadBank {
  public:
    /* One registry slot. */
    struct Entry {
        /* 0x0 */ SonicteamUSA::System::Thread *thread;
        /* 0x4 */ int used; /* nonzero while the slot holds a thread (name inferred) */
    };

    ThreadBank();
    ~ThreadBank();

    /* Wakes the threads waiting on m_queue, then deletes every registered thread whose
     * m_finished is set (name inferred). */
    void DeleteFinished();
    /* Clears slot id (name inferred). id must be a slot that Register returned. */
    void Unregister(int id);
    /* Stores thread in the next free slot and returns its index. Runs with interrupts and the
     * scheduler disabled. The slot after it becomes the next one to use; when all 128 slots are
     * taken, the search stops at the slot it started from and that slot is overwritten by the next
     * call (in the North American Xbox release at 0x4F5D0, Register passes index != m_next and the
     * bank-size text at 0x42C4C8 to the empty stub at 0xE53B0; name inferred). */
    int Register(SonicteamUSA::System::Thread *thread);

    /* 0x0 */ Entry *m_entries;      /* the 128 slots (name inferred) */
    /* 0x4 */ int m_next;            /* the slot the next Register uses (name inferred) */
    /* 0x8 */ OSThreadQueue m_queue; /* name inferred */
};
CHECK_SIZEOF(ThreadBank, 0x10);

#endif
