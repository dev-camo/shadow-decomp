#ifndef GAME_ADVERTISE_ADVREALMEMORYCHECK_H
#define GAME_ADVERTISE_ADVREALMEMORYCHECK_H

#include "Game/Advertise/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace AdvReal {
namespace MemoryCheck {

/* AdvReal::MemoryCheck::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA
 * 0x8055B054): 0x8-byte advertise-mode phase holding a boost::scoped_ptr<phaseImpl> Pimpl
 * (constructor USA 0x80305EE0). */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Allocates the 0xC-byte phaseImpl, which fades in from a covered screen (FadeIn), creates a
     * SaveCycle::CycleController with MODE_CHECK and records
     * g_gameState.languageSettings.language. */
    Phase();
    virtual ~Phase();
    /* Always returns 1 (requires m_impl non-null). Without a SaveCycle::CycleController, requests
     * MODE_LOGO through AdvModeManager::RequestMode. Otherwise, in state 0 it calls the object's
     * Update. When IsFinished then reports that the sequence has ended, it stores in
     * g_gameState.optionFlags.canSave whether SaveCycle::IsCycleSucceeded returns true, enters
     * state 1 and fades out with the logo (FadeOut); while the sequence runs, it calls
     * AdvMessageManager's Unload and Load each time g_gameState.languageSettings.language changes.
     * In state 1 it requests MODE_LOGO once SaveMessageManager::IsHidden returns true and the
     * screen is covered (GetFadeState). */
    virtual bool Update();
    /* Calls SaveCycle::CycleController::Draw when there is an object; always returns true (requires
     * m_impl non-null). */
    virtual bool Draw();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace MemoryCheck
} // namespace AdvReal

#endif
