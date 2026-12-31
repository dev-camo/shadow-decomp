#ifndef GAME_ADVERTISE_ADVREALSELECTMODE_H
#define GAME_ADVERTISE_ADVREALSELECTMODE_H

#include "Game/Advertise/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace AdvReal {
namespace SelectMode {

/* AdvReal::SelectMode::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA
 * 0x80557AC4): 0x8-byte advertise-mode phase holding a boost::scoped_ptr<phaseImpl> Pimpl. Only
 * the constructor and destructor, which the phase holder AdvModeManager uses, are declared
 * here. */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Allocates the 0x34-byte phaseImpl (constructor USA 0x802C42DC). */
    Phase();
    virtual ~Phase();
    /* Forward to the phaseImpl (USA (GUPE8P) 0x802C7B14 and 0x802C46E0). */
    virtual bool Update();
    virtual bool Draw();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace SelectMode
} // namespace AdvReal

#endif
