#ifndef GAME_UNKOBJECT_80359424_H
#define GAME_UNKOBJECT_80359424_H

#include <dolphin/os/OSThread.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {
class Thread;
} // namespace System
} // namespace SonicteamUSA

/* The registry of the game's threads (placeholder name, after its constructor; reached through
 * Sonicteam::System::Singleton). It has 128 slots; a thread registers itself on construction and
 * unregisters on destruction. GameSystem calls DeleteFinished once per frame after start-up
 * (not on the frame that starts the game). Defined in Game/UnkObject_80359424.cpp. */
class UnkObject_80359424 {
  public:
    /* One registry slot. */
    struct Entry {
        /* 0x0 */ SonicteamUSA::System::Thread *thread;
        /* 0x4 */ int used; /* nonzero while the slot holds a thread (name inferred) */
    };

    UnkObject_80359424();
    ~UnkObject_80359424();

    /* Wakes the threads waiting on m_queue, then deletes every registered thread whose
     * m_finished is set (name inferred). */
    void DeleteFinished();
    /* Clears slot id (name inferred). id must be a slot that Register returned. */
    void Unregister(int id);
    /* Stores thread in the next free slot and returns its index. Runs with interrupts and the
     * scheduler disabled. The slot after it becomes the next one to use; when all 128 slots are
     * taken, the search stops at the slot it started from and that slot is overwritten by the next
     * call (name inferred). */
    int Register(SonicteamUSA::System::Thread *thread);

    /* 0x0 */ Entry *m_entries;      /* the 128 slots (name inferred) */
    /* 0x4 */ int m_next;            /* the slot the next Register uses (name inferred) */
    /* 0x8 */ OSThreadQueue m_queue; /* name inferred */
};
CHECK_SIZEOF(UnkObject_80359424, 0x10);

#endif
