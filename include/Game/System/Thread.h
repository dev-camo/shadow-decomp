#ifndef GAME_SYSTEM_THREAD_H
#define GAME_SYSTEM_THREAD_H

#include <dolphin/os/OSThread.h>
#include <dolphin/types.h>
#include "layout_check.h"

namespace SonicteamUSA {
namespace System {

/* A game thread (class name from RTTI). The constructor allocates the stack (0x1000 bytes when
 * stackSize is 0), sets its first 0x10 bytes to 0xCD, creates and resumes the OS thread and
 * registers the thread in ThreadBank. The thread calls Step until it returns false or m_running is
 * cleared, then calls OnExit. The destructor cancels the OS thread if it is still running, frees
 * the stack and unregisters the thread. Defined in Thread.cpp. */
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

    /* The code that creates a thread calls fn_803591B8 before it and Resume on the new thread. Both
     * are empty in this build. The Xbox release creates the thread suspended and lets it run in
     * Resume (NA 0x4F480, NtResumeThread; the name is inferred from this); here the constructor has
     * already resumed it. fn_803591B8 is empty in the Xbox release as well. */
    static void fn_803591B8();
    void Resume();
};
CHECK_SIZEOF(Thread, 0x330);

} // namespace System
} // namespace SonicteamUSA

extern "C" {
/* Returns the disc-error wait queue when the disc-error screen is active, otherwise null
 * (behaviour from its body; background threads sleep on it before starting work; name inferred). */
OSThreadQueue *GetDiscErrorThreadQueue(void);
}

#endif
