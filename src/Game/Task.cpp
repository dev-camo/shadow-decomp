/* Task is the class name from RTTI; the original source filename is unknown. */
#include "Game/Task.h"
#include "Game/UnkTickSource_8040ABC8.h"

extern "C" {
/* Japan/PAL: enters critical region 1 and waits for the guard byte. */
void fn_80050C40(void);
/* Japan/PAL: clears the guard byte and leaves critical region 1. */
void fn_80050BF8(void);
}

/* Counts the nesting depth of fn_8004EC68; nothing else reads it. */
u32 lbl_805EE1D0;
/* Non-zero selects the timed update through fn_8004EDAC; nothing in the USA code writes it. */
s32 lbl_805EE1D4;
u32 lbl_Task_805EE1D8;
u8 lbl_805EE1DC;
/* Only fn_8004EA40 touches this pointer, so its pointee type is unknown (hence ::operator delete). */
void *lbl_805EE1E0;
UnkTickSource_8040ABC8 *lbl_TickSource_805EE1E4;
const char *lbl_805E3978 = "Task";

UnkTick::UnkTick(u64 count) : ticks(count) {}

Task::Task(Task *parent) {
    m_flags = 0;
#if !defined(VERSION_GUPE8P)
    fn_80050C40();
#endif
    field_0x20 = UnkTick(0ULL);
    m_parent = parent;
    m_child = 0;
    m_name = lbl_805E3978;
    if (parent == 0) {
        m_prev = this;
        m_next = 0;
    } else {
        Task *first_child = parent->m_child;
        if (first_child != 0) {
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
    ++lbl_Task_805EE1D8;
#if !defined(VERSION_GUPE8P)
    fn_80050BF8();
#endif
}

Task::~Task() {
#if !defined(VERSION_GUPE8P)
    fn_80050C40();
#endif
    m_flags |= 0x20;
    if (m_parent != 0) {
        if (m_prev == this) {
            m_parent->m_child = 0;
        } else if (m_parent->m_child == this) {
            m_parent->m_child = m_next;
            m_prev->m_next = 0;
            if (m_next != 0) {
                m_next->m_prev = m_prev;
            }
        } else {
            m_prev->m_next = m_next;
            if (m_next != 0) {
                m_next->m_prev = m_prev;
            } else {
                m_parent->m_child->m_prev = m_prev;
            }
        }
    }
    --lbl_Task_805EE1D8;
#if !defined(VERSION_GUPE8P)
    fn_80050BF8();
#endif
}

void fn_8004EE88(Task *task) {
    for (Task *child = task->m_child; child != 0; child = child->m_next) {
        child->m_flags |= 1;
        fn_8004EE88(child);
    }
}

UnkTick fn_8004EE64(const UnkTick &second, const UnkTick &first) {
    UnkTick difference;
    difference.ticks = second.ticks - first.ticks;
    return difference;
}

void fn_8004EDAC(Task *task, float dt) {
    UnkTick first;
    UnkTick second;

    first = lbl_TickSource_805EE1E4->GetTick();
    task->Update(dt);
    second = lbl_TickSource_805EE1E4->GetTick();
    task->field_0x20 = fn_8004EE64(second, first);
}

void fn_8004EC68(Task *task, float dt) {
    ++lbl_805EE1D0;
    Task *child = task->m_child;
    while (task->m_child != 0 && child != 0) {
        if ((child->m_flags & 0xF) != 0) {
            if ((child->m_flags & 1) != 0 && lbl_805EE1DC == 0) {
                child->m_flags &= ~1;
                if ((child->m_flags & 0x20) == 0) {
                    Task *dead = child;
                    child = child->m_next;
                    while (dead->m_child != 0) {
                        fn_8004EE88(dead);
                        fn_8004EC68(dead, dt);
                    }
                    delete dead;
                    continue;
                }
            }
        } else {
            if (lbl_805EE1DC == 0 || (child->m_flags & 0x100) != 0) {
                if (lbl_805EE1D4 != 0) {
                    fn_8004EDAC(child, dt);
                } else {
                    child->Update(dt);
                }
            }
            fn_8004EC68(child, dt);
        }
        child = child->m_next;
    }
    --lbl_805EE1D0;
}

void fn_8004EB80(Task *task, Task *parent) {
    if (task->m_parent != 0) {
        if (task->m_prev == task) {
            task->m_parent->m_child = 0;
        } else if (task->m_parent->m_child == task) {
            task->m_parent->m_child = task->m_next;
            task->m_prev->m_next = 0;
            if (task->m_next != 0) {
                task->m_next->m_prev = task->m_prev;
            }
        } else {
            task->m_prev->m_next = task->m_next;
            if (task->m_next != 0) {
                task->m_next->m_prev = task->m_prev;
            } else {
                task->m_parent->m_child->m_prev = task->m_prev;
            }
        }
    }
    task->m_parent = parent;
    if (parent == 0) {
        task->m_prev = task;
        task->m_next = 0;
    } else {
        Task *first_child = parent->m_child;
        if (first_child != 0) {
            task->m_prev = first_child->m_prev;
            task->m_next = 0;
            first_child->m_prev->m_next = task;
            first_child->m_prev = task;
        } else {
            task->m_prev = task;
            parent->m_child = task;
            task->m_next = 0;
        }
    }
}

void fn_8004EAEC(Task *task, int *count) {
    Task *grandchild;
    Task *child = task->m_child;
    Task *node;
    while (task->m_child != 0 && child != 0) {
        node = child;
        child = child->m_next;
        ++(*count);
        grandchild = node->m_child;
        while (node->m_child != 0 && grandchild != 0) {
            Task *current = grandchild;
            grandchild = grandchild->m_next;
            ++(*count);
            fn_8004EAEC(current, count);
        }
    }
}

bool fn_8004EAC0(Task *task) {
    while (task != 0) {
        if ((task->m_flags & 1) != 0) {
            return false;
        }
        task = task->m_parent;
    }
    return true;
}

void fn_8004EA88(int *arg0) {
    (void)arg0;
    lbl_TickSource_805EE1E4 = new UnkTickSource_8040ABC8();
}

void fn_8004EA40(void) {
    if (lbl_805EE1E0 != 0) {
        ::operator delete(lbl_805EE1E0);
        lbl_805EE1E0 = 0;
    }
    delete lbl_TickSource_805EE1E4;
    lbl_TickSource_805EE1E4 = 0;
}

void Task::Update(float dt) {}
