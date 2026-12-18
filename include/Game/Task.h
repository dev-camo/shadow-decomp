#ifndef GAME_TASK_H
#define GAME_TASK_H

#include <dolphin/types.h>
#include "layout_check.h"
#include "Game/UnkTick.h"

/* Task (class name from RTTI): a node of the game's task tree. Each task links to its parent, its
 * neighbouring siblings and its first child; every constructor stores its class name in m_name. */
class Task {
  public:
    /* 0x00 */ const char *m_name;
    /* 0x04 */ u16 m_flags; /* 0x20 while being destroyed; 0x01 marks a finished task (inferred) */
    /* 0x08 */ Task *m_prev;
    /* 0x0C */ Task *m_next;
    /* 0x10 */ Task *m_parent;
    /* 0x14 */ Task *m_child;

    Task(Task *parent);
    virtual ~Task();
    /* Per-frame entry point (name inferred). */
    virtual void Update(float dt);
    /* Sets flag 0x01, which marks the task finished (name inferred).
     * Matching workaround: an inline member. The destructor of Vehicle::VehicleTask (0x801B5D54)
     * and the functions at 0x802D8CAC (twice) and 0x80339300 (USA) call a smart pointer's
     * operator-> out of line where they set this flag on a task that the pointed-to object holds
     * (a Vehicle::TVehicleBase, a Boss::Diablon::Diablon and a Player::Npc::Npc), which this
     * compiler does only for the arguments of an inline call that is a whole statement; a plain
     * flag update expands operator-> in place. Revisit if the original accessor is identified. */
    void Finish() {
        m_flags |= 1;
    }
    /* Sets flag 0x100, with which fn_8004EC68 keeps updating the task while lbl_805EE1DC pauses
     * the task tree (name inferred).
     * Matching workaround: an inline member. The inline constructors of
     * SonicteamUSA::System::Fade::FadeTask and FadeDrawTask (USA 0x80044200 and 0x800441AC) stay
     * out of line in fn_8004414C, which this compiler (-inline level=1) does only to an inline
     * function that itself calls an inline function; with a plain flag update they are inlined.
     * Their name store is the other candidate for that call. Revisit if the original accessor is
     * identified. */
    void SetUpdateWhilePaused() {
        m_flags |= 0x100;
    }

    /* 0x1C */ u32 field_0x1C;
    /* 0x20 */ UnkTick field_0x20;
};
CHECK_SIZEOF(Task, 0x28);

/* fn_8001C4F8 returns the task manager (placeholder class name); fn_801EB304 returns its parent
 * task for new tasks of the given layer (behaviour inferred). fn_8001C4F8 constructs a
 * function-local static manager on the first call, registers its destructor and caches its address
 * in a static pointer. The E3 2005 prototype (G9SJ8P) expands this sequence in its callers (213
 * copies), which suggests a header inline accessor. */
class UnkTaskManager_8001C4F8 {
  public:
    UnkTaskManager_8001C4F8();
    ~UnkTaskManager_8001C4F8();

    /* 0x00 */ Task *m_root;
    /* 0x04 */ Task *m_layers[19];
};
CHECK_SIZEOF(UnkTaskManager_8001C4F8, 0x50);

extern "C" {
UnkTaskManager_8001C4F8 *fn_8001C4F8(void);
Task *fn_801EB304(UnkTaskManager_8001C4F8 *manager, int index);
/* Marks all descendants of the Gadget (11), Vehicle (12) and Enemy (14) layers finished
 * (Game/fn_801EB194.cpp). */
void fn_801EB2C4(UnkTaskManager_8001C4F8 *manager);
/* Defined in Game/fn_801EB194.cpp (behaviour not described here). */
void fn_801EB314(UnkTaskManager_8001C4F8 *manager);
/* Passes dt to fn_8004EC68 on the manager's root task when there is one (behaviour from its body
 * in Game/fn_801EB194.cpp). */
void fn_801EB370(UnkTaskManager_8001C4F8 *manager, float dt);
/* fn_801EB358 clears and fn_801EB364 sets the task system's flag at 0x805EE1DC, which
 * fn_8004EC68, among others, reads; both ignore manager (behaviour from their bodies; every caller passes the
 * manager from fn_8001C4F8). */
void fn_801EB358(UnkTaskManager_8001C4F8 *manager);
void fn_801EB364(UnkTaskManager_8001C4F8 *manager);
/* Frees lbl_805EE1E0 (if non-null) and deletes lbl_TickSource_805EE1E4 (behaviour from its body). */
void fn_8004EA40(void);
/* Allocates lbl_TickSource_805EE1E4; arg0 is unused (behaviour from its body; GameSystem.cpp
 * passes an int*). */
void fn_8004EA88(int *arg0);
/* True when neither the task nor any of its parents has flag 0x01 set (behaviour inferred from
 * its body). */
bool fn_8004EAC0(Task *task);
/* Adds the number of the task's descendants (children, their children and so on) to *count
 * (behaviour inferred from its body). */
void fn_8004EAEC(Task *task, int *count);
/* Unlinks task from its parent's children when it has a parent, stores parent as its parent and
 * appends it to parent's children, or, when parent is null, makes it its own m_prev with no m_next
 * (behaviour from its body). */
void fn_8004EB80(Task *task, Task *parent);
/* Walks task's child list: deletes children marked finished (flag 0x01) unless lbl_805EE1DC is set
 * or flag 0x20 is set (finishing and processing their subtrees first), updates active children
 * (only those with flag 0x100 while lbl_805EE1DC is set, using fn_8004EDAC if lbl_805EE1D4 is
 * non-zero), and recurses into every active child (behaviour from its body; RenderDiv::Update
 * calls it between the two split-screen passes). */
void fn_8004EC68(Task *task, float dt);
/* Records the tick difference around task->Update(dt) in task->field_0x20 (behaviour from its
 * body). */
void fn_8004EDAC(Task *task, float dt);
/* Returns second.ticks - first.ticks (behaviour from its body). */
UnkTick fn_8004EE64(const UnkTick &second, const UnkTick &first);
/* Recursively marks every descendant of task with flag 0x01 (finished) (behaviour inferred from
 * its body). */
void fn_8004EE88(Task *task);
}

/* The flag that fn_801EB358 clears and fn_801EB364 sets (USA (GUPE8P) .sbss 0x805EE1DC). */
extern u8 lbl_805EE1DC;

#endif
