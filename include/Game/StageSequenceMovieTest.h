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
     * scans "." via FileManager::Instance()->ReadDirectory(...) for regular files containing ".sfd"
     * (at most 64 entries are expected; more than 64 overflows the fixed 64-entry array unchecked,
     * and the menu draw path formats each name into a 64-byte buffer with a 2-byte prefix and
     * trailing NUL, requiring each filename to be at most 61 bytes), creates a render layer under
     * RenderLevelManager::Instance()->GetLevel(RenderLevel_Gindows) via CreateRender (requires
     * RenderLevelManager::Instance() and the returned layer to be non-null), and binds
     * phaseImpl::Draw to that layer's draw callback. Update() and RequestExit() dereference m_impl
     * without null checks, and the bound draw callback holds a raw pointer to phaseImpl that
     * remains live until m_layer is released in ~phaseImpl() (so no external owner may keep the
     * layer or callback alive past ~Phase()). */
    Phase();
    virtual ~Phase();
    /* Drives the 2-state movie test phase:
     * - If m_isFinished is set (via RequestExit), resets m_stage and returns false.
     * - state 0 (menu): polls pad 0's trigger word
     *   (UnkObjectSingleton_80051734::Instance()->m_states[0].pressed; requires
     *   UnkObjectSingleton_80051734::Instance() non-null): bit 0x40 decrements selection (clamped
     *   >= 0), bit 0x80 increments selection (clamped to m_movieCount - 1 when >= m_movieCount),
     *   bit 0x400 launches StageMovie for m_movieNames[m_selectedIndex] and enters state 1.
     *   Launching requires a populated selection (0 <= m_selectedIndex < m_movieCount and a valid
     *   StageMovie allocation): with m_movieCount == 0, the initial index 0 passes an empty string
     *   to StageMovie, and pressing Down (0x80) clamps m_selectedIndex to -1 (which would read
     *   m_movieNames[-1] out of bounds if confirmed). CollectMovieFiles() only filters for a ".sfd"
     *   substring, whereas StageMovie scans "E%04d.sfd" without checking sscanf; launching a
     *   filename for which that scan makes no assignment leaves StageMovie's event ID
     *   uninitialized. Returns true.
     * - state 1 (playing): polls m_stage->Update() (requires m_stage non-null); when it returns
     *   anything other than EndMode::Running, resets m_stage and returns to state 0. Returns true.
     * - Any other state returns false. */
    virtual bool Update();
    /* Sets phaseImpl::m_isFinished to true so the next Update() resets m_stage and ends the phase.
     * Requires m_impl to be non-null. */
    virtual void RequestExit();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace MovieTest
} // namespace StageSequence

#endif
