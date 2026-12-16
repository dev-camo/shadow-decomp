#ifndef GAME_ADVREALTITLE_H
#define GAME_ADVREALTITLE_H

#include "Game/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace AdvReal {
namespace Title {

/* AdvReal::Title::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA 0x80557964):
 * 0x8-byte advertise-mode phase holding a boost::scoped_ptr<phaseImpl> Pimpl. Only the
 * constructor and destructor, which the phase holder UnkObject_802B7534 uses, are declared here. */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Allocates the 0x38-byte phaseImpl (constructor USA 0x802BCC34). */
    Phase();
    ~Phase();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace Title
} // namespace AdvReal

#endif
