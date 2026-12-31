#ifndef GAME_ADVERTISE_ADVREALLOGO_H
#define GAME_ADVERTISE_ADVREALLOGO_H

#include "Game/Advertise/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace AdvReal {
namespace Logo {

/* AdvReal::Logo::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA 0x8055EE2C):
 * 0x8-byte phase that shows the logo scene before the opening movie, holding a
 * boost::scoped_ptr<phaseImpl> Pimpl (constructor USA 0x80343F6C). */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Allocates the 0x68-byte phaseImpl, whose constructor calls FadeIn(FALSE, 0.0f); the call
     * FadeIn(TRUE, 0.0f) comes later, after the project loads. */
    Phase();
    virtual ~Phase();
    /* Runs one step of the phase and always returns true (requires m_impl non-null). */
    virtual bool Update();
    /* Passes the project's texture list to the scenes once the project is loaded; returns false when
     * the project has no texture list, otherwise true (requires m_impl non-null). */
    virtual bool Draw();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace Logo
} // namespace AdvReal

#endif
