/* The game threads (SonicteamUSA::System::Thread) and their registry (UnkObject_80359424). File
 * name inferred from the class. Definitions are in reverse address order (deferred inlining
 * emits functions last-defined first). */
#include "Game/Thread.h"
#include <cstring>
#include "Game/Singleton.h"
#include <dolphin/os.h>

int UnkObject_80359424::Register(SonicteamUSA::System::Thread *thread) {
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

void UnkObject_80359424::Unregister(int id) {
    m_entries[id].thread = 0;
    m_entries[id].used = 0;
}

/* Matching workaround: the loop skips unused slots and the per-slot cleanup checks occupancy
 * again. A single check loses the second branch in all three builds. The helper boundary is
 * inferred. Revisit if another caller reveals how the registry looks up a thread. */
static inline void DeleteFinishedThread(const UnkObject_80359424::Entry &entry) {
    if (entry.used && entry.thread && entry.thread->m_finished) {
        delete entry.thread;
    }
}

void UnkObject_80359424::DeleteFinished() {
    OSWakeupThread(&m_queue);

    for (int i = 0; i < 128; i++) {
        const Entry &entry = m_entries[i];
        if (entry.used) {
            DeleteFinishedThread(entry);
        }
    }
}

UnkObject_80359424::UnkObject_80359424() {
    m_next = 0;
    m_entries = new Entry[128];
    memset(m_entries, 0, sizeof(Entry) * 128);
    OSInitThreadQueue(&m_queue);
}

UnkObject_80359424::~UnkObject_80359424() {
    if (m_entries != 0) {
        delete[] m_entries;
        m_entries = 0;
    }
}

namespace SonicteamUSA {
namespace System {

static void *ThreadMain(void *arg);

Thread::Thread(u32 stackSize) {
    u32 size = 0x1000;
    if (stackSize != 0) {
        size = stackSize;
    }

    m_id = -1;
    m_running = true;
    field_0x5 = 0;
    m_finished = false;
    m_stack = 0;
    m_priority = 0x10;

    m_stack = new u8[size];
    memset(m_stack, 0xCD, 0x10);
    OSCreateThread(&m_thread, ThreadMain, this, m_stack + size, size, m_priority,
                   OS_THREAD_ATTR_DETACH);
    OSResumeThread(&m_thread);

    m_id = Sonicteam::System::Singleton<
               UnkObject_80359424, Sonicteam::System::CreateStatic<UnkObject_80359424> >::Instance()
               ->Register(this);
}

Thread::~Thread() {
    m_finished = true;
    if (!OSIsThreadTerminated(&m_thread)) {
        OSCancelThread(&m_thread);
    }
    if (m_stack != 0) {
        delete[] m_stack;
        m_stack = 0;
    }
    Sonicteam::System::Singleton<UnkObject_80359424,
                                 Sonicteam::System::CreateStatic<UnkObject_80359424> >::Instance()
        ->Unregister(m_id);
}

bool Thread::Step() {
    return true;
}

void Thread::OnExit() {}

/* The OS thread's entry point; arg is the Thread. */
static void *ThreadMain(void *arg) {
    Thread *thread = static_cast<Thread *>(arg);

    if (thread != 0 && !thread->m_finished) {
        bool more = true;
        while (more && thread->m_running) {
            more = thread->Step();
            OSYieldThread();
        }
        thread->m_running = false;
        thread->OnExit();
        thread->m_finished = true;
    }

    OSExitThread(0);
    return 0;
}

} // namespace System
} // namespace SonicteamUSA
