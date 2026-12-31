#ifndef GAME_ADVERTISE_ADVREALOPTION_H
#define GAME_ADVERTISE_ADVREALOPTION_H

#include "Game/Advertise/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace AdvReal {
namespace Option {

/* AdvReal::Option::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA 0x805578D8):
 * 0x8-byte phase that shows the options menu of the title screen, holding a
 * boost::scoped_ptr<phaseImpl> Pimpl. */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Allocates the 0x38-byte phaseImpl (constructor USA 0x802B7ED8). */
    Phase();
    virtual ~Phase();
    /* Runs one step of the menu and always returns true (requires m_impl non-null; see
     * phaseImpl::Update for the load-failure case). */
    virtual bool Update();
    /* Draws the menu text once the project is loaded; returns false while the project is not
     * registered or has no texture list, otherwise true (requires m_impl non-null and a first
     * Update step). */
    virtual bool Draw();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace Option
} // namespace AdvReal

#endif
