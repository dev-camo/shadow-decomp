#ifndef GAME_ADVREALMOVIE_H
#define GAME_ADVREALMOVIE_H

#include "boost/scoped_ptr.hpp"
#include <dolphin/types.h>
#include "layout_check.h"

namespace AdvReal {

/* AdvReal::AdvBase (class name from RTTI): 0x4-byte base class for advertise-mode phases
 * (constructor USA 0x802B5224, destructor USA 0x802B51DC). */
class AdvBase {
  public:
    AdvBase();
    virtual ~AdvBase();
    virtual int UnkSlot1() = 0;
    virtual int UnkSlot2() = 0;
};
CHECK_SIZEOF(AdvBase, 0x4);

namespace Movie {

/* AdvReal::Movie::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA 0x8055849C):
 * 0x8-byte opening-movie ("Op.sfd") playback phase holding a boost::scoped_ptr<phaseImpl> Pimpl
 * (constructor USA 0x802D3448). */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Constructs the opening-movie phase and allocates its 0x4-byte phaseImpl (which resets
     * state to 0, notifies UnkObject_802B585C via fn_802B57FC, starts fade-in via
     * fn_80173834(0.0f, 0), and selects BGM 0 on UnkBgmSelector_802C8460). UnkSlot1() and
     * UnkSlot2() require m_impl to be non-null. */
    Phase();
    virtual ~Phase();
    /* Signals completion to UnkObject_802B7534 via fn_802B7528(1) on every call while phaseImpl
     * is in state 2, leaving the state unchanged (requires m_impl non-null). Always returns 1. */
    virtual int UnkSlot1();
    /* Advances opening-movie ("Op.sfd") playback (always returns 1; requires m_impl non-null):
     * - state 0: if lbl_805EE0B0 is already live, enters state 1, records "Op.sfd" in save data,
     *   and calls fn_80036244(); otherwise launches "Op.sfd" via fn_80036E78("Op.sfd", 0, 0, 0)
     *   and enters state 1 (recording "Op.sfd" in save data) on success or state 2 on failure.
     *   Because "Op.sfd" is in the movie-ID lookup table, both paths that record it dereference
     *   fn_800BB74C() and require it to be non-null.
     * - state 1: while lbl_805EE0B0 is live, stops playback (m_flags |= 1) and enters state 2 if
     *   fn_802B7D5C(0, 4) returns true, otherwise renders the frame via
     *   fn_80036570(0, 0, 1.0f, 1.0f); once lbl_805EE0B0 is null, enters state 2.
     * - state 2: no-op. */
    virtual int UnkSlot2();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace Movie
} // namespace AdvReal

#endif
