#ifndef GAME_ADVREALMEMORYCHECK_H
#define GAME_ADVREALMEMORYCHECK_H

#include "Game/AdvBase.h"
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

    /* Allocates the 0xC-byte phaseImpl, which starts a fade (fn_80173834(0.0f, 0)), creates an
     * UnkObject_802E472C with mode 3 and records g_gameState.languageSettings.language. */
    Phase();
    virtual ~Phase();
    /* Always returns 1 (requires m_impl non-null). Without an UnkObject_802E472C, requests
     * MODE_LOGO through AdvModeManager::RequestMode. Otherwise, in state 0 it calls the object's
     * fn_802E3E7C. When fn_802E3E34 then reports that the sequence has ended, it stores in
     * g_gameState.optionFlags.canSave whether fn_802E4784 returns true, enters state 1 and starts a
     * fade (fn_80173878(1.0f, 1, 1)); while the sequence runs, it calls UnkObject_802BF214's
     * fn_802BEF78 and fn_802BEFB4 each time g_gameState.languageSettings. language changes. In
     * state 1 it requests MODE_LOGO once fn_802E5810 returns true and fn_80044E10 returns
     * STATE_COVERED. */
    virtual bool UnkSlot1();
    /* Calls UnkObject_802E472C::fn_802E3E44 when there is an object; always returns true (requires
     * m_impl non-null). */
    virtual bool UnkSlot2();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace MemoryCheck
} // namespace AdvReal

#endif
