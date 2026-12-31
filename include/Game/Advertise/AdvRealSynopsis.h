#ifndef GAME_ADVERTISE_ADVREALSYNOPSIS_H
#define GAME_ADVERTISE_ADVREALSYNOPSIS_H

#include "Game/Advertise/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace AdvReal {
namespace Synopsis {

/* AdvReal::Synopsis::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA
 * 0x8055EC88): 0x8-byte phase that shows the story so far as scrolling text before a story stage
 * continues, holding a boost::scoped_ptr<phaseImpl> Pimpl (constructor USA 0x80340CB8). */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Allocates the 0x38-byte phaseImpl, which fades in (FadeIn) and selects
     * AdvBgmSelector::BGM_SYNOPSIS. */
    Phase();
    virtual ~Phase();
    /* Runs one step of the phase (requires m_impl non-null). Returns 0 only after a failed load: it
     * then ends the phase (requesting the story stage sequence) and requests MODE_NONE through
     * AdvModeManager::RequestMode. When the fade-out that a button press or the last line
     * starts has finished, the step itself ends the phase and requests MODE_NONE, and this still
     * returns true (both repeat on later calls while the fade reports finished). Otherwise returns
     * true. */
    virtual bool Update();
    /* Draws the scenes and the text lines; returns false without drawing while the project is not
     * registered or has no texture list, otherwise true (requires m_impl non-null and a loaded
     * project). */
    virtual bool Draw();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace Synopsis
} // namespace AdvReal

#endif
