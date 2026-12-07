#ifndef GAME_STAGESEQUENCEMOVIETEST_H
#define GAME_STAGESEQUENCEMOVIETEST_H

#include "Game/StageSequenceBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace StageSequence {
namespace MovieTest {

class phaseImpl;

/* StageSequence::MovieTest::Phase (class name from RTTI, base StageSequence::StageSequenceBase):
 * 0x8-byte debug movie-test phase that lists up to 64 ".sfd" files in the DVD root directory ".",
 * launches StageMovie on selection, and renders a menu or Sofdec frame-info overlay via a
 * 0x320-byte phaseImpl (class name from boost::_bi::bind_t RTTI). */
class Phase : public StageSequenceBase {
  public:
    /* Allocates the 0x320-byte phaseImpl (storing null on allocation failure). phaseImpl::phaseImpl
     * scans "." via fn_80044EAC(fn_800371D8(), ...) for regular files containing ".sfd" (at most
     * 64 entries are expected; more than 64 overflows the fixed 64-entry array unchecked), creates
     * a render layer under fn_80046178()->m_levels[16] via fn_8004E24C (requires fn_80046178() and
     * the returned layer to be non-null), and binds phaseImpl::Draw to that layer's draw callback.
     * UnkSlot1() and UnkSlot2() dereference m_impl without null checks, and the bound draw
     * callback holds a raw pointer to phaseImpl that remains live until m_layer is released in
     * ~phaseImpl() (so no external owner may keep the layer or callback alive past ~Phase()). */
    Phase();
    virtual ~Phase();
    /* Drives the 2-state movie test phase:
     * - If m_isFinished is set (via UnkSlot2), resets m_stage and returns false.
     * - state 0 (menu): polls pad 0's trigger word (fn_80051734()->field_0x28[0].field_0x8;
     *   requires fn_80051734() non-null): bit 0x40 decrements selection (clamped >= 0), bit 0x80
     *   increments selection (clamped < m_movieCount; requires m_movieCount > 0 so clamping does
     *   not produce -1), bit 0x400 launches StageMovie for m_movieNames[m_selectedIndex] (requires
     *   m_selectedIndex in 0..63 and a valid StageMovie allocation) and enters state 1. Returns
     *   true.
     * - state 1 (playing): polls m_stage->UnkSlot1() (requires m_stage non-null); when it returns
     *   anything other than 1, resets m_stage and returns to state 0. Returns true.
     * - Any other state returns false. */
    virtual bool UnkSlot1();
    /* Sets phaseImpl::m_isFinished to true so the next UnkSlot1() resets m_stage and ends the
     * phase. Requires m_impl to be non-null. */
    virtual void UnkSlot2();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace MovieTest
} // namespace StageSequence

#endif
