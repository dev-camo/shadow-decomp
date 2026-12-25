#ifndef GAME_UNKOBJECT_802E4908_H
#define GAME_UNKOBJECT_802E4908_H

#include "Game/Singleton.h"
#include "Game/Task.h"
#include "layout_check.h"
#include <dolphin/types.h>

/* A counted owner of one task that every SaveCycle::CycleBase shares (placeholder name after its
 * constructor, USA (GUPE8P) 0x802E4908). Each CycleBase constructor takes a reference and each
 * destructor drops one: the first reference creates the task, the last one marks it finished.
 * Member and method names are inferred. m_task holds the TMemoryCardCtrl that
 * TMemoryCardCtrl::Create creates, as a Task: this file only finishes it. The Singleton base,
 * whose static object is the only instance, is inferred from the copy of its instance pointer in
 * Game/Npc.cpp (0x805EE340), which does not call the accessor. */
class UnkObject_802E4908 : public Sonicteam::System::Singleton<UnkObject_802E4908> {
  public:
    /* Clears both words. */
    UnkObject_802E4908();

    /* Takes a reference. Without a task, calls TMemoryCardCtrl::Initialize and stores the task
     * that TMemoryCardCtrl::Create creates under task root 0; if that allocation fails, the next
     * call tries again. Returns the task (return type inferred: the only caller ignores it). */
    Task *fn_802E48A8();
    /* Drops a reference. While references remain, returns true. Otherwise returns false when
     * there is no task, without calling TMemoryCardCtrl::Finalize, and else marks the task
     * finished, forgets it, calls TMemoryCardCtrl::Finalize and returns true (return type
     * inferred: the only caller ignores it). The count is not checked against 0 before the
     * decrement. */
    bool fn_802E483C();

    /* 0x0 */ Task *m_task;
    /* 0x4 */ s32 m_references;

  private:
    /* Not copyable: a copy would share m_task and its count. */
    UnkObject_802E4908(const UnkObject_802E4908 &);
    UnkObject_802E4908 &operator=(const UnkObject_802E4908 &);
};
CHECK_SIZEOF(UnkObject_802E4908, 0x8);

#endif
