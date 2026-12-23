#ifndef GAME_UNKOBJECT_802E4908_H
#define GAME_UNKOBJECT_802E4908_H

#include "Game/Singleton.h"
#include "Game/Task.h"
#include "layout_check.h"
#include <dolphin/types.h>

/* A counted owner of one task that every SaveCycle::CycleBase shares (placeholder name after its
 * constructor, USA (GUPE8P) 0x802E4908). Each CycleBase constructor takes a reference and each
 * destructor drops one: the first reference creates the task, the last one marks it finished.
 * Member and method names are inferred. m_task holds the TMemoryCardCtrl that fn_80299F14 creates,
 * as a Task: this file only finishes it. The Singleton base, whose static object is the only
 * instance, is inferred from the copy of its instance pointer in Game/Npc.cpp (0x805EE340), which
 * does not call the accessor. */
class UnkObject_802E4908 : public Sonicteam::System::Singleton<UnkObject_802E4908> {
  public:
    /* Clears both words. */
    UnkObject_802E4908();

    /* Takes a reference. Without a task, calls fn_80299FE0 and stores the task that fn_80299F14
     * creates under the task manager's layer 0 parent
     * (UnkTaskManager_8001C4F8::Instance()->GetLayer(0)); if that allocation fails, the next call
     * tries again. Returns the task (return type inferred: the only caller ignores it). */
    Task *fn_802E48A8();
    /* Drops a reference. While references remain, returns true. Otherwise returns false when
     * there is no task, without calling fn_80299F5C, and else marks the task finished, forgets
     * it, calls fn_80299F5C and returns true (return type inferred: the only caller ignores it).
     * The count is not checked against 0 before the decrement. */
    bool fn_802E483C();

    /* 0x0 */ Task *m_task;
    /* 0x4 */ s32 m_references;

  private:
    /* Not copyable: a copy would share m_task and its count. */
    UnkObject_802E4908(const UnkObject_802E4908 &);
    UnkObject_802E4908 &operator=(const UnkObject_802E4908 &);
};
CHECK_SIZEOF(UnkObject_802E4908, 0x8);

extern "C" {
/* Called before the task is created: for each of four statics still null (USA .sbss 0x805F0388 and
 * the three words at .bss 0x805843B8), stores the file manager's Load result for a name, then
 * stores UnkObject_800BB74C::Instance() at .sbss 0x805F0390 (behaviour from its body). */
void fn_80299FE0(void);
/* Allocates a 0x280-byte TMemoryCardCtrl (the RTTI name of the vtable, USA 0x805528D8, that its
 * constructor at 0x80299D70 installs; no source yet) under parent and returns it, or null when
 * the allocation fails. It is declared as a Task, which is all that UnkObject_802E4908 uses. */
Task *fn_80299F14(Task *parent);
/* Clears the word at 0x805F0390, passes each non-null one of the four statics that
 * fn_80299FE0 fills to fn_80049B34 and clears it, then clears the byte at 0x805F038C. */
void fn_80299F5C(void);
}

#endif
