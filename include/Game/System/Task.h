#ifndef GAME_SYSTEM_TASK_H
#define GAME_SYSTEM_TASK_H

#include <dolphin/types.h>
#include "layout_check.h"
#include "Game/System/TickCount.h"

/* Task (class name from RTTI): a node of the game's task tree. A task has a parent and a list of
 * children; every constructor stores its class's name in m_name. TaskManager owns the root and
 * updates the whole tree once per frame. The names of the functions and members are inferred. The
 * North American Xbox release passes the task in ecx to the functions below, so they are members;
 * it expands UpdateTimed in place. */
class Task {
  public:
    /* Bits of m_flags. */
    enum {
        /* The task has finished. The next update of the tree deletes it, unless the tasks are
         * paused. */
        FLAG_FINISHED = 0x1,
        /* The task is suspended. NowLoading does this to itself and to the Render root. */
        FLAG_SUSPENDED = 0x4,
        /* A task with one of these bits is not updated, and neither is anything below it. */
        FLAGS_NOT_UPDATED = 0xF,
        /* The destructor has begun. */
        FLAG_DELETING = 0x20,
        /* The task is updated even while the tasks are paused (g_tasksPaused). */
        FLAG_UPDATE_WHILE_PAUSED = 0x100,
        /* The constructor is done. The two tasks that background threads create
         * (TFileControlAsycManager and TExpandNotice) set it last, and their updates wait for
         * it. */
        FLAG_CONSTRUCTED = 0x8000
    };

    /* 0x00 */ const char *m_name;
    /* 0x04 */ u16 m_flags;
    /* The siblings. m_next is null in the last child, and m_prev of the first child is the last
     * one. */
    /* 0x08 */ Task *m_prev;
    /* 0x0C */ Task *m_next;
    /* 0x10 */ Task *m_parent;
    /* 0x14 */ Task *m_child; /* the first one */

    /* Appends the task to the children of parent. Without a parent it is the root of a tree. */
    Task(Task *parent);
    /* Takes the task out of the tree. The North American Xbox release checks here that the task has
     * no children left and is not deleted twice ("Task::~Task : exist child", "Task twice
     * delete"). */
    virtual ~Task();
    /* Does the task's work in a frame of dt seconds. */
    virtual void Update(float dt) {}
    /* Ends the task: the next update of the tree that is not paused deletes it with everything
     * below it. An inline member in the original too: the PS2 release (SLUS-21261) has its copy at
     * 0x2FB030. Where the task is reached through a smart pointer, as in the destructor of
     * Vehicle::VehicleTask (USA (GUPE8P) 0x801B5D54), this compiler leaves the pointer's operator->
     * out of line, which it does only in the arguments of an inline call that is a whole
     * statement. */
    void Finish() {
        m_flags |= FLAG_FINISHED;
    }
    /* Keeps the task running while the others are paused (g_tasksPaused). Inline as well, with a
     * copy at 0x3F0D10 in the PS2 release. The inline constructors of
     * SonicteamUSA::System::Fade::FadeTask and FadeDrawTask (USA 0x80044200 and 0x800441AC) call
     * it, so this compiler does not expand them in InitializeFade. */
    void SetUpdateWhilePaused() {
        m_flags |= FLAG_UPDATE_WHILE_PAUSED;
    }
    /* Set and clear FLAG_SUSPENDED. Matching workaround: both are inferred inline members (names
     * inferred). NowLoading::Update uses them for the root of the drawing tasks, and the PS2
     * release (SLUS-21261) calls TaskManager::Instance() there (0x5ACCE0 and 0x5ACE48, see
     * Singleton.h). Revisit when a release with a copy turns up. */
    void Suspend() {
        m_flags |= FLAG_SUSPENDED;
    }
    void Resume() {
        m_flags &= ~FLAG_SUSPENDED;
    }

    /* Returns whether neither the task nor any task above it has finished. */
    bool IsAlive();
    /* Adds the number of all tasks below this one to *count. */
    void CountDescendants(int *count);
    /* Moves the task, with everything below it, to the end of the children of parent, or makes it a
     * root when parent is null. */
    void SetParent(Task *parent);
    /* Updates the tasks below this one, each before its children, and deletes those that have
     * finished. It passes over the tasks with FLAGS_NOT_UPDATED and everything below them. While
     * the tasks are paused, it deletes nothing and updates only the tasks with
     * FLAG_UPDATE_WHILE_PAUSED. */
    void UpdateDescendants(float dt);
    /* Updates the task and stores in m_updateTicks how long that took. */
    void UpdateTimed(float dt);
    /* Calls Finish for every task below this one. */
    void FinishDescendants();

    /* 0x20 */ TickCount m_updateTicks;
};
/* m_updateTicks aligns Task to 8 bytes, so the size of every class derived from it is a multiple of
 * 8. What is left behind the last member is padding. */
CHECK_SIZEOF(Task, 0x28);

/* Create and delete the counter that UpdateTimed reads. The game calls them once, when it starts
 * and when it ends. size points to the number 0x70000, perhaps the size of the buffer that
 * FinalizeTaskSystem frees, but the function does not read it. */
void InitializeTaskSystem(int *size);
void FinalizeTaskSystem();

/* Whether the tasks are paused (TaskManager::Pause and Resume). */
extern bool g_tasksPaused;

#endif
