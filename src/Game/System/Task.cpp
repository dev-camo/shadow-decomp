/* Task is the class name from RTTI; the original source filename is unknown. */
#include "Game/System/Task.h"
#include "Game/System/TickCounter.h"
#if defined(PLATFORM_PS2)
#include "ps2/kernel.h"
#include <cstdio>
#elif !defined(VERSION_GUPE8P)
#include "Game/System/MemoryFunctions.h"
#endif

/* How deep the calls of UpdateDescendants are nested. Nothing else reads it. */
static u32 s_updateDepth;
/* Whether UpdateDescendants measures the time of each task. Nothing in the game sets it. */
static s32 s_isTimed;
/* The number of tasks. Nothing reads it. */
static u32 s_taskCount;
bool g_tasksPaused;
/* Nothing sets this pointer, so what it pointed to is unknown. */
static void *lbl_805EE1E0;
static TickCounter *s_tickCounter;
#ifdef PLATFORM_PS2
/* Set while a thread adds or removes a task: the other threads wait until it is false (name
 * inferred). */
static bool s_isLinking;
#endif
static const char *s_name = "Task";

Task::Task(Task *parent) {
    m_flags = 0;
#if defined(PLATFORM_PS2)
    while (s_isLinking) {
        /* "Task has a thread collision... waiting to avoid it" */
        std::printf("Taskがスレッド衝突...回避待ち\n");
        DelayThread(1);
    }
    s_isLinking = true;
#elif !defined(VERSION_GUPE8P)
    BeginCriticalRegion();
#endif
    m_updateTicks = 0;
    m_parent = parent;
    m_child = 0;
    m_name = s_name;
    if (!parent) {
        m_prev = this;
        m_next = 0;
    } else {
        Task *first_child = parent->m_child;
        if (first_child) {
            m_prev = first_child->m_prev;
            m_next = 0;
            first_child->m_prev->m_next = this;
            first_child->m_prev = this;
        } else {
            m_prev = this;
            parent->m_child = this;
            m_next = 0;
        }
    }
    ++s_taskCount;
#if defined(PLATFORM_PS2)
    s_isLinking = false;
#elif !defined(VERSION_GUPE8P)
    EndCriticalRegion();
#endif
}

Task::~Task() {
#if defined(PLATFORM_PS2)
    while (s_isLinking) {
        /* "Task has a thread collision... waiting to avoid it" */
        std::printf("Taskがスレッド衝突...回避待ち\n");
        DelayThread(1);
    }
    s_isLinking = true;
#elif !defined(VERSION_GUPE8P)
    BeginCriticalRegion();
#endif
    m_flags |= FLAG_DELETING;
    if (m_parent) {
        if (m_prev == this) {
            m_parent->m_child = 0;
        } else if (m_parent->m_child == this) {
            m_parent->m_child = m_next;
            m_prev->m_next = 0;
            if (m_next) {
                m_next->m_prev = m_prev;
            }
        } else {
            m_prev->m_next = m_next;
            if (m_next) {
                m_next->m_prev = m_prev;
            } else {
                m_parent->m_child->m_prev = m_prev;
            }
        }
    }
    --s_taskCount;
#if defined(PLATFORM_PS2)
    s_isLinking = false;
#elif !defined(VERSION_GUPE8P)
    EndCriticalRegion();
#endif
}

void Task::FinishDescendants() {
    for (Task *child = m_child; child; child = child->m_next) {
        child->Finish();
        child->FinishDescendants();
    }
}

void Task::UpdateTimed(float dt) {
    TickCount start;
    TickCount end;

    start = s_tickCounter->GetTick();
    Update(dt);
    end = s_tickCounter->GetTick();
    m_updateTicks = end - start;
}

void Task::UpdateDescendants(float dt) {
    ++s_updateDepth;
    Task *child = m_child;
    while (m_child && child) {
        if ((child->m_flags & FLAGS_NOT_UPDATED) != 0) {
            if ((child->m_flags & FLAG_FINISHED) != 0 && !g_tasksPaused) {
                child->m_flags &= ~FLAG_FINISHED;
                if ((child->m_flags & FLAG_DELETING) == 0) {
                    Task *finished = child;
                    child = child->m_next;
                    while (finished->m_child) {
                        finished->FinishDescendants();
                        finished->UpdateDescendants(dt);
                    }
                    delete finished;
                    continue;
                }
            }
        } else {
            if (!g_tasksPaused || (child->m_flags & FLAG_UPDATE_WHILE_PAUSED) != 0) {
                if (s_isTimed != 0) {
                    child->UpdateTimed(dt);
                } else {
                    child->Update(dt);
                }
            }
            child->UpdateDescendants(dt);
        }
        child = child->m_next;
    }
    --s_updateDepth;
}

void Task::SetParent(Task *parent) {
    if (m_parent) {
        if (m_prev == this) {
            m_parent->m_child = 0;
        } else if (m_parent->m_child == this) {
            m_parent->m_child = m_next;
            m_prev->m_next = 0;
            if (m_next) {
                m_next->m_prev = m_prev;
            }
        } else {
            m_prev->m_next = m_next;
            if (m_next) {
                m_next->m_prev = m_prev;
            } else {
                m_parent->m_child->m_prev = m_prev;
            }
        }
    }
    m_parent = parent;
    if (!parent) {
        m_prev = this;
        m_next = 0;
    } else {
        Task *first_child = parent->m_child;
        if (first_child) {
            m_prev = first_child->m_prev;
            m_next = 0;
            first_child->m_prev->m_next = this;
            first_child->m_prev = this;
        } else {
            m_prev = this;
            parent->m_child = this;
            m_next = 0;
        }
    }
}

void Task::CountDescendants(int *count) {
    Task *child = m_child;
    while (m_child && child) {
        Task *current = child;
        child = child->m_next;
        ++(*count);
        current->CountDescendants(count);
    }
}

/* The loop tests the task itself too: IsndADX::CreateTask can pass a null pointer. */
bool Task::IsAlive() {
    Task *task = this;
    while (task) {
        if ((task->m_flags & FLAG_FINISHED) != 0) {
            return false;
        }
        task = task->m_parent;
    }
    return true;
}

void InitializeTaskSystem(int *size) {
    s_tickCounter = new TickCounter();
}

void FinalizeTaskSystem() {
    if (lbl_805EE1E0) {
        ::operator delete(lbl_805EE1E0);
        lbl_805EE1E0 = 0;
    }
    delete s_tickCounter;
    s_tickCounter = 0;
}
