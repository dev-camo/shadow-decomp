#ifndef GAME_THREAD_H
#define GAME_THREAD_H

#include <dolphin/os/OSThread.h>
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {

/* A game thread (class name from RTTI). The constructor allocates the stack (0x1000 bytes when
 * stackSize is 0), sets its first 0x10 bytes to 0xCD, creates and resumes the OS thread and
 * registers the thread in UnkObject_80359424. The thread calls Step until it returns false or
 * m_running is cleared, then calls OnExit. The destructor cancels the OS thread if it is still
 * running, frees the stack and unregisters the thread. Defined in Game/Thread.cpp. */
class Thread {
  public:
    /* 0x000 */ int m_id;     /* the registration id, -1 before it (name inferred) */
    /* 0x004 */ u8 m_running; /* the thread keeps stepping while set (name inferred) */
    /* 0x005 */ u8 field_0x5;
    /* 0x006 */ u8 m_finished;     /* set when the thread has run its exit step (name inferred) */
    /* 0x008 */ int m_priority;    /* 0x10, passed to OSCreateThread (name inferred) */
    /* 0x00C */ u8 *m_stack;       /* the stack (name inferred) */
    /* 0x010 */ OSThread m_thread; /* name inferred */

    /* stackSize 0 selects 0x1000 bytes. A nonzero stackSize is not checked: it must be large
     * enough for the 0x10 marker bytes and the OS thread's start-up frame. The two subclasses
     * (TBGRead and TExpandBG) pass 0. */
    Thread(u32 stackSize);
    virtual ~Thread();
    /* Runs one step of the thread's work and returns true to run another (name inferred; the base
     * returns true). */
    virtual bool Step();
    /* Called once after the last step (name inferred; the base does nothing). */
    virtual void OnExit();
};
CHECK_SIZEOF(Thread, 0x330);

} // namespace System
} // namespace SonicteamUSA

/* The registry of the game's threads (placeholder name, after its constructor; reached through
 * Sonicteam::System::Singleton). It has 128 slots; a thread registers itself on construction and
 * unregisters on destruction. GameSystem calls DeleteFinished once per frame after start-up
 * (not on the frame that starts the game). */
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

extern "C" {
/* Returns the thread queue at USA 0x805F0BBC when the flag at 0x805F0BB0 is set, otherwise null
 * (behaviour from its body; the threads sleep on it before they start their work). */
OSThreadQueue *fn_8032BAE0(void);
/* Empty in this build (4 bytes each, USA 0x803591B8 and 0x803591B4, shortly before the thread
 * code). TBGReadManager::Update calls the first before it creates a TBGRead and passes the new
 * thread to the second (names and parameter types unknown). */
void fn_803591B8(void);
void fn_803591B4(SonicteamUSA::System::Thread *thread);
}

#endif
