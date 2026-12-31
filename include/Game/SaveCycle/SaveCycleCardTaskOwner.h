#ifndef GAME_SAVECYCLE_SAVECYCLECARDTASKOWNER_H
#define GAME_SAVECYCLE_SAVECYCLECARDTASKOWNER_H

#include "Game/System/Singleton.h"
#include "Game/System/Task.h"
#include "layout_check.h"
#include <dolphin/types.h>

namespace SaveCycle {

/* A counted owner of one task that every SaveCycle::CycleBase shares (class, member and method
 * names inferred; constructor USA (GUPE8P) 0x802E4908). Each CycleBase constructor takes a
 * reference and each destructor drops one: the first reference creates the task, the last one
 * marks it finished. m_task holds the TMemoryCardCtrl that TMemoryCardCtrl::Create creates, as a
 * Task: this file only finishes it. The Singleton base, whose static object is the only instance,
 * is inferred from the copy of its instance pointer in Npc.cpp (0x805EE340), which does not
 * call the accessor. */
class CardTaskOwner : public Sonicteam::System::Singleton<CardTaskOwner> {
  public:
    /* Clears both words. */
    CardTaskOwner();

    /* Takes a reference. Without a task, calls TMemoryCardCtrl::Initialize and stores the task that
     * TMemoryCardCtrl::Create creates under the System root; if that allocation fails, the next
     * call tries again. Returns the task (return type inferred: the only caller ignores it). */
    Task *Acquire();
    /* Drops a reference. While references remain, returns true. Otherwise returns false when
     * there is no task, without calling TMemoryCardCtrl::Finalize, and else marks the task
     * finished, forgets it, calls TMemoryCardCtrl::Finalize and returns true (return type
     * inferred: the only caller ignores it). The count is not checked against 0 before the
     * decrement. */
    bool Release();

    /* 0x0 */ Task *m_task;
    /* 0x4 */ s32 m_references;

  private:
    /* Not copyable: a copy would share m_task and its count. */
    CardTaskOwner(const CardTaskOwner &);
    CardTaskOwner &operator=(const CardTaskOwner &);
};
CHECK_SIZEOF(CardTaskOwner, 0x8);

} // namespace SaveCycle

#endif
