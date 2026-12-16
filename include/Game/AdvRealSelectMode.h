#ifndef GAME_ADVREALSELECTMODE_H
#define GAME_ADVREALSELECTMODE_H

#include "Game/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace AdvReal {
namespace SelectMode {

/* AdvReal::SelectMode::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA 0x80557AC4):
 * 0x8-byte advertise-mode phase holding a boost::scoped_ptr<phaseImpl> Pimpl. Only the
 * constructor and destructor, which the phase holder UnkObject_802B7534 uses, are declared here. */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Allocates the 0x34-byte phaseImpl (constructor USA 0x802C42DC). */
    Phase();
    ~Phase();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace SelectMode
} // namespace AdvReal

#endif
