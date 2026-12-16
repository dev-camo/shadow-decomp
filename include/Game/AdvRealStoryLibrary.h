#ifndef GAME_ADVREALSTORYLIBRARY_H
#define GAME_ADVREALSTORYLIBRARY_H

#include "Game/AdvBase.h"
#include "boost/scoped_ptr.hpp"
#include "layout_check.h"

namespace AdvReal {
namespace StoryLibrary {

/* AdvReal::StoryLibrary::Phase (class name from RTTI, base AdvReal::AdvBase, vtable at USA 0x8055792C):
 * 0x8-byte advertise-mode phase holding a boost::scoped_ptr<phaseImpl> Pimpl. Only the
 * constructor and destructor, which the phase holder UnkObject_802B7534 uses, are declared here. */
class Phase : public AdvBase {
  public:
    class phaseImpl;

    /* Allocates the 0x11C-byte phaseImpl (constructor USA 0x802BA050).
     * UnkObject_802B7534::fn_802B6470 passes 0 for phase 3 and 1 for phase 4 (meaning unknown). */
    Phase(int arg);
    ~Phase();

  private:
    /* 0x04 */ boost::scoped_ptr<phaseImpl> m_impl; /* name inferred */
};
CHECK_SIZEOF(Phase, 0x8);

} // namespace StoryLibrary
} // namespace AdvReal

#endif
