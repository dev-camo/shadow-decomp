#ifndef GAME_ADVREALMOVIE_H
#define GAME_ADVREALMOVIE_H

#include "Game/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace AdvReal {

namespace Movie {

/* AdvReal::Movie::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA 0x8055849C):
 * 0x8-byte opening-movie ("Op.sfd") playback phase holding a boost::scoped_ptr<phaseImpl> Pimpl
 * (constructor USA 0x802D3448). */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Constructs the opening-movie phase and allocates its 0x4-byte phaseImpl (which sets
     * state to STATE_START, releases the cached CSD projects via CsdProjectCache::ReleaseAll,
     * starts fade-in via fn_80173834(0.0f, 0), and selects AdvBgmSelector::BGM_NONE). Update()
     * and Draw() require m_impl to be non-null. */
    Phase();
    virtual ~Phase();
    /* Requests MODE_TITLE through AdvModeManager::RequestMode on every call while phaseImpl is
     * in STATE_FINISHED, leaving the state unchanged (requires m_impl non-null). Always returns
     * true. */
    virtual bool Update();
    /* Advances opening-movie ("Op.sfd") playback (always returns 1; requires m_impl non-null):
     * - STATE_START: if lbl_805EE0B0 is already live, enters STATE_PLAYING, records "Op.sfd" in
     *   save data, and calls fn_80036244(); otherwise launches "Op.sfd" via
     *   fn_80036E78("Op.sfd", 0, 0, 0) and enters STATE_PLAYING (recording "Op.sfd" in save data)
     *   on success or STATE_FINISHED on failure. Because "Op.sfd" is in the movie-ID lookup table,
     *   both paths that record it dereference UnkObject_800BB74C::Instance() and require it to be
     *   non-null.
     * - STATE_PLAYING: while lbl_805EE0B0 is live, stops playback (m_flags |= 1) and enters
     *   STATE_FINISHED if IsMenuButtonPressed(MENU_BUTTON_START, 4) returns true, otherwise
     *   renders the frame via fn_80036570(0, 0, 1.0f, 1.0f); once lbl_805EE0B0 is null, enters
     *   STATE_FINISHED.
     * - STATE_FINISHED: no-op. */
    virtual bool Draw();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace Movie
} // namespace AdvReal

#endif
