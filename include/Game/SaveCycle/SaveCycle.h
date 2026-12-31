#ifndef GAME_SAVECYCLE_SAVECYCLE_H
#define GAME_SAVECYCLE_SAVECYCLE_H

#include "Game/SaveCycle/SaveCycleController.h"
#include "Game/System/Task.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"
#include <dolphin/types.h>

namespace SaveCycle {

/* SaveCycle::CycleBase (class name from RTTI): the base of the phases that CycleController runs.
 * Method and member names are inferred. */
class CycleBase {
  public:
    /* Stores mode and takes a reference on the shared CardTaskOwner. */
    explicit CycleBase(Mode mode);
    /* Drops the reference on the shared task owner. */
    virtual ~CycleBase();

    /* Called by CycleController::Update; returning false ends the phase (MODE_NONE). The base
     * returns false. */
    virtual bool Update();
    /* Called by CycleController::Draw. The base does nothing. */
    virtual void Draw();

    /* 0x4 */ Mode m_mode; /* the mode that CycleController::SetMode compares */

  private:
    /* Not copyable: a copy would take no reference but drop one when destroyed. */
    CycleBase(const CycleBase &);
    CycleBase &operator=(const CycleBase &);
};
CHECK_SIZEOF(CycleBase, 0x8);

/* The phases (class names from the RTTI names of their shared pointers' counters). Each
 * constructor passes its mode to CycleBase and allocates its phaseImpl (inferred class name; each
 * has a header of its own). They are in SaveCycleCheckModule.cpp, SaveCycleCheck.cpp,
 * SaveCycleLoad.cpp and SaveCycleSave.cpp. Each phase overrides the destructor and
 * Update, and all but CheckModule::Phase override Draw (their vtables, USA 0x8055F8EC,
 * 0x8055F9B4, 0x8055F83C and 0x8055F7E4; CheckModule's Draw slot holds the base's 0x802E4794). */
namespace Load {
class phaseImpl;
class Phase : public CycleBase {
  public:
    Phase(); /* MODE_LOAD */
    virtual ~Phase();
    virtual bool Update();
    virtual void Draw();

    /* 0x8 */ boost::scoped_ptr<phaseImpl> m_impl;
};
CHECK_SIZEOF(Phase, 0xC);
} // namespace Load

namespace Save {
class phaseImpl;
class Phase : public CycleBase {
  public:
    Phase(); /* MODE_SAVE */
    virtual ~Phase();
    virtual bool Update();
    virtual void Draw();

    /* 0x8 */ boost::scoped_ptr<phaseImpl> m_impl;
};
CHECK_SIZEOF(Phase, 0xC);
} // namespace Save

namespace Check {
class phaseImpl;
class Phase : public CycleBase {
  public:
    Phase(); /* MODE_CHECK */
    virtual ~Phase();
    virtual bool Update();
    virtual void Draw();

    /* 0x8 */ boost::scoped_ptr<phaseImpl> m_impl;
};
CHECK_SIZEOF(Phase, 0xC);
} // namespace Check

namespace CheckModule {
class phaseImpl;
class Phase : public CycleBase {
  public:
    Phase(); /* MODE_CHECK_MODULE */
    virtual ~Phase();
    virtual bool Update();

    /* 0x8 */ boost::scoped_ptr<phaseImpl> m_impl;
};
CHECK_SIZEOF(Phase, 0xC);
} // namespace CheckModule

/* SaveCycle::CycleTask (class name from RTTI, base Task): the task that runs a save cycle, starting
 * in the given mode. StageAction::SaveAction and StageSequence::PlayHard and PlayStory create it
 * with MODE_SAVE under RenderLevelManager::Instance()->GetLevel(RenderLevel_Gindows),
 * AdvReal::Option creates it with MODE_LOAD to load and MODE_SAVE to save under
 * GetLevel(RenderLevel_OnFade), and IsCycleFinished asks it whether the cycle has ended. Member and
 * helper names are inferred. */
class CycleTask : public Task {
  public:
    /* Creates the cycle in mode, names the task "CycleTask" and keeps it running while the other
     * tasks are paused. */
    CycleTask(Task *parent, Mode mode);
    virtual ~CycleTask();
    /* Steps the cycle (Update), then calls Draw. It uses m_cycle without a null check: allocating
     * it in the constructor must have succeeded. */
    virtual void Update(float dt);
    /* Polls m_cycle via IsFinished and returns whether the save cycle has ended (requires m_cycle
     * to be non-null; name inferred). */
    bool IsCycleFinished() const;

    /* 0x28 */ boost::scoped_ptr<CycleController> m_cycle;
    /* 0x2C */ u8 field_0x2C[0x30 - 0x2C]; /* not used by this file */
};
CHECK_SIZEOF(CycleTask, 0x30);

inline bool CycleTask::IsCycleFinished() const {
    return m_cycle->IsFinished();
}

} // namespace SaveCycle

#endif
