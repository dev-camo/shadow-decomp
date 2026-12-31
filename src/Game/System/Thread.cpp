/* The game threads (SonicteamUSA::System::Thread). File name inferred from the class. Definitions
 * are in reverse address order (deferred inlining emits functions last-defined first). */
#include "Game/System/Thread.h"
#include <cstring>
#include "Game/System/Singleton.h"
#include "Game/System/ThreadBank.h"
#include <dolphin/os.h>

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

    m_id = Sonicteam::System::Singleton<ThreadBank,
                                        Sonicteam::System::CreateStatic<ThreadBank> >::Instance()
               ->Register(this);
}

Thread::~Thread() {
    m_finished = true;
    if (!OSIsThreadTerminated(&m_thread)) {
        OSCancelThread(&m_thread);
    }
    if (m_stack) {
        delete[] m_stack;
        m_stack = 0;
    }
    Sonicteam::System::Singleton<ThreadBank,
                                 Sonicteam::System::CreateStatic<ThreadBank> >::Instance()
        ->Unregister(m_id);
}

bool Thread::Step() {
    return true;
}

void Thread::OnExit() {}

/* The OS thread's entry point; arg is the Thread. */
static void *ThreadMain(void *arg) {
    Thread *thread = static_cast<Thread *>(arg);

    if (thread && !thread->m_finished) {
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

void Thread::fn_803591B8() {}

void Thread::Resume() {}

} // namespace System
} // namespace SonicteamUSA
