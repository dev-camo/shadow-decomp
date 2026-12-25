#ifndef GAME_SAVECYCLE_H
#define GAME_SAVECYCLE_H

#include "Game/Task.h"
#include "Game/UnkObject_802E472C.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"
#include <dolphin/types.h>

/* The objects that each phase constructor allocates and owns at 0x8 (placeholder names after
 * their constructors; each has a header of its own named after it). Each phase destructor
 * destroys its object through a scoped_ptr destructor and checked_delete (Load::Phase: USA
 * 0x8035A4D4, 0x8035A520). */
class UnkObject_8035AE54;
class UnkObject_8035B9FC;
class UnkObject_8035A408;
class UnkObject_8035973C;

namespace SaveCycle {

/* SaveCycle::CycleBase (class name from RTTI): the base of the phases that UnkObject_802E472C
 * runs. Method and member names are inferred. */
class CycleBase {
  public:
    /* Stores mode and takes a reference on the shared UnkObject_802E4908 task owner. */
    explicit CycleBase(int mode);
    /* Drops the reference on the shared task owner. */
    virtual ~CycleBase();

    /* Called by UnkObject_802E472C::fn_802E3E7C; returning false ends the phase (mode 0). The base
     * returns false. */
    virtual bool fn_802E4798();
    /* Called by UnkObject_802E472C::fn_802E3E44. The base does nothing. */
    virtual void fn_802E4794();

    /* 0x4 */ int m_mode; /* the mode that fn_802E3ED4 compares */

  private:
    /* Not copyable: a copy would take no reference but drop one when destroyed. */
    CycleBase(const CycleBase &);
    CycleBase &operator=(const CycleBase &);
};
CHECK_SIZEOF(CycleBase, 0x8);

/* The phases (class names from the RTTI names of their shared pointers' counters). Each
 * constructor passes its mode to CycleBase and allocates the object at 0x8. They are in
 * Game/SaveCycleCheckModule.cpp, Game/SaveCycleCheck.cpp, Game/SaveCycleLoad.cpp and
 * Game/SaveCycleSave.cpp. Each phase
 * overrides the destructor and fn_802E4798, and all but
 * CheckModule::Phase override fn_802E4794 (their vtables, USA 0x8055F8EC, 0x8055F9B4, 0x8055F83C
 * and 0x8055F7E4; CheckModule's fn_802E4794 slot holds the base's 0x802E4794). */
namespace Load {
class Phase : public CycleBase {
  public:
    Phase(); /* mode 1 */
    virtual ~Phase();
    virtual bool fn_802E4798();
    virtual void fn_802E4794();

    /* 0x8 */ boost::scoped_ptr<UnkObject_8035AE54> field_0x8;
};
CHECK_SIZEOF(Phase, 0xC);
} // namespace Load

namespace Save {
class Phase : public CycleBase {
  public:
    Phase(); /* mode 2 */
    virtual ~Phase();
    virtual bool fn_802E4798();
    virtual void fn_802E4794();

    /* 0x8 */ boost::scoped_ptr<UnkObject_8035B9FC> field_0x8;
};
CHECK_SIZEOF(Phase, 0xC);
} // namespace Save

namespace Check {
class Phase : public CycleBase {
  public:
    Phase(); /* mode 3 */
    virtual ~Phase();
    virtual bool fn_802E4798();
    virtual void fn_802E4794();

    /* 0x8 */ boost::scoped_ptr<UnkObject_8035A408> field_0x8;
};
CHECK_SIZEOF(Phase, 0xC);
} // namespace Check

namespace CheckModule {
class Phase : public CycleBase {
  public:
    Phase(); /* mode 8 */
    virtual ~Phase();
    virtual bool fn_802E4798();

    /* 0x8 */ boost::scoped_ptr<UnkObject_8035973C> field_0x8;
};
CHECK_SIZEOF(Phase, 0xC);
} // namespace CheckModule

/* SaveCycle::CycleTask (class name from RTTI, base Task): the task that runs a save cycle, starting
 * in the given mode. StageAction::SaveAction and StageSequence::PlayHard and PlayStory create it
 * with mode 2 under UnkLayerManager_80046178::Instance()->GetLevel(16), AdvReal::Option creates it
 * with mode 1 to load and mode 2 to save under GetLevel(15), and IsCycleFinished asks it whether
 * the cycle has ended. Member and helper names are inferred. */
class CycleTask : public Task {
  public:
    /* Creates the cycle in mode, names the task "CycleTask" and sets bit 0x100 of the task
     * flags. */
    CycleTask(Task *parent, int mode);
    virtual ~CycleTask();
    /* Steps the cycle (fn_802E3E7C), then calls fn_802E3E44. It uses m_cycle without a null
     * check: allocating it in the constructor must have succeeded. */
    virtual void Update(float dt);
    /* Polls m_cycle via fn_802E3E34 and returns whether the save cycle has ended (requires m_cycle
     * to be non-null; name inferred). */
    bool IsCycleFinished() const;

    /* 0x28 */ boost::scoped_ptr<UnkObject_802E472C> m_cycle;
    /* 0x2C */ u8 field_0x2C[0x30 - 0x2C]; /* not used by this file */
};
CHECK_SIZEOF(CycleTask, 0x30);

inline bool CycleTask::IsCycleFinished() const {
    return m_cycle->fn_802E3E34();
}

} // namespace SaveCycle

#endif
