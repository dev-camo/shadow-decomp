#ifndef GAME_SAVECYCLE_SAVECYCLECONTROLLER_H
#define GAME_SAVECYCLE_SAVECYCLECONTROLLER_H

#include "boost/shared_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace SaveCycle {

class CycleBase;

/* The modes of a save cycle; each but MODE_NONE has a phase class (enum and enumerator names
 * inferred from them). In the PS2 release (SLUS-21261) SetMode creates all nine (0x608770), whose
 * names are in its RTTI; here SetMode has cases for Load, Save, Check and CheckModule only. */
enum Mode {
    MODE_NONE = 0,
    MODE_LOAD = 1,
    MODE_SAVE = 2,
    MODE_CHECK = 3,
    MODE_CREATE_MODULE = 4,
    MODE_FORMAT_MODULE = 5,
    MODE_LOAD_MODULE = 6,
    MODE_SAVE_MODULE = 7,
    MODE_CHECK_MODULE = 8,
    MODE_DELETE_MODULE = 9
};

/* Memory-card check outcome codes recorded by CheckModule::phaseImpl and read by Check, Load and
 * Save phases (enum and enumerator names inferred from SaveCycleCheckModule.cpp). */
enum CheckResult {
    CHECK_OK = 0,
    CHECK_NO_CARD = 1,
    CHECK_NO_FILE = 2,
    CHECK_UNFORMATTED = 3,
    CHECK_NO_SPACE = 4,
    CHECK_WRONG_DEVICE = 5,
    CHECK_ERROR = 6,
    CHECK_ID_MISMATCH = 7,
    CHECK_CORRUPT = 8,
    CHECK_WRONG_ENCODING = 9,
    CHECK_FATAL_ERROR = 10
};

/* An 0x8-byte object that runs a sequence of save-cycle modes (class, member and method names
 * inferred; constructor USA 0x802E472C). AdvReal::MemoryCheck::Phase creates it with MODE_CHECK,
 * and SaveCycle::CycleTask owns one through a boost::scoped_ptr at 0x28. */
class CycleController {
  public:
    /* Clears m_phase, enters mode through SetMode and clears the success flag that
     * IsCycleSucceeded returns. */
    CycleController(Mode mode);
    ~CycleController();

    /* Returns whether there is no current phase, that is, the sequence has ended. */
    bool IsFinished();
    /* Calls the current phase's Draw (vtable 0x10), if there is a current phase. const is
     * inferred: the original loads the pointer before it saves the link register (USA 0x802E3E4C),
     * which this compiler does for this body when the function is const and not otherwise. */
    void Draw() const;
    /* Calls the current phase's Update (vtable 0xC), if there is a current phase, and enters
     * MODE_NONE through SetMode when it returns false. */
    void Update();
    /* Enters mode (see m_phase). */
    void SetMode(Mode mode);

    /* The current phase. SetMode returns at once when asked for the current phase's mode;
     * otherwise it releases the current phase and creates SaveCycle::Load::Phase for MODE_LOAD,
     * Save::Phase for MODE_SAVE, Check::Phase for MODE_CHECK and CheckModule::Phase for
     * MODE_CHECK_MODULE, and none for MODE_NONE or any other mode. */
    /* 0x0 */ boost::shared_ptr<CycleBase> m_phase;
};
CHECK_SIZEOF(CycleController, 0x8);

/* Get and set the result of the last CheckModule phase (a CheckResult, kept as an unsigned word)
 * and the success flag of the cycle (USA .sbss 0x805F070C and 0x805F0708; names inferred). The
 * phases call them; CycleController's constructor clears the flag. */
u32 GetCheckResult();
void SetCheckResult(u32 value);
bool IsCycleSucceeded();
void SetCycleSucceeded(bool value);

} // namespace SaveCycle

#endif
